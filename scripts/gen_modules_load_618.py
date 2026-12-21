#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Map stock X6739 5.10 modules.load entries to 6.18.32-4k built-in / .ko targets."""

import argparse
from pathlib import Path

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
    "mt6360-core.ko": "CONFIG_MFD_MT6360",
    "mt6360-regulator.ko": "CONFIG_REGULATOR_MT6360",
    "mt6360_pmu_chg.ko": "CONFIG_CHARGER_MT6360",
    "tcpc_mt6360.ko": "CONFIG_TYPEC_MT6360",
    "mt6360-adc.ko": "CONFIG_MEDIATEK_MT6360_ADC",
    "nvmem_mtk-devinfo.ko": "CONFIG_NVMEM_MTK_EFUSE",
    "rtc-mt6397.ko": "CONFIG_RTC_DRV_MT6397",
    "mtk-pmic-keys.ko": "CONFIG_KEYBOARD_MTK_PMIC",
    "mt635x-auxadc.ko": "CONFIG_MEDIATEK_MT6359_AUXADC",
    "mt6577_auxadc.ko": "CONFIG_MEDIATEK_MT6577_AUXADC",
    "mediatek-drm.ko": "CONFIG_DRM_MEDIATEK",
    "pwm-mtk-disp.ko": "CONFIG_PWM_MTK_DISP",
    "mt6315-regulator.ko": "CONFIG_REGULATOR_MT6315",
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

OOT_RENAME_MAP = {
    "clk-mt6893.ko": "clk_mt6893.ko",
    "clk-common.ko": "clk_mt6893.ko",
    "mtk_dramc.ko": "dramc.ko",
    "emi.ko": "emi.ko",
    "emi-mpu.ko": "emi.ko",
    "mtk-emi.ko": "emi.ko",
}

GKI_CORE_PROVIDED = {
    "zram.ko",
    "zsmalloc.ko",
    "system_heap.ko",
    "kfifo_buf.ko",
    "cfg80211.ko",
    "mac80211.ko",
    "cqhci.ko",
}


def load_active_configs(fragment_path: Path) -> set[str]:
    active = set()
    for line in fragment_path.read_text(encoding="utf-8").splitlines():
        s = line.strip()
        if s.startswith("CONFIG_") and s.endswith("=y"):
            active.add(s.split("=", 1)[0])
    return active


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--stock-load", type=Path, required=True)
    ap.add_argument("--fragment", type=Path, default=Path("port_618/x6739_gki_618.fragment"))
    ap.add_argument("--out", type=Path, required=True)
    args = ap.parse_args()

    active = load_active_configs(args.fragment)
    entries = [
        line.strip()
        for line in args.stock_load.read_text(encoding="utf-8", errors="replace").splitlines()
        if line.strip() and not line.strip().startswith("#")
    ]

    oot_out: list[str] = []
    builtin_hits: list[str] = []
    absorbed_hits: list[str] = []
    gki_core_hits: list[str] = []
    remaining: list[str] = []

    for mod in entries:
        cfg = BUILTIN_MAP.get(mod)
        if cfg and cfg in active:
            builtin_hits.append(f"{mod} -> {cfg}=y")
            continue
        if mod in OOT_RENAME_MAP:
            target = OOT_RENAME_MAP[mod]
            if target not in oot_out:
                oot_out.append(target)
            else:
                absorbed_hits.append(f"{mod} -> {target}")
            continue
        if mod in GKI_CORE_PROVIDED:
            gki_core_hits.append(mod)
            continue
        remaining.append(mod)

    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text("\n".join(oot_out) + ("\n" if oot_out else ""), encoding="utf-8", newline="\n")

    print(f"Stock entries    : {len(entries)}")
    print(f"Fragment (=y)    : {len(builtin_hits)}")
    print(f"OOT 6.18 .ko     : {len(oot_out)} -> {oot_out}")
    print(f"Absorbed aliases : {len(absorbed_hits)} -> {absorbed_hits}")
    print(f"GKI core covered : {len(gki_core_hits)} -> {gki_core_hits}")
    print(f"Remaining vendor : {len(remaining)}")


if __name__ == "__main__":
    main()
