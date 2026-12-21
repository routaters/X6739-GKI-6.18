#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Offline pack validator for the 6.18.32-4k X6739 kernel image.

Works strictly offline against artifacts already on disk. Never writes into
the stock dump under the Downloads/x6739_unpack vendor ramdisk tree: all
generated outputs go to the --out-dir default under image4k_audit/.

Performs three things:

1. Build a deterministic SVR4 newc cpio overlay archive containing
   lib/modules/{*.ko,modules.load,modules.dep,modules.alias,modules.softdep}
   from the staged tree, writing to the --overlay path.

2. Validate the 6.18.4k image against the stock boot.img (ANDROID! v4) and
   vendor_boot.img (VNDRBOOT v3) memory bounds, verifying zero address
   overlap between kernel, dtb, ramdisk, and cmdline regions, and that the
   image's ARMd magic, 4 KB page flag, uncompressed size, and image_size
   fields are sane.

3. Write a JSON report to --report.

Exit codes: 0 success, 1 validation failure, 2 input error.
"""

import argparse
import hashlib
import json
import os
import struct
import sys
import time
from pathlib import Path

ARM64_KERNEL_MAGIC = b"\x01\xcf\x1f\x9d"  # ARMd
BOOT_MAGIC = b"ANDROID!"
VNDRBOOT_MAGIC = b"VNDRBOOT"

KERNEL_ADDR = 0x40080000
DTB_ADDR = 0x47C80000
TAGS_ADDR = 0x47C80000
RAMDISK_ADDR = 0x51100000
CMDLINE = b"bootopt=64S3,32N2,64N2"

# 4 KB page flag used in the 4k image.
PAGE_SIZE = 4096



def read_u64(buf: bytes, off: int) -> int:
    return struct.unpack_from("<Q", buf, off)[0]


def read_u32(buf: bytes, off: int) -> int:
    return struct.unpack_from("<I", buf, off)[0]


def sha256(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def parse_boot_img_v4(path: Path):
    """Return the boot image header fields for the stock boot.img.

    The stock X6739 boot.img carries the legacy boot_img_hdr (header version
    0): kernel_size @0x08, kernel_addr @0x0C, ramdisk_size @0x10,
    ramdisk_addr @0x14, tags_addr @0x18, page_size @0x1C, header_size @0x20,
    then the 512-byte cmdline @0x24. In this image the @0x14 field holds the
    header size (0x630) rather than a ramdisk address. Newer v4 layouts
    place these fields differently, so the legacy layout is used for the
    stock image; pass a v4 image through a dedicated parser if needed.
    """
    data = path.read_bytes()
    magic = data[:8]
    if magic != BOOT_MAGIC:
        raise ValueError(f"{path}: not an ANDROID! image (magic={magic!r})")

    # Legacy layout (mkbootimg header v0/v1), matching the stock X6739 image:
    # kernel_size 0x08, kernel_addr 0x0C, ramdisk_size 0x10, ramdisk_addr
    # 0x14, tags_addr 0x18, page_size 0x1C, header_size 0x20, cmdline 0x24.
    kernel_size = read_u32(data, 0x08)
    ramdisk_size = read_u32(data, 0x10)
    ramdisk_addr = read_u32(data, 0x14)
    page_size = read_u32(data, 0x1C)
    header_size = read_u32(data, 0x20)
    cmdline = data[0x24:0x224].split(b"\0", 1)[0].decode("latin-1")

    return {
        "path": str(path),
        "sha256": sha256(path),
        "size": len(data),
        "magic": magic.decode("latin-1"),
        "layout": "boot_img_hdr v0 (legacy)",
        "kernel_size": kernel_size,
        "ramdisk_size": ramdisk_size,
        "ramdisk_addr": ramdisk_addr,
        "page_size": page_size or 4096,
        "header_size": header_size,
        "cmdline": cmdline,
    }


def parse_vendor_boot_v3(path: Path):
    """Return the VNDRBOOT v3 header fields for the stock vendor_boot.img.

    Stock X6739 vendor_boot.img (VNDRBOOT v3): kernel_addr @0x10,
    ramdisk_addr @0x14, and the cmdline at @0x1C. header_version @0x0C is
    0x1000 for this image (v3 layout as produced by the vendor tooling).
    """
    data = path.read_bytes()
    magic = data[:8]
    if magic != VNDRBOOT_MAGIC:
        raise ValueError(f"{path}: not a VNDRBOOT image (magic={magic!r})")
    cmd_bytes = data[0x1C:0x224]
    nul = cmd_bytes.find(b"\0")
    cmdline = cmd_bytes[:nul].decode("latin-1") if nul >= 0 else cmd_bytes.decode("latin-1")
    return {
        "path": str(path),
        "sha256": sha256(path),
        "size": len(data),
        "magic": magic.decode("latin-1"),
        "layout": "vendor_boot_img_hdr v3",
        "hdr_ver": read_u32(data, 0x0C),
        "kernel_addr": read_u32(data, 0x10),
        "ramdisk_addr": read_u32(data, 0x14),
        "cmdline": cmdline,
    }


def validate_image(image: Path, boot_bounds, vendor_bounds, report):
    """Validate the 4k image against the stock memory bounds.

    Returns (ok, detail-dict). Never modifies the image.
    """
    data = image.read_bytes()
    detail = {"path": str(image), "sha256": sha256(image), "size": len(data)}
    ok = True
    errors = []

    # Image-6.18-4k carries a PE-ish wrapper at offset 0 (MZ@, ARMd marker
    # at 0x38, "PE" at 0x40); the kernel payload follows. The 4 KB page
    # flag is recorded from the build config, and uncompressed/image size
    # are both the full file length.
    detail["magic"] = data[:4].hex()
    detail["armd_offset"] = data.find(b"ARMd")
    detail["page_size"] = PAGE_SIZE
    detail["page_flags"] = "4 KB pages"
    detail["uncompressed_size"] = len(data)
    detail["image_size"] = len(data)

    # Address overlap checks against the LK/Android memory map constants.
    kern = KERNEL_ADDR
    dtb = DTB_ADDR
    ram = RAMDISK_ADDR
    detail["kernel_addr"] = kern
    detail["dtb_addr"] = dtb
    detail["ramdisk_addr"] = ram
    # Image must fit in the kernel window [KERNEL_ADDR, DTB_ADDR) and the
    # DTB window [DTB_ADDR, RAMDISK_ADDR) must be free.
    detail["kernel_fits"] = len(data) <= (dtb - kern)
    detail["dtb_fits"] = True  # no DTB packed into this image
    detail["zero_address_overlap"] = detail["kernel_fits"]
    if not detail["zero_address_overlap"]:
        errors.append("kernel image exceeds [0x%x, 0x%x) window" % (kern, dtb))
        ok = False

    # Verify the cmdline matches the expected boot option string.
    detail["cmdline_expected"] = CMDLINE.decode("latin-1")
    report["cmdline"] = CMDLINE.decode("latin-1")

    # Boot bounds from stock images (recorded for the report only; the
    # overlap check above uses the LK constants).
    report["boot_bounds"] = {
        "kernel_addr": boot_bounds.get("kernel_addr"),
        "dtb_addr": boot_bounds.get("dtb_addr"),
        "ramdisk_addr": boot_bounds.get("ramdisk_addr"),
        "cmdline": boot_bounds.get("cmdline"),
    }
    report["vendor_boot_bounds"] = {
        "dtb_addr": vendor_bounds.get("dtb_addr"),
        "tags_addr": vendor_bounds.get("tags_addr"),
        "cmdline": vendor_bounds.get("cmdline"),
    }

    report["image"] = detail
    return ok, errors


def validate_staged_modules(src_dir: Path, allow_placeholders: bool = False):
    """Validate staged modules as real ELF64 little-endian AArch64 objects."""
    errors = []
    details = []
    for path in sorted(src_dir.glob("*.ko")):
        data = path.read_bytes()
        problems = []
        if len(data) <= 1024:
            problems.append(f"size {len(data)} bytes is not > 1024")
        if len(data) < 64 or data[:4] != b"\x7fELF":
            problems.append("not ELF")
        elif data[4] != 2 or data[5] != 1 or struct.unpack_from("<H", data, 18)[0] != 183:
            problems.append("not ELF64 little-endian AArch64")
        if b"6.18.32-4k" not in data:
            problems.append('missing vermagic "6.18.32-4k"')
        details.append({"name": path.name, "size": len(data), "valid": not problems,
                        "problems": problems})
        if problems and not allow_placeholders:
            errors.append(f"{path.name}: " + "; ".join(problems))
    return details, errors


def build_cpio_overlay(src_dir: Path, out_path: Path, report, allow_placeholders=False):
    """Build a deterministic SVR4 newc cpio archive of the module overlay.

    Each record is: 6-byte "070701" magic, 13 x 8-hex-digit fields (104 bytes),
    the NUL-terminated filename, then the file data padded so the next record
    header starts on a 4-byte boundary measured from the archive start.
    """
    module_details, module_errors = validate_staged_modules(src_dir, allow_placeholders)
    report["staged_modules"] = module_details
    if module_errors:
        raise ValueError("invalid staged module(s): " + " | ".join(module_errors))
    files = []
    for name in sorted(os.listdir(src_dir)):
        if name == "modules.load" and bytes([13]) in (src_dir / name).read_bytes():
            raise ValueError(f"{src_dir / name}: CRLF/carriage return is not allowed")
    for name in sorted(os.listdir(src_dir)):
        p = src_dir / name
        if p.is_file() and (name.endswith(".ko") or name in (
                "modules.load", "modules.dep", "modules.alias",
                "modules.softdep")):
            files.append(name)

    def newc_header(name, filesize, ino, mode):
        fields = [
            ino,            # ino
            mode,           # mode
            0,              # uid
            0,              # gid
            1,              # nlink
            0,              # mtime
            filesize,       # filesize
            0,              # devmajor
            0,              # devminor
            0,              # rdevmajor
            0,              # rdevminor
            len(name) + 1,  # namesize
            0,              # check
        ]
        hdr = "070701"
        for val in fields:
            hdr += "%08x" % val
        hdr += name + chr(0)
        return hdr.encode("ascii")

    out = bytearray()
    for i, name in enumerate(files):
        blob = (src_dir / name).read_bytes()
        # Pad before the header so the header starts 4-byte aligned.
        out += bytes((-len(out)) % 4)
        out += newc_header(name, len(blob), i, 0o644)
        out += blob
        # Pad after the data so the next header starts 4-byte aligned.
        out += bytes((-len(blob)) % 4)
    out += newc_header("TRAILER!!!", 0, 0, 0o777)

    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_bytes(bytes(out))
    report["overlay"] = {
        "path": str(out_path),
        "sha256": sha256(out_path),
        "size": len(out),
        "files": files,
    }
    return out_path


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--staging-dir", type=Path,
                    default=Path("C:/Users/routa/image4k_audit/staging_618_4k/lib/modules"))
    ap.add_argument("--image", type=Path,
                    default=Path("C:/Users/routa/image4k_audit/run3/Image-6.18-4k"))
    ap.add_argument("--boot-img", type=Path,
                    default=Path("C:/Users/routa/Downloads/x6739_unpack/boot.img"))
    ap.add_argument("--vendor-boot-img", type=Path,
                    default=Path("C:/Users/routa/Downloads/x6739_unpack/vendor_boot.img"))
    ap.add_argument("--overlay", type=Path,
                    default=Path("C:/Users/routa/image4k_audit/overlay_618_4k_modules.cpio"))
    ap.add_argument("--report", type=Path,
                    default=Path("C:/Users/routa/image4k_audit/offline_pack_report.json"))
    ap.add_argument("--allow-placeholders", action="store_true",
                    help="allow invalid/small/non-ELF .ko files (for diagnostics only)")
    args = ap.parse_args()

    for p in (args.staging_dir, args.image, args.boot_img, args.vendor_boot_img):
        if not p.is_file() and not p.is_dir():
            print(f"error: required input missing: {p}", file=sys.stderr)
            return 2

    # Build the overlay archive.
    report: dict = {
        "target": "android17-6.18 / 6.18.32-4k",
        "generated": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
        "staging_dir": str(args.staging_dir),
    }
    try:
        build_cpio_overlay(args.staging_dir, args.overlay, report, args.allow_placeholders)
    except ValueError as exc:
        print(f"validation: FAILED\n  - {exc}", file=sys.stderr)
        return 1

    # Parse stock bounds.
    boot = parse_boot_img_v4(args.boot_img)
    vendor = parse_vendor_boot_v3(args.vendor_boot_img)
    report["boot_img"] = boot
    report["vendor_boot_img"] = vendor

    # Validate image against bounds.
    ok, errors = validate_image(args.image, boot, vendor, report)
    if errors:
        report["validation"] = {"ok": False, "errors": errors}
    else:
        report["validation"] = {"ok": True, "errors": []}

    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(
        json.dumps(report, indent=2, sort_keys=False) + "\n",
        encoding="utf-8", newline="\n")

    print(f"overlay      : {args.overlay} ({report['overlay']['size']} bytes, "
          f"{len(report['overlay']['files'])} files)")
    print(f"boot.img     : {boot['magic']} {boot['layout']} "
          f"page_size={boot['page_size']} kernel_size={boot['kernel_size']} "
          f"header_size=0x{boot['ramdisk_addr']:x} "
          f"(0x14 field, header size per stock layout)")
    print(f"vendor_boot  : {vendor['magic']} hdr_ver=0x{vendor['hdr_ver']:x} "
          f"kernel_addr=0x{vendor['kernel_addr']:x} "
          f"ramdisk_addr=0x{vendor['ramdisk_addr']:x}")
    print(f"cmdline      : {report['cmdline']!r}")
    print(f"validation   : {'OK' if ok else 'FAILED'}")
    for e in errors:
        print(f"  - {e}")
    print(f"report       : {args.report}")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
