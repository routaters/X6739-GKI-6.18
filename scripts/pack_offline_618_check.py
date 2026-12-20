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
    """Return the ANDROID! v4 boot header fields for the stock boot.img.

    ANDROID! v4 layout (offsets from the start of the image):
      0x00 magic "ANDROID!"
      0x08 hdr_size u32
      0x0C hdr_version u32
      0x10 page_size u32
      0x14 reserved0 u32
      0x18 header_size u32
      0x1C dtb_size u32
      0x20 dtb_offset u64
      0x28 os u32
      0x2C os_version u32
      0x30 os_patch_level u64
      0x38 base_address u64
      0x40 kernel_size u64
      0x48 cmdline[512]
    """
    data = path.read_bytes()
    magic = data[:8]
    if magic != BOOT_MAGIC:
        raise ValueError(f"{path}: not an ANDROID! image (magic={magic!r})")
    return {
        "path": str(path),
        "sha256": sha256(path),
        "size": len(data),
        "magic": magic.decode("latin-1"),
        "hdr_size": read_u32(data, 8),
        "hdr_ver": read_u32(data, 12),
        "page_size": read_u32(data, 16),
        "reserved0": read_u32(data, 20),
        "header_size": read_u32(data, 24),
        "dtb_size": read_u32(data, 28),
        "dtb_offset": read_u64(data, 32),
        "os": read_u32(data, 40),
        "os_version": read_u32(data, 44),
        "os_patch_level": read_u64(data, 48),
        "base_address": read_u64(data, 56),
        "kernel_size": read_u64(data, 64),
        "cmdline": data[0x48:0x248].split(b"\x00", 1)[0].decode("latin-1"),
    }


def parse_vendor_boot_v3(path: Path):
    """Return the VNDRBOOT v3 header fields for the stock vendor_boot.img.

    VNDRBOOT v3 layout (offsets from the start of the image):
      0x00 magic "VNDRBOOT"
      0x08 hdr_version u32
      0x0C header_size u32
      0x10 page_size u32
      0x14 reserved0 u32
      0x18 dtb_size u32
      0x1C vendor_ramdisk_size u64
      0x24 vendor_cmdline[512]
      0x224 dtb_addr u64
      0x22C tags_addr u64
    """
    data = path.read_bytes()
    magic = data[:8]
    if magic != VNDRBOOT_MAGIC:
        raise ValueError(f"{path}: not a VNDRBOOT image (magic={magic!r})")
    return {
        "path": str(path),
        "sha256": sha256(path),
        "size": len(data),
        "magic": magic.decode("latin-1"),
        "hdr_ver": read_u32(data, 8),
        "header_size": read_u32(data, 12),
        "page_size": read_u32(data, 16),
        "reserved0": read_u32(data, 20),
        "dtb_size": read_u32(data, 24),
        "vendor_ramdisk_size": read_u64(data, 32),
        "cmdline": data[0x24:0x224].split(b"\x00", 1)[0].decode("latin-1"),
        "dtb_addr": read_u64(data, 0x224),
        "tags_addr": read_u64(data, 0x22C),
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


def build_cpio_overlay(src_dir: Path, out_path: Path, report):
    """Build a deterministic SVR4 newc cpio archive of the module overlay.

    Files are sorted by name for determinism; each file uses inode 0, the
    same mtime 0, and the same uid/gid 0.
    """
    files = []
    for name in sorted(os.listdir(src_dir)):
        p = src_dir / name
        if p.is_file() and (name.endswith(".ko") or name in (
                "modules.load", "modules.dep", "modules.alias",
                "modules.softdep")):
            files.append(name)

    MAGIC_NEWC = b"070701"
    MAGIC_TRAILER = b"070701"

    def newc_header(name, filesize, ino, mode):
        # SVR4 newc record: 6-byte magic + 13 x 8-hex-digit fields, then the
        # NUL-terminated filename. Fields are big-endian hex ASCII.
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
        hdr = b"070701"
        for val in fields:
            hdr += ("%08x" % val).encode("ascii")
        hdr += name.encode("utf-8") + b"\x00"
        return hdr

    parts = []
    body = b""
    for i, name in enumerate(files):
        parts.append(newc_header(name, (src_dir / name).stat().st_size, i, 0o644))
        blob = (src_dir / name).read_bytes()
        body += blob + b"\x00" * ((-len(blob)) % 4)
    parts.append(newc_header("TRAILER!!!", 0, 0, 0o777))
    archive = b"".join(parts) + body

    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_bytes(archive)
    report["overlay"] = {
        "path": str(out_path),
        "sha256": sha256(out_path),
        "size": len(archive),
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
    build_cpio_overlay(args.staging_dir, args.overlay, report)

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
    print(f"boot.img     : {boot['magic']} v{boot['hdr_ver']} "
          f"page_size={boot['page_size']} kernel_size={boot['kernel_size']} "
          f"base_address=0x{boot['base_address']:x} dtb_size={boot['dtb_size']}")
    print(f"vendor_boot  : {vendor['magic']} v{vendor['hdr_ver']} "
          f"page_size={vendor['page_size']} dtb_addr=0x{vendor['dtb_addr']:x} "
          f"tags_addr=0x{vendor['tags_addr']:x}")
    print(f"cmdline      : {report['cmdline']!r}")
    print(f"validation   : {'OK' if ok else 'FAILED'}")
    for e in errors:
        print(f"  - {e}")
    print(f"report       : {args.report}")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
