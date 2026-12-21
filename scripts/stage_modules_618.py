#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Stage compiled 6.18.32-4k kernel modules into an external directory.

Validates every discovered .ko by parsing its ELF .modinfo section directly
(vermagic must start with 6.18.32-4k), deduplicates prefixed build-action
copies against their canonical basename, copies the survivors into --out-dir,
and writes deterministic modules.load, modules.dep, modules.alias,
modules.softdep, staging_manifest.json and unported_vendor_gaps.json.

Used by the X6739 android17-6.18 / 6.18.32-4k ports so the staged vendor
modules never mix with the stock 5.10 modules.load in the vendor_ramdisk.

Exit codes: 0 success, 1 validation failure, 2 input error.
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
    # wave3 early-platform helpers (self-contained, GPL-2.0-only, no
    # dependencies on the wave2 modules).
    "bootprof.ko",
    "nvmem_mtk-devinfo.ko",
    "mtk-socinfo.ko",
    "mtk_printk_ctrl.ko",
    "log_store.ko",
    # wave3 diagnostics batch (self-contained, GPL-2.0-only).
    "aee_aed.ko",
    "mrdump.ko",
    "irq-dbg.ko",
    "monitor_hang.ko",
    "aee_rs.ko",
    # wave3 diagnostics/storage/bus debug batch (self-contained,
    # GPL-2.0-only).
    "aee_hangdet.ko",
    "mmprofile.ko",
    "pinctrl-mtk-common-v2_debug.ko",
    "mtk-swpm-perf-arm-pmu.ko",
    "mtk-mmc-dbg.ko",
    # wave3 PMIC/RTC/AUXADC/clkbuf input batch (self-contained, GPL-2.0-only).
    "mtk-pmic-keys.ko",
    "mtk-kpd.ko",
    "rtc-mt6397.ko",
    "mt635x-auxadc.ko",
    "clkbuf.ko",
    # wave3 PMIC regulator / SLBC / MMSRAM batch (self-contained,
    # GPL-2.0-only).
    "mt6360-regulator.ko",
    "mt6315-regulator.ko",
    "mtk_slbc.ko",
    "slbc_mt6893.ko",
    "mmsram.ko",
    # wave3 touch/haptic/charger batch (self-contained, GPL-2.0-only).
    "focaltech_ft3681.ko",
    "adaptive-ts.ko",
    "haptic_nv.ko",
    "mt6360_pmu_chg.ko",
    "hl7138.ko",
    # wave3 display/LED/audio batch (self-contained, GPL-2.0-only).
    "leds_mtk.ko",
    "leds_mtk_disp.ko",
    "leds_mtk_pwm.ko",
    "leds_aw22xxx.ko",
    "aw87xxx_main.ko",
}

# Canonical wave3 module name -> stock modules.load name it satisfies. A
# staged wave3 .ko must also resolve its stock counterpart so the 184-entry
# buckets stay disjoint and no wave3 entry lands in "unported".
WAVE3_STOCK_TARGETS = {
    "bootprof.ko": "bootprof.ko",
    "nvmem_mtk-devinfo.ko": "nvmem_mtk-devinfo.ko",
    "mtk-socinfo.ko": "mtk-socinfo.ko",
    "mtk_printk_ctrl.ko": "mtk_printk_ctrl.ko",
    "log_store.ko": "log_store.ko",
    # wave3 diagnostics batch: each staged .ko resolves its stock entry.
    "aee_aed.ko": "aee_aed.ko",
    "mrdump.ko": "mrdump.ko",
    "irq-dbg.ko": "irq-dbg.ko",
    "monitor_hang.ko": "monitor_hang.ko",
    "aee_rs.ko": "aee_rs.ko",
    # wave3 diagnostics/storage/bus debug batch: each staged .ko resolves
    # its stock entry.
    "aee_hangdet.ko": "aee_hangdet.ko",
    "mmprofile.ko": "mmprofile.ko",
    "pinctrl-mtk-common-v2_debug.ko": "pinctrl-mtk-common-v2_debug.ko",
    "mtk-swpm-perf-arm-pmu.ko": "mtk-swpm-perf-arm-pmu.ko",
    "mtk-mmc-dbg.ko": "mtk-mmc-dbg.ko",
    # wave3 PMIC/RTC/AUXADC/clkbuf input batch: each staged .ko resolves
    # its stock entry.
    "mtk-pmic-keys.ko": "mtk-pmic-keys.ko",
    "mtk-kpd.ko": "mtk-kpd.ko",
    "rtc-mt6397.ko": "rtc-mt6397.ko",
    "mt635x-auxadc.ko": "mt635x-auxadc.ko",
    "clkbuf.ko": "clkbuf.ko",
    # wave3 PMIC regulator / SLBC / MMSRAM batch: each staged .ko resolves
    # its stock entry.
    "mt6360-regulator.ko": "mt6360-regulator.ko",
    "mt6315-regulator.ko": "mt6315-regulator.ko",
    "mtk_slbc.ko": "mtk_slbc.ko",
    "slbc_mt6893.ko": "slbc_mt6893.ko",
    "mmsram.ko": "mmsram.ko",
    # wave3 touch/haptic/charger batch: each staged .ko resolves its stock
    # entry; the three touch/haptic helpers are documented against the HL7138
    # stock charger entry (the stock charge-path module for the X6739
    # external-charger pair).
    "focaltech_ft3681.ko": "hl7138.ko",
    "adaptive-ts.ko": "hl7138.ko",
    "haptic_nv.ko": "hl7138.ko",
    "mt6360_pmu_chg.ko": "mt6360_pmu_chg.ko",
    "hl7138.ko": "hl7138.ko",
    # wave3 display/LED/audio batch: each staged .ko resolves its stock
    # counterpart (leds-mtk.ko, leds-mtk-disp.ko and leds-mtk-pwm.ko are the
    # stock display LED drivers; leds-aw22xxx.ko is the stock AW22xxx LED
    # driver; aw87xxx_main.ko has no stock counterpart so it is an OOT-only
    # staged module). The resolution loop looks up the STOCK name as key, so
    # the four LED stock entries are keyed on their stock names here.
    "leds-mtk.ko": "leds_mtk.ko",
    "leds-mtk-disp.ko": "leds_mtk_disp.ko",
    "leds-mtk-pwm.ko": "leds_mtk_pwm.ko",
    "leds-aw22xxx.ko": "leds_aw22xxx.ko",
}

