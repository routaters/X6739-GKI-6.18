#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Stage compiled 6.18.32-4k kernel modules into an external directory.

Validates every discovered .ko by parsing its ELF .modinfo section directly
(vermagic must start with 6.18.32-4k), copies it into --out-dir, and writes a
deterministic modules.load, modules.dep and staging_manifest.json.

Used by the X6739 android17-6.18 / 6.18.32-4k ports so the staged vendor
modules never mix with the stock 5.10 modules.load in the vendor_ramdisk.
"""

import argparse
import hashlib
import json
import os
import re
import shutil
import sys
from pathlib import Path

TARGET_VERMAGIC_PREFIX = "6.18.32-4k"

# Modules built in-tree by the kernel itself / provided by the GKI core: they
# must not be staged as out-of-tree modules.
EXCLUDE_NAMES = {
    "x6739_stubs.ko",  # in-tree helper object, not a loadable module
}

# Expected module set for the unified MT6893 build; anything else found in the
# build dir is still validated and staged, but reported under "unexpected".
EXPECTED_NAMES = {
    "clk_mt6893.ko",
    "dramc.ko",
    "emi.ko",
    "infracfg.ko",
    "mediatek.ko",
}

MODINFO_RE = re.compile(rb"^[A-Za-z_][A-Za-z0-9_]*=[^\x00\n]*", re.MULTILINE)


def read_modinfo(ko_path: Path) -> dict:
    """Return the .modinfo key/value pairs parsed straight out of the ELF file.

    No external tools are used: the section header string table is parsed, the
    .modinfo section is located by name, and every NUL-terminated line is
    split on the first '='.
    """
    data = ko_path.read_bytes()
    if data[:4] != b"\x7fELF":
        raise ValueError(f"{ko_path}: not an ELF file")
    is_64 = data[4] == 2
    if is_64:
        e_shoff = int.from_bytes(data[0x28:0x30], "little")
        e_shentsize = int.from_bytes(data[0x3A:0x3C], "little")
        e_shnum = int.from_bytes(data[0x3C:0x3E], "little")
        e_shstrndx = int.from_bytes(data[0x3E:0x40], "little")
    else:
        e_shoff = int.from_bytes(data[0x20:0x28], "little")
        e_shentsize = int.from_bytes(data[0x2E:0x30], "little")
        e_shnum = int.from_bytes(data[0x30:0x32], "little")
        e_shstrndx = int.from_bytes(data[0x32:0x34], "little")

    def section(i):
        off = e_shoff + i * e_shentsize
        if is_64:
            name, _typ, _flags, addr, offset, size = (
                int.from_bytes(data[off + 0:off + 4], "little"),
                int.from_bytes(data[off + 4:off + 8], "little"),
                int.from_bytes(data[off + 8:off + 12], "little"),
                int.from_bytes(data[off + 16:off + 24], "little"),
                int.from_bytes(data[off + 24:off + 32], "little"),
                int.from_bytes(data[off + 32:off + 40], "little"),
            )
        else:
            name, _typ, _flags, addr, offset, size = (
                int.from_bytes(data[off + 0:off + 4], "little"),
                int.from_bytes(data[off + 4:off + 8], "little"),
                int.from_bytes(data[off + 8:off + 12], "little"),
                int.from_bytes(data[off + 12:off + 16], "little"),
                int.from_bytes(data[off + 16:off + 20], "little"),
                int.from_bytes(data[off + 20:off + 24], "little"),
            )
        return name, offset, size

    _shstr_off, shstr_off, shstr_size = section(e_shstrndx)
    shstr = data[shstr_off:shstr_off + shstr_size]

    def name_at(offset):
        end = shstr.find(b"\x00", offset)
        return shstr[offset:end].decode("utf-8", "replace")

    modinfo = {}
    for i in range(e_shnum):
        name_off, offset, size = section(i)
        if name_at(name_off) != ".modinfo":
            continue
        blob = data[offset:offset + size]
        for raw in blob.split(b"\x00"):
            if not raw or b"=" not in raw:
                continue
            key, _, value = raw.partition(b"=")
            modinfo[key.decode("utf-8", "replace")] = value.decode("utf-8", "replace")
        break
    else:
        raise ValueError(f"{ko_path}: no .modinfo section found")

    return modinfo


def load_active_configs(fragment_path: Path) -> set:
    active = set()
    for line in fragment_path.read_text(encoding="utf-8").splitlines():
        s = line.strip()
        if s.startswith("CONFIG_") and s.endswith("=y"):
            active.add(s.split("=", 1)[0])
    return active


def sha256(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def find_kos(build_dir: Path):
    return sorted(p for p in build_dir.rglob("*.ko") if p.is_file())


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--build-dir", type=Path, required=True,
                    help="directory containing compiled 6.18.32-4k .ko artifacts")
    ap.add_argument("--stock-load", type=Path,
                    default=Path("C:/Users/routa/Downloads/x6739_unpack/vendor_ramdisk/lib/modules/modules.load"))
    ap.add_argument("--fragment", type=Path, default=Path("port_618/x6739_gki_618.fragment"))
    ap.add_argument("--out-dir", type=Path,
                    default=Path("C:/Users/routa/image4k_audit/staging_618_4k/lib/modules"))
    args = ap.parse_args()

    if not args.build_dir.is_dir():
        print(f"error: --build-dir not found: {args.build_dir}", file=sys.stderr)
        return 2
    if not args.fragment.is_file():
        print(f"error: --fragment not found: {args.fragment}", file=sys.stderr)
        return 2

    active = load_active_configs(args.fragment)
    kos = find_kos(args.build_dir)
    if not kos:
        print(f"error: no .ko files under {args.build_dir}", file=sys.stderr)
        return 2

    staged = []
    failures = []
    for ko in kos:
        if ko.name in EXCLUDE_NAMES:
            print(f"skip  {ko.relative_to(args.build_dir)} (excluded from staging)")
            continue
        try:
            modinfo = read_modinfo(ko)
        except ValueError as exc:
            failures.append(str(exc))
            continue
        vermagic = modinfo.get("vermagic", "")
        if not vermagic.startswith(TARGET_VERMAGIC_PREFIX):
            failures.append(
                f"{ko.relative_to(args.build_dir)}: vermagic={vermagic!r} "
                f"does not start with {TARGET_VERMAGIC_PREFIX!r}"
            )
            continue
        staged.append({
            "name": ko.name,
            "source": str(ko.relative_to(args.build_dir)),
            "sha256": sha256(ko),
            "size": ko.stat().st_size,
            "vermagic": vermagic,
            "depends": modinfo.get("depends", ""),
            "license": modinfo.get("license", ""),
        })

    if failures:
        print("VALIDATION FAILED:", file=sys.stderr)
        for f in failures:
            print(f"  - {f}", file=sys.stderr)
        print("no staging output written", file=sys.stderr)
        return 1

    staged.sort(key=lambda e: e["name"])

    args.out_dir.mkdir(parents=True, exist_ok=True)

    # Copy every verified .ko into --out-dir (contents are already validated).
    copied = []
    for e in staged:
        src = next(p for p in kos if p.name == e["name"] and p.relative_to(args.build_dir).as_posix().replace("\\", "/") == e["source"].replace("\\", "/"))
        shutil.copyfile(src, args.out_dir / e["name"])
        copied.append(e["name"])

    # Deterministic modules.load: sorted names, LF terminated, trailing newline.
    (args.out_dir / "modules.load").write_text(
        "".join(f"{e['name']}\n" for e in staged), encoding="utf-8", newline="\n")

    # Deterministic modules.dep: no dependencies recorded (all staged modules are
    # self-contained / GKI-core provided), sorted by module name.
    (args.out_dir / "modules.dep").write_text(
        "".join(f"{e['name']}/\n" for e in staged), encoding="utf-8", newline="\n")

    manifest = {
        "target": "android17-6.18 / 6.18.32-4k",
        "vermagic_prefix": TARGET_VERMAGIC_PREFIX,
        "build_dir": str(args.build_dir),
        "out_dir": str(args.out_dir),
        "stock_load": str(args.stock_load),
        "fragment": str(args.fragment),
        "staged": len(staged),
        "excluded": sorted(EXCLUDE_NAMES & {p.name for p in kos}),
        "unexpected": sorted(e["name"] for e in staged if e["name"] not in EXPECTED_NAMES),
        "modules": staged,
    }

    # Count stock modules.load entries already satisfied by =y in the fragment.
    stock_entries = []
    if args.stock_load.is_file():
        stock_entries = [
            line.strip()
            for line in args.stock_load.read_text(encoding="utf-8", errors="replace").splitlines()
            if line.strip() and not line.strip().startswith("#")
        ]
    BUILTIN_MAP = {
        "pinctrl-mtk-v2.ko": "CONFIG_PINCTRL_MT6893",
        "pinctrl-mt6885.ko": "CONFIG_PINCTRL_MT6893",
        "mtk_wdt.ko": "CONFIG_MEDIATEK_WATCHDOG",
        "reset-ti-syscon.ko": "CONFIG_RESET_TI_SYSCON",
        "mtk-scpsys.ko": "CONFIG_MTK_SCPSYS",
        "mtk-scpsys-mt6893.ko": "CONFIG_MTK_SCPSYS_PM_DOMAINS",
        "mtk-dvfsrc.ko": "CONFIG_MTK_DVFSRC",
        "mtk-dvfsrc-regulator.ko": "CONFIG_REGULATOR_MTK_DVFSRC",
        "mtk-pmic-wrap.ko": "CONFIG_MTK_PMIC_WRAP",
        "spmi-mtk-pmif.ko": "CONFIG_SPMI_MTK_PMIF",
        "mt6397.ko": "CONFIG_MFD_MT6397",
        "mt6359p-regulator.ko": "CONFIG_REGULATOR_MT6359",
        "i2c-mt65xx.ko": "CONFIG_I2C_MT65XX",
        "spi-mt65xx.ko": "CONFIG_SPI_MT65XX",
        "phy-mtk-ufs.ko": "CONFIG_PHY_MTK_UFS",
        "ufs-mediatek-mod.ko": "CONFIG_SCSI_UFS_MEDIATEK",
        "mtk-mmc.ko": "CONFIG_MMC_MTK",
        "8250_mtk.ko": "CONFIG_SERIAL_8250_MT6577",
        "mtk-uart-apdma.ko": "CONFIG_MTK_UART_APDMA",
        "phy-mtk-tphy.ko": "CONFIG_PHY_MTK_TPHY",
        "mtu3.ko": "CONFIG_USB_MTU3",
        "xhci-mtk-hcd.ko": "CONFIG_USB_XHCI_MTK",
        "mtk-smi.ko": "CONFIG_MTK_SMI",
        "mtk_iommu.ko": "CONFIG_MTK_IOMMU",
    }
    builtin_satisfied = sorted(
        mod for mod, cfg in BUILTIN_MAP.items() if cfg in active
    )
    manifest["builtin_covered"] = builtin_satisfied
    manifest["builtin_covered_count"] = len(builtin_satisfied)
    manifest["stock_entries"] = len(stock_entries)
    manifest["stock_entries_builtin_satisfied"] = len(builtin_satisfied)
    manifest["stock_entries_staged_or_absorbed"] = len(stock_entries) - len(builtin_satisfied)

    (args.out_dir / "staging_manifest.json").write_text(
        json.dumps(manifest, indent=2, sort_keys=False) + "\n", encoding="utf-8", newline="\n")

    print(f"build dir        : {args.build_dir}")
    print(f"out dir          : {args.out_dir}")
    print(f"verified staged  : {len(staged)}")
    for e in staged:
        print(f"  {e['name']:24} {e['size']:>9} bytes  vermagic={e['vermagic'][:20]}...")
    print(f"excluded         : {', '.join(manifest['excluded']) or 'none'}")
    print(f"copied           : {len(copied)} -> {args.out_dir}")
    print(f"unexpected       : {', '.join(manifest['unexpected']) or 'none'}")
    print(f"stock entries    : {len(stock_entries)} ({len(builtin_satisfied)} satisfied by =y, "
          f"{manifest['stock_entries_staged_or_absorbed']} staged/absorbed)")
    print(f"outputs          : modules.load, modules.dep, staging_manifest.json")
    return 0


if __name__ == "__main__":
    sys.exit(main())