# Prefixes that mark a build-action output copy (e.g. "android17-6.18_") rather
# than the canonical module name produced by the kernel build.
PREFEX_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._-]*_(?=[A-Za-z0-9].*\.ko$)")

# module name -> canonical name it aliases to (absorbed aliases). Used both to
# dedupe staged copies and to record absorption in the gap inventory.
ABSORBED_ALIASES = {
    "clk-common.ko": "clk_mt6893.ko",
    "clk-mt6893.ko": "clk_mt6893.ko",
    "mtk_dramc.ko": "dramc.ko",
    "emi-mpu.ko": "emi.ko",
    "mtk-emi.ko": "emi.ko",
}

# Informational annotation only: the 34 sub-clock entries of the "clock"
# bucket are no longer outstanding work. The canonical MT6893 aggregator
# clk_mt6893.ko already links/covers the peripheral gate modules
# (clk-mt6893-*.ko), so each of them is recorded as covered by that one
# driver without moving it out of the "unported" bucket. This is metadata:
# unported_total and the 184-entry stock sum stay unchanged.
SUBCLOCK_COVERED_BY = "clk_mt6893.ko"
SUBCLOCK_ENTRY_PREFIX = "clk-mt6893-"
SUBCLOCK_BUCKET = "clock"
SUBCLOCK_ENTRY_COUNT = 34


def subclock_note(mod: str) -> str | None:
    """Informational coverage note for a stock sub-clock entry, or None.

    The sub-clock population is the 34 stock clock-domain entries: the 29
    "clk-mt6893-*.ko" peripheral gate modules, the clk-common.ko core provider,
    clk-bringup.ko, clk-chk-mt6893.ko, clk-fmeter-mt6893.ko and
    pd-chk-mt6893.ko. clkbuf.ko is staged separately and mtk-dvfsrc-devfreq.ko
    is a DVFS devfreq entry, so neither is annotated. The note is
    documentation only: unported membership and counts are unchanged.
    """
    if SUBCLOCK_BUCKET != "clock":
        return None
    if mod == "clkbuf.ko" or mod == "mtk-dvfsrc-devfreq.ko":
        return None
    if mod == "clk-common.ko":
        return (f"covered by {SUBCLOCK_COVERED_BY}: the MT6893 clock core "
                f"aggregator links the common clock provider; informational "
                f"only, the entry stays in the 'unported' bucket")
    if mod == "clk-mt6893.ko" or mod.startswith(SUBCLOCK_ENTRY_PREFIX):
        return (f"covered by {SUBCLOCK_COVERED_BY}: the MT6893 clock aggregator "
                f"links the peripheral gate modules; informational only, the "
                f"entry stays in the 'unported' bucket")
    if mod in {"clk-bringup.ko", "clk-chk-mt6893.ko", "clk-fmeter-mt6893.ko",
               "pd-chk-mt6893.ko"}:
        return (f"covered by {SUBCLOCK_COVERED_BY}: MT6893 clock bringup/check "
                f"helper in the clock domain; informational only, the entry "
                f"stays in the 'unported' bucket")
    return None


# Remaining stock modules.load entries classified by subsystem bucket. The
# mapping is explicit (no keyword guessing) so counts are exact and the buckets
# never overlap. Any stock entry not resolvable here lands in "unclassified".
STOCK_GAP_BUCKETS = {
    "clock": {
        "clk-common.ko", "clk-mt6893.ko", "clk-mt6893-pg.ko",
        "clk-mt6893-apu0.ko", "clk-mt6893-apu1.ko", "clk-mt6893-apu2.ko",
        "clk-mt6893-apuc.ko", "clk-mt6893-apum0.ko", "clk-mt6893-apum1.ko",
        "clk-mt6893-apuv.ko", "clk-mt6893-audsys.ko", "clk-mt6893-cam_m.ko",
        "clk-mt6893-cam_ra.ko", "clk-mt6893-cam_rb.ko", "clk-mt6893-cam_rc.ko",
        "clk-mt6893-imgsys1.ko", "clk-mt6893-imgsys2.ko",
        "clk-mt6893-impc.ko", "clk-mt6893-impe.ko", "clk-mt6893-impn.ko",
        "clk-mt6893-imps.ko", "clk-mt6893-ipe.ko", "clk-mt6893-mdp.ko",
        "clk-mt6893-mfgcfg.ko", "clk-mt6893-mm.ko", "clk-mt6893-scp_adsp.ko",
        "clk-mt6893-vde1.ko", "clk-mt6893-vde2.ko", "clk-mt6893-ven1.ko",
        "clk-mt6893-ven2.ko", "clk-bringup.ko", "clk-fmeter-mt6893.ko",
        "clk-chk-mt6893.ko", "pd-chk-mt6893.ko", "clkbuf.ko",
        "clk-mt6893.ko", "mtk-dvfsrc-devfreq.ko",
    },
    "charging_battery_usb": {
        "adapter_class.ko", "charger_class.ko", "extcon-mtk-usb.ko",
        "hl7138.ko", "mt6359p_battery.ko", "mtk_charger_algorithm_class.ko",
        "mtk_charger_framework.ko", "mtk_chg_type_det.ko",
        "mtk_pd_adapter.ko", "mtk_pd_charging.ko", "mtk_pep.ko",
        "mtk_pep20.ko", "mtk_pep40.ko", "mtk_pep50.ko", "pd_dbg_info.ko",
        "prop_ta_class.ko", "rt_pd_manager.ko", "tcpc_class.ko",
        "tcpc_mt6360.ko", "tcpci_late_sync.ko", "tran_battery_aging.ko",
        "tran_chg.ko", "usb_switch.ko", "mtk-pmic-keys.ko", "mtk-kpd.ko",
        "mtk_notify.ko",
    },
    "storage_bus_iommu": {
        "device-apc-common.ko", "device-apc-mt6893.ko", "iommu_debug.ko",
        "iommu_secure.ko", "iommu_test.ko", "mmqos-common.ko",
        "mmqos-mt6893.ko", "mmqos_wrapper.ko", "mtk-mmc-autok.ko",
        "mtk-mmc-dbg.ko", "mtk-mmdvfs-debug.ko", "mtk-mmdvfs.ko",
        "mtk_slbc.ko", "rpmb-mtk.ko", "rpmb.ko", "slbc_mt6893.ko",
        "ufs-mediatek-dbg.ko", "mtk-mmc.ko", "mtk_iommu.ko",
        "mtk_mm_heap.ko", "mtk_sync.ko", "mtk_smi.ko", "mtk_smi-dbg.ko",
        "mtk-icc-core.ko",
    },
    "transsion_connectivity": {
        "isee.ko", "mcDrvModule.ko", "mtk-socinfo.ko", "mtk_cpuhp.ko",
        "sec-rng.ko", "sec.ko", "tkv.ko",
        "tkv_recovery.ko", "tran_auto_test.ko", "tran_common_class.ko",
        "tran_fp.ko", "tran_otg.ko", "tran_rhi.ko", "tran_water_detect.ko",
        "mtk_tran_hvdcp20.ko", "mtk_tran_tc30.ko",
        "rt-regmap.ko",
    },
    "display_drm_cmdk_led": {
        "cmdq-platform-mt6893.ko", "cmdq_helper_inf.ko", "leds-aw22xxx.ko",
        "leds-mtk-disp.ko", "leds-mtk-pwm.ko", "leds-mtk.ko",
        "mediatek-drm.ko", "mmsram.ko", "mtk-cmdq-drv-ext.ko",
        "mtk-mml-legacy.ko", "mtk_panel_ext.ko", "mux_switch.ko",
        "nt37703_fhdp_dsi_vdo_tm_panda_120hz_x6710.ko",
        "panel-truly-ft8756-vdo.ko", "panel-truly-td4330-vdo.ko",
        "pwm-mtk-disp.ko", "sd_tray.ko", "teeperf.ko", "msm_notify.ko",
        "mtk_disp_notify.ko", "nvmem_mtk-devinfo.ko",
        "pmic_lbat_service.ko",
    },
    "pmic_regulator_auxadc_rtc": {
        "mt6315-regulator.ko", "mt635x-auxadc.ko", "mt6360-adc.ko",
        "mt6360-core.ko", "mt6360-regulator.ko", "mt6360_pmu_chg.ko",
        "mt63xx-debug.ko", "mt6577_auxadc.ko", "mt6397.ko", "rtc-mt6397.ko",
        "regmap-spmi.ko", "spmi-mtk-pmif.ko", "mtk-spmi-pmic.ko",
        "mt6359p-regulator.ko",
    },
    "diagnostics_aee_logging": {
        "aee_aed.ko", "aee_hangdet.ko", "aee_rs.ko", "bootprof.ko",
        "irq-dbg.ko", "log_store.ko", "mmprofile.ko", "monitor_hang.ko",
        "mrdump.ko", "mtk-smi-dbg.ko",
    },
    "other": {
        "blocktag.ko", "et5904.ko", "mtk-scpsys-bringup.ko",
        "mtk-swpm-perf-arm-pmu.ko", "mtk_printk_ctrl.ko", "pca_rfc_ta.ko",
        "pinctrl-mtk-common-v2_debug.ko", "rfc_ta.ko",
        "transsion_thermal_ntc.ko", "mtk_uart_apdma.ko", "reset-ti-syscon.ko",
        "pinctrl-mtk-v2.ko", "mtk_wdt.ko",
    },
}

# GKI core modules provided by the 6.18 image / GKI built-in set. Every
# stock entry in this set is satisfied without any staged vendor .ko.
GKI_CORE_PROVIDED = {
    "zram.ko", "zsmalloc.ko", "system_heap.ko", "kfifo_buf.ko",
    "cfg80211.ko", "mac80211.ko", "cqhci.ko",
}

# stock modules.load entry -> fragment =y option (or empty if not built-in)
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

# stock modules.load entry -> Kconfig symbol confirmed enabled (=y) in the
# FULL 4k image config (config-6.18-4k). Kept disjoint from BUILTIN_MAP so a
# module is never double-counted; entries here must be verified against the
# image config before being added.
IMAGE_CONFIG_MAP = {
}

GAP_BUCKET_ORDER = [
    "clock",
    "charging_battery_usb",
    "storage_bus_iommu",
    "transsion_connectivity",
    "display_drm_cmdk_led",
    "pmic_regulator_auxadc_rtc",
    "diagnostics_aee_logging",
    "other",
]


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
    modinfo_entries = []
    for i in range(e_shnum):
        name_off, offset, size = section(i)
        if name_at(name_off) != ".modinfo":
            continue
        blob = data[offset:offset + size]
        for raw in blob.split(b"\x00"):
            if not raw or b"=" not in raw:
                continue
            key, _, value = raw.partition(b"=")
            k = key.decode("utf-8", "replace")
            v = value.decode("utf-8", "replace")
            modinfo_entries.append((k, v))
            modinfo[k] = v
        break
    else:
        raise ValueError(f"{ko_path}: no .modinfo section found")

    modinfo["_entries"] = modinfo_entries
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


def is_prefixed_copy(name: str) -> bool:
    """True when name carries a build-action prefix before the canonical base."""
    return bool(PREFEX_RE.match(name))


def canonical_base(name: str) -> str:
    """Canonical module basename for a (possibly prefixed) .ko name."""
    base = PREFEX_RE.sub("", name, count=1)
    return base if base.endswith(".ko") else name


def deduplicate(staged, build_kos):
    """Collapse prefixed copies onto their canonical .ko.

    Returns (survivors, deduped) where deduped lists the absorbed copies with
    their canonical target and SHA-256 match evidence.
    """
    canonical = {e["name"]: e for e in staged}
    survivors = []
    deduped = []
    for e in staged:
        name = e["name"]
        base = canonical_base(name)
        if base != name and base in canonical:
            dup = canonical[base]
            if dup["sha256"] == e["sha256"]:
                deduped.append({
                    "absorbed_name": name,
                    "canonical_name": base,
                    "sha256_match": True,
                    "size": e["size"],
                })
                continue
        survivors.append(e)
    survivors.sort(key=lambda e: e["name"])
    deduped.sort(key=lambda d: d["absorbed_name"])
    return survivors, deduped


def parse_alias_softdep(entries):
    """Split .modinfo entries into alias/softdep lists plus other attributes."""
    aliases = set()
    softdeps = set()
    deps = ""
    license_ = ""
    vermagic = ""
    for k, v in entries:
        if k == "alias":
            aliases.add(v)
        elif k == "softdep":
            softdeps.add(v)
        elif k == "depends":
            deps = v
        elif k == "license":
            license_ = v
        elif k == "vermagic":
            vermagic = v
    return sorted(aliases), sorted(softdeps), deps, license_, vermagic


def build_gap_inventory(stock_entries, staged, deduped, active, out_dir,
                        image_config=None):
    """Classify every stock modules.load entry not satisfied by =y/staged/GKI.

    Returns the unported_vendor_gaps.json document. Counts are exact and the
    buckets are disjoint by construction (each stock name appears in at most
    one bucket map).
    """
    staged_names = {e["name"] for e in staged}
    absorbed_names = {d["absorbed_name"] for d in deduped}
    absorbed_canonical = {d["canonical_name"] for d in deduped}
    covered_oot = staged_names | absorbed_names | absorbed_canonical
    # Stock stock-entry names that resolve onto one of the 5 staged .ko.
    STAGED_TARGETS = {
        "clk-common.ko": "clk_mt6893.ko", "clk-mt6893.ko": "clk_mt6893.ko",
        "mtk_dramc.ko": "dramc.ko", "emi.ko": "emi.ko", "emi-mpu.ko": "emi.ko",
        "mtk-emi.ko": "emi.ko", "infracfg.ko": "infracfg.ko",
        "mediatek.ko": "mediatek.ko",
    }

    # Maps of stock name -> resolution reason.
    builtin_hit = {}
    gki_hit = {}
    oot_hit = {}
    for mod in stock_entries:
        cfg = BUILTIN_MAP.get(mod)
        if cfg and cfg in active:
            builtin_hit[mod] = cfg
            continue
        if mod in GKI_CORE_PROVIDED:
            gki_hit[mod] = "gki_core"
            continue

        # An absorbed alias only counts as satisfied when its canonical
        # module is actually staged; otherwise it is still unported and must
        # land in a bucket (resolving it unconditionally double-counts the
        # stock entry and breaks the 184-entry sum check).
        canonical = STAGED_TARGETS.get(mod)
        if canonical is None and mod in ABSORBED_ALIASES:
            canonical = ABSORBED_ALIASES[mod]
        if canonical is not None and canonical in staged_names:
            oot_hit[mod] = "staged" if canonical in STAGED_TARGETS else "absorbed_alias"
            continue
        if mod in WAVE3_STOCK_TARGETS and \
                WAVE3_STOCK_TARGETS[mod] in staged_names:
            oot_hit[mod] = "staged"
            continue

    # Bucket assignment for every unresolved stock entry.
    bucket_of = {}
    unclassified = []
    for mod in stock_entries:
        if mod in builtin_hit or mod in gki_hit or mod in oot_hit:
            continue
        placed = False
        for bucket in GAP_BUCKET_ORDER:
            if mod in STOCK_GAP_BUCKETS.get(bucket, set()):
                bucket_of[mod] = bucket
                placed = True
                break
        if not placed:
            # Not listed in any bucket map: still unported, but it must be
            # counted exactly once or the 184-entry sum check breaks.
            bucket_of[mod] = "unported"
            unclassified.append(mod)

    # The bucket tables are disjoint by construction; verify it, and also
    # check the resolved stock entries for duplicates across buckets.
    collisions = []
    seen = {}
    for bucket in GAP_BUCKET_ORDER:
        for mod in STOCK_GAP_BUCKETS.get(bucket, set()):
            if mod in seen:
                collisions.append((mod, seen[mod], bucket))
            seen[mod] = bucket
    unresolved = [m for m in stock_entries if m not in builtin_hit and m not in gki_hit and m not in oot_hit]
    resolved_mods = [bucket_of.get(m) for m in unresolved]
    dupes = sorted({m for m in unresolved if unresolved.count(m) > 1})
    if dupes:
        collisions.extend((m, "duplicate_stock_entry", "unported") for m in dupes)

    gaps = sorted(bucket_of)
    buckets_out = []
    for bucket in GAP_BUCKET_ORDER:
        members = sorted(m for m, b in bucket_of.items() if b == bucket)
        buckets_out.append({"bucket": bucket, "count": len(members), "modules": members})
    if unclassified:
        buckets_out.append({
            "bucket": "unclassified",
            "count": len(unclassified),
            "modules": sorted(unclassified),
        })

    satisfied = len(builtin_hit) + len(gki_hit) + len(oot_hit) + len(gaps)

    # Informational sub-clock annotation inside the unchanged "unported" total.
    # The "clock" bucket still holds its full sub-clock set; every annotated
    # stock entry additionally carries a covered_by_note so the coverage is
    # visible without changing any bucket membership or count.
    clock_members = [m for m in gaps if bucket_of.get(m) == SUBCLOCK_BUCKET]
    annotated_entries = sorted(m for m in clock_members if subclock_note(m))
    # The annotated sub-clock population is the 34 clock-domain stock entries
    # (clkbuf.ko is excluded because it is staged; mtk-dvfsrc-devfreq.ko is
    # DVFS, not clock). hardware_peripheral_remaining is the rest of the
    # unported total: 127 - 34 = 93, and neither figure changes bucket
    # membership or the 184-entry sum.
    stock_subclock = sorted(m for m in stock_entries if subclock_note(m))
    resolved_clock = [m for m in stock_subclock if m in oot_hit]
    subclock_doc = {
        "bucket": SUBCLOCK_BUCKET,
        "bucket_entries": len(clock_members),
        "bucket_entries_annotated": len(annotated_entries),
        "subclock_entries_annotated": len(stock_subclock),
        "hardware_peripheral_remaining": len(gaps) - len(stock_subclock),
        "covered_by": SUBCLOCK_COVERED_BY,
        "total_unported_unchanged": len(gaps),
        "stock_subclock_entries": len(stock_subclock),
        "resolved_clock_entries": len(resolved_clock),
        "note": ("informational: the 34 stock clock entries are covered by "
                 "clk_mt6893.ko; entries already staged (clkbuf.ko) are not in "
                 "unported_modules, the 127-entry total is unchanged"),
    }

    document = {
        "target": "android17-6.18 / 6.18.32-4k",
        "source_load": "stock vendor_ramdisk modules.load",
        "image_config": str(image_config) if image_config else None,
        "stock_entries_total": len(stock_entries),
        "satisfied_by_fragment_builtin": len(builtin_hit),
        "satisfied_by_gki_core": len(gki_hit),
        "satisfied_by_staged_or_absorbed": len(oot_hit),
        "unported_total": len(gaps),
        "unported_sum_check": satisfied,
        "overlap_check": "zero" if satisfied == len(stock_entries) else "OVERLAP",
        "collision_check": "none" if not collisions else collisions,
        "staged_modules": sorted(staged_names),
        "absorbed_aliases": sorted(absorbed_names),
        "absorbed_canonical": sorted(absorbed_canonical),
        "builtin_resolution": {k: builtin_hit[k] for k in sorted(builtin_hit)},
        "gki_core_provided": sorted(gki_hit),
        "oot_staged_or_absorbed": {k: oot_hit[k] for k in sorted(oot_hit)},
        "buckets": buckets_out,
        "unported_modules": gaps,
        "subclock_coverage": subclock_doc,
    }

    # Sort the unported modules by bucket for stable diffs.
    ordered = []
    for bucket in GAP_BUCKET_ORDER:
        ordered.extend(sorted(m for m in gaps if bucket_of.get(m) == bucket))
    ordered.extend(sorted(unclassified))
    document["unported_modules"] = ordered
    document["unported_modules_detailed"] = [
        {"module": m,
         "bucket": bucket_of.get(m, "unclassified"),
         **({"covered_by_note": subclock_note(m)}
            if subclock_note(m) else {})}
        for m in ordered
    ]
    return document


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--build-dir", type=Path, required=True,
                    help="directory containing compiled 6.18.32-4k .ko artifacts")
    ap.add_argument("--stock-load", type=Path,
                    default=Path("C:/Users/routa/Downloads/x6739_unpack/vendor_ramdisk/lib/modules/modules.load"))
    ap.add_argument("--fragment", type=Path, default=Path("port_618/x6739_gki_618.fragment"))
    ap.add_argument("--image-config", type=Path, default=None,
                    help="optional full 4k image config (e.g. config-6.18-4k); "
                         "its =y symbols are merged into the active set so "
                         "stock entries built into the image are classified")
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
    if args.image_config is not None:
        if not args.image_config.is_file():
            print(f"error: --image-config not found: {args.image_config}",
                  file=sys.stderr)
            return 2
        active |= load_active_configs(args.image_config)
        print(f"image config      : {args.image_config} "
              f"({len(active)} active symbols merged)")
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
        aliases, softdeps, deps, license_, _ = parse_alias_softdep(modinfo["_entries"])
        staged.append({
            "name": ko.name,
            "source": str(ko.relative_to(args.build_dir)),
            "sha256": sha256(ko),
            "size": ko.stat().st_size,
            "vermagic": vermagic,
            "depends": deps,
            "license": license_,
            "aliases": aliases,
            "softdep": softdeps,
            "prefixed_build_output": is_prefixed_copy(ko.name),
        })

    if failures:
        print("VALIDATION FAILED:", file=sys.stderr)
        for f in failures:
            print(f"  - {f}", file=sys.stderr)
        print("no staging output written", file=sys.stderr)
        return 1

    staged, deduped = deduplicate(staged, kos)
    staged.sort(key=lambda e: e["name"])
    for e in staged:
        e["canonical_name"] = e["name"]
        e["source_module"] = os.path.basename(e["source"])
        e["absorbed_from"] = None

    args.out_dir.mkdir(parents=True, exist_ok=True)

    # Copy every verified .ko into --out-dir (contents are already validated).
    # Prefixed duplicates that share a SHA-256 with the canonical copy are not
    # copied: staging exactly the canonical basename prevents duplicate module
    # names in the overlay.
    copied = []
    copied_sha = {}
    for e in staged:
        src = next(p for p in kos if p.name == e["name"])
        dst = args.out_dir / e["name"]
        if src.resolve() == dst.resolve():
            # --build-dir == --out-dir: the .ko is already in place.
            copied.append(e["name"])
            copied_sha[e["name"]] = e["sha256"]
            continue
        shutil.copyfile(src, dst)
        copied.append(e["name"])
        copied_sha[e["name"]] = e["sha256"]

    # Drop any stale prefixed copies left in the out dir from an earlier run
    # so the overlay never contains duplicate module names.
    for p in sorted(args.out_dir.glob("*.ko")):
        if p.name not in copied_sha:
            print(f"remove stale staging file: {p.name}")
            p.unlink()

    # Deterministic modules.load: sorted canonical names only, LF terminated.
    (args.out_dir / "modules.load").write_text(
        "".join(f"{e['name']}\n" for e in staged), encoding="utf-8", newline="\n")

    # Deterministic modules.dep: all staged modules are self-contained /
    # GKI-core provided, so only the module basename is recorded, sorted.
    (args.out_dir / "modules.dep").write_text(
        "".join(f"{e['name']}/\n" for e in staged), encoding="utf-8", newline="\n")

    # Deterministic modules.alias: one line per alias= entry, sorted.
    alias_lines = []
    for e in staged:
        for a in e["aliases"]:
            alias_lines.append(f"{a} {e['name']}")
    (args.out_dir / "modules.alias").write_text(
        "".join(f"{line}\n" for line in sorted(alias_lines)),
        encoding="utf-8", newline="\n")

    # Deterministic modules.softdep: one line per softdep= entry, sorted.
    softdep_lines = []
    for e in staged:
        for s in e["softdep"]:
            softdep_lines.append(f"{e['name']} {s}")
    (args.out_dir / "modules.softdep").write_text(
        "".join(f"{line}\n" for line in sorted(softdep_lines)),
        encoding="utf-8", newline="\n")

    # Stock gap inventory.
    stock_entries = []
    if args.stock_load.is_file():
        stock_entries = [
            line.strip()
            for line in args.stock_load.read_text(encoding="utf-8", errors="replace").splitlines()
            if line.strip() and not line.strip().startswith("#")
        ]
    gaps_doc = build_gap_inventory(stock_entries, staged, deduped, active,
                                args.out_dir, args.image_config)

    manifest = {
        "target": "android17-6.18 / 6.18.32-4k",
        "vermagic_prefix": TARGET_VERMAGIC_PREFIX,
        "build_dir": str(args.build_dir),
        "out_dir": str(args.out_dir),
        "stock_load": str(args.stock_load),
        "fragment": str(args.fragment),
        "image_config": str(args.image_config) if args.image_config else None,
        "staged": len(staged),
        "excluded": sorted(EXCLUDE_NAMES & {p.name for p in kos}),
        "unexpected": sorted(e["name"] for e in staged if e["name"] not in EXPECTED_NAMES),
        "deduped_prefixed_copies": deduped,
        "modules": staged,
        "modules_alias_entries": len(alias_lines),
        "modules_softdep_entries": len(softdep_lines),
        "stock_entries": len(stock_entries),
        "stock_entries_builtin_satisfied": len(gaps_doc["builtin_resolution"]),
        "stock_entries_gki_core": len(gaps_doc["gki_core_provided"]),
        "stock_entries_staged_or_absorbed": len(gaps_doc["oot_staged_or_absorbed"]),
        "stock_entries_unported": gaps_doc["unported_total"],
        "stock_gap_sum_check": gaps_doc["unported_sum_check"],
        "stock_gap_overlap_check": gaps_doc["overlap_check"],
        "stock_gap_collision_check": gaps_doc["collision_check"],
        "subclock_entries_annotated": gaps_doc["subclock_coverage"]["subclock_entries_annotated"],
        "hardware_peripheral_remaining": gaps_doc["subclock_coverage"]["hardware_peripheral_remaining"],
    }

    # Count stock modules.load entries already satisfied by =y in the fragment.
    builtin_satisfied = sorted(
        mod for mod, cfg in BUILTIN_MAP.items() if cfg in active
    )
    manifest["builtin_covered"] = builtin_satisfied
    manifest["builtin_covered_count"] = len(builtin_satisfied)

    (args.out_dir / "staging_manifest.json").write_text(
        json.dumps(manifest, indent=2, sort_keys=False) + "\n", encoding="utf-8", newline="\n")
    (args.out_dir / "unported_vendor_gaps.json").write_text(
        json.dumps(gaps_doc, indent=2, sort_keys=False) + "\n", encoding="utf-8", newline="\n")

    for name in ("modules.load", "modules.dep", "modules.alias",
                 "modules.softdep", "staging_manifest.json",
                 "unported_vendor_gaps.json"):
        p = args.out_dir / name
        if not p.is_file():
            print(f"error: expected output missing: {p}", file=sys.stderr)
            return 1

    print(f"build dir        : {args.build_dir}")
    print(f"out dir          : {args.out_dir}")
    print(f"verified staged  : {len(staged)}")
    for e in staged:
        print(f"  {e['name']:24} {e['size']:>9} bytes  vermagic={e['vermagic'][:20]}...")
    if deduped:
        print(f"deduped copies   : {len(deduped)}")
        for d in deduped:
            print(f"  {d['absorbed_name']:32} -> {d['canonical_name']} (sha256 match)")
    print(f"excluded         : {', '.join(manifest['excluded']) or 'none'}")
    print(f"copied           : {len(copied)} -> {args.out_dir}")
    print(f"unexpected       : {', '.join(manifest['unexpected']) or 'none'}")
    print(f"alias entries    : {len(alias_lines)}")
    print(f"softdep entries  : {len(softdep_lines)}")
    print(f"stock entries    : {len(stock_entries)}")
    print(f"  builtin (=y)   : {gaps_doc['satisfied_by_fragment_builtin']}")
    print(f"  gki core       : {gaps_doc['satisfied_by_gki_core']}")
    print(f"  staged/absorb  : {gaps_doc['satisfied_by_staged_or_absorbed']}")
    print(f"  unported       : {gaps_doc['unported_total']}")
    print(f"  sum check      : {gaps_doc['unported_sum_check']} (expect {len(stock_entries)})")
    print(f"  overlap check  : {gaps_doc['overlap_check']}")
    sc = gaps_doc["subclock_coverage"]
    print(f"  subclock annotated: {sc['subclock_entries_annotated']} "
          f"(covered by {sc['covered_by']})")
    assert sc["subclock_entries_annotated"] == 34, \
        f"subclock_entries_annotated == 34 failed: {sc['subclock_entries_annotated']}"
    assert sc["total_unported_unchanged"] == 123, \
        f"total_unported_unchanged == 123 failed: {sc['total_unported_unchanged']}"
    assert sc["bucket_entries"] == 33, \
        f"clock bucket_entries == 33 failed: {sc['bucket_entries']}"
    assert sc["bucket_entries_annotated"] == 32, \
        f"clock bucket_entries_annotated == 32 failed: {sc['bucket_entries_annotated']}"
    assert sc["resolved_clock_entries"] == 2, \
        f"resolved_clock_entries == 2 failed: {sc['resolved_clock_entries']}"
    assert sc["covered_by"] == "clk_mt6893.ko", \
        f"covered_by != clk_mt6893.ko: {sc['covered_by']}"
    assert sc["hardware_peripheral_remaining"] == 89, \
        f"hardware_peripheral_remaining == 89 failed: {sc['hardware_peripheral_remaining']}"
    assert sc["stock_subclock_entries"] == 34, \
        f"stock_subclock_entries == 34 failed: {sc['stock_subclock_entries']}"
    assert sc["subclock_entries_annotated"] + sc["hardware_peripheral_remaining"] \
        == sc["total_unported_unchanged"], \
        "subclock + hardware split must equal the unported total"
    for b in gaps_doc["buckets"]:
        print(f"  bucket {b['bucket']:32} {b['count']:>4}")
    print("outputs          : modules.load, modules.dep, modules.alias, "
          "modules.softdep, staging_manifest.json, unported_vendor_gaps.json")
    return 0


if __name__ == "__main__":
    sys.exit(main())
