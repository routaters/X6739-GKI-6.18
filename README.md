# X6739 — Android 17 / Linux 6.18 GKI Module Port

Out-of-tree module port, compatibility headers, devicetree artifacts, and CI
verification workflows for rebasing the Infinix GT 10 Pro (`X6739` / `mt6893`
family) kernel components from `5.10` toward Android 17 / Linux `6.18`.

Build verification in GitHub Actions confirms compilation, `modpost`, and
metadata checks only. It does not establish device boot, suspend, storage,
display, or peripheral stability on hardware.

## Target & Current Baseline

- **Device target:** Infinix GT 10 Pro (`X6739`)
- **Kernel target / page size:** `android17-6.18` (`6.18.32-4k`, `4 KB` page size, `aarch64`)
- **Build container:** `ghcr.io/feicong/droid-ddk:android17-6.18`
- **Verified SMC ID:** `MTK_SIP_EMIMPU_CONTROL` = `0xC200050B` (`fn_id = 0x050B`, verified from stock `X6739` `emi.ko`)

| Component | Path | Status |
| :--- | :--- | :--- |
| Unified aggregator | `mediatek/mediatek.c` | Builds & passes `modpost` (`4k`) |
| EMI controller | `mediatek/wave2/emi/` | Builds & exports 5 symbols (`4k`) |
| DRAMC | `mediatek/wave2/dramc/` | Builds & exports 4 symbols (`4k`) |
| INFRACFG | `mediatek/wave2/infracfg/` | Builds & passes `modpost` (`4k`) |
| Legacy diagnostic stubs | `mediatek/x6739_stubs.c` | Excluded from build (21 unreferenced; 5 `mmprofile_*` behind disabled `CONFIG_MMPROFILE`) |
| Clocks (`mt6893`) | `mediatek/wave2/clk/` | Builds & exports 59 symbols (`4k`, `clk_mt6893.ko`) |
| Boot profiling | `mediatek/wave3/bootprof/` | Builds as `bootprof.ko`; exposes `/proc/bootprof` (`struct proc_ops`, 6.18) |
| Devinfo (EFUSE) | `mediatek/wave3/devinfo/` | Builds as `nvmem_mtk-devinfo.ko`; exposes `/proc/mtk_devinfo` (`struct proc_ops`, 6.18) |
| SoC metadata | `mediatek/wave3/socinfo/` | Builds as `mtk-socinfo.ko`; exposes `/proc/mtk_socinfo` (`struct proc_ops`, 6.18) |
| Printk control | `mediatek/wave3/printk_ctrl/` | Builds as `mtk_printk_ctrl.ko`; exposes `/proc/mtk_printk_ctrl` (`struct proc_ops` + bounded write, 6.18) |
| Log store | `mediatek/wave3/log_store/` | Builds as `log_store.ko`; exposes `/proc/pl_lk` LK ramoops report (`struct proc_ops`, 6.18) |
| AEE status | `mediatek/wave3/aee_aed/` | Builds as `aee_aed.ko`; exposes `/proc/aed` read-only AEE/AED summary (`struct proc_ops`, 6.18) |
| MR dump | `mediatek/wave3/mrdump/` | Builds as `mrdump.ko`; exposes `/proc/mrdump` read-only `lk-X6739-kaeru.bin` ramoops reservation (`struct proc_ops`, 6.18) |
| IRQ debug | `mediatek/wave3/irq_dbg/` | Builds as `irq-dbg.ko`; exposes `/proc/mtk_irq_dbg` read-only IRQ summary (`irq-dbg-y := irq_dbg.o`, 6.18) |
| Monitor hang | `mediatek/wave3/monitor_hang/` | Builds as `monitor_hang.ko`; exposes `/proc/monitor_hang` with bounded `hb=<0\|1>` toggle via `kstrtouint_from_user` (6.18) |
| AEE reboot status | `mediatek/wave3/aee_rs/` | Builds as `aee_rs.ko`; exposes `/proc/aee_rs` read-only reboot-status helper (`struct proc_ops`, 6.18) |
| AEE hang detector | `mediatek/wave3/aee_hangdet/` | Builds as `aee_hangdet.ko`; exposes `/proc/aee_hangdet` read-only hang-detector status summary (`struct proc_ops`, 6.18) |
| mmprofile status | `mediatek/wave3/mmprofile/` | Builds as `mmprofile.ko`; exposes `/proc/mmprofile` read-only mmprofile summary (`struct proc_ops`, 6.18) |
| pinctrl debug | `mediatek/wave3/pinctrl_dbg/` | Builds as `pinctrl-mtk-common-v2_debug.ko`; exposes `/proc/mtk_pinctrl_dbg` read-only pinctrl summary, referencing `pinctrl@10005000` (`pinctrl-mtk-common-v2_debug-y := pinctrl_mtk_common_v2_debug.o`, 6.18) |
| SPM PMU perf-arm | `mediatek/wave3/swpm_pmu/` | Builds as `mtk-swpm-perf-arm-pmu.ko`; exposes `/proc/mtk_swpm_pmu` read-only SPM PMU perf-arm pmu summary (`mtk-swpm-perf-arm-pmu-y := mtk_swpm_perf_arm_pmu.o`, 6.18) |
| MMC/EMMC debug | `mediatek/wave3/mmc_dbg/` | Builds as `mtk-mmc-dbg.ko`; exposes `/proc/mtk_mmc_dbg` read-only MMC/EMMC summary, referencing `mmc@11230000` and `mmc@11240000` (`mtk-mmc-dbg-y := mtk_mmc_dbg.o`, 6.18) |
| PMIC keys | `mediatek/wave3/pmic_keys/` | Builds as `mtk-pmic-keys.ko`; exposes `/proc/mtk_pmic_keys` read-only pwrap/mt6359p key status (`mtk-pmic-keys-y := mtk_pmic_keys.o`, 6.18) |
| Keypad (KPD) | `mediatek/wave3/kpd/` | Builds as `mtk-kpd.ko`; exposes `/proc/mtk_kpd` read-only keypad status (`mtk-kpd-y := mtk_kpd.o`, 6.18) |
| RTC (mt6397) | `mediatek/wave3/rtc_mt6397/` | Builds as `rtc-mt6397.ko`; exposes `/proc/mtk_rtc` read-only mt6359p-rtc status (`rtc-mt6397-y := rtc_mt6397.o`, 6.18) |
| AUXADC (mt635x) | `mediatek/wave3/auxadc_mt635x/` | Builds as `mt635x-auxadc.ko`; exposes `/proc/mt635x_auxadc` read-only channel status (`mt635x-auxadc-y := mt635x_auxadc.o`, 6.18) |
| Clock buffer | `mediatek/wave3/clkbuf/` | Builds as `clkbuf.ko`; exposes `/proc/mtk_clkbuf` read-only clock-buffer topology (`clkbuf.o`, 6.18) |
| MT6360 regulator | `mediatek/wave3/mt6360_reg/` | Builds as `mt6360-regulator.ko`; exposes `/proc/mt6360_regulator` read-only MT6360 PMIC regulator topology (`mt6360-regulator-y := mt6360_regulator.o`, I2C-5 `11f00000.i2c` `5-0034`, `mt6360_pmic`/`mt6360_ldo`, 6.18) |
| MT6315 regulator | `mediatek/wave3/mt6315_reg/` | Builds as `mt6315-regulator.ko`; exposes `/proc/mt6315_regulator` read-only MT6315 PMIC regulator summary over SPMI (`mt6315-regulator-y := mt6315_regulator.o`, `10027000.spmi:mt6315@{3,6,7}`, 6.18) |
| SLBC system summary | `mediatek/wave3/mtk_slbc/` | Builds as `mtk_slbc.ko`; exposes `/proc/mtk_slbc` read-only system-level SLBC buffer cache summary (`mtk_slbc.o`, 6.18) |
| SLBC MT6893 platform | `mediatek/wave3/slbc_mt6893/` | Builds as `slbc_mt6893.ko`; exposes `/proc/slbc_mt6893` read-only summary referencing `platform/slbc` (`slbc_mt6893.o`, 6.18) |
| MMSRAM | `mediatek/wave3/mmsram/` | Builds as `mmsram.ko`; exposes `/proc/mmsram` read-only summary referencing `1f005000.mmsram` (`mmsram.o`, 6.18) |
| FocalTech FT3681 touch | `mediatek/wave3/focaltech_ft3681/` | Builds as `focaltech_ft3681.ko`; exposes `/proc/focaltech_ft3681` read-only panel status referencing `input4` (`mtk-tpd`) on `mt6893` / `X6739` (`obj-m += focaltech_ft3681.o`, 6.18) |
| Adaptive touch (tran-tpd) | `mediatek/wave3/adaptive_ts/` | Builds as `adaptive-ts.ko`; exposes `/proc/adaptive_ts` read-only adaptive touch status referencing platform driver `tran-tpd` on `platform/touch` (`adaptive-ts-y := adaptive_ts.o`, 6.18) |
| Haptic IC / NV-data | `mediatek/wave3/haptic_nv/` | Builds as `haptic_nv.ko`; exposes `/proc/haptic_nv` read-only haptic IC/NV-data status referencing `input6` on I2C `7-0058` (`obj-m += haptic_nv.o`, 6.18) |
| MT6360 PMU charger | `mediatek/wave3/mt6360_chg/` | Builds as `mt6360_pmu_chg.ko`; exposes `/proc/mt6360_pmu_chg` read-only charger status referencing I2C-5 `11f00000.i2c` (`5-0034`, `mt6360_chg.2.auto`) (`obj-m += mt6360_pmu_chg.o`, 6.18) |
| HL7138 external charger | `mediatek/wave3/hl7138/` | Builds as `hl7138.ko`; exposes `/proc/hl7138` read-only external charger status referencing buses `3-0067` and `11-0055` (`obj-m += hl7138.o`, 6.18) |
| DVFSRC | `mediatek/wave2/dvfsrc/` | Deferred (uses removed pre-5.10 `pm_qos_*` class/notifier APIs) |
| SCPSYS | `mediatek/wave2/scpsys/` | Deferred (uses `builtin_platform_driver()`, in-tree core) |
| Full kernel image (4k) | `.github/workflows/build-gki-image-4k.yml` | Builds `Image-6.18-4k` (`45,918,720` bytes, `31/31` fragment options `=y`) |
| First-stage config fragment | `port_618/x6739_gki_618.fragment` | Verified against `android17-6.18` Kconfig (`CONFIG_ARM64_4K_PAGES=y`) |

## Repository Layout

- `compat/` — Minimal compatibility headers bridging `5.10`/`6.6` vendor expectations to `6.18`.
- `dts/` — Device-tree inputs and flattened reference outputs.
- `mediatek/` — Ported MediaTek modules, `Kbuild`, and `wave2/`/`wave3/` subsystem trees.
- `port_618/` — Port configuration and `6.18`-specific staging files.
- `scripts/` — Helper scripts for lint, DTB decompilation, and build checks,
  including `stage_modules_618.py` (validates ELF `.modinfo` `vermagic=` and
  stages compiled `6.18.32-4k` `.ko` files with `modules.load`,
  `modules.dep`, `modules.alias`, `modules.softdep`,
  `staging_manifest.json` and `unported_vendor_gaps.json` into an external
  directory, deduplicating prefixed build copies onto their canonical names,
  and (with `--image-config config-6.18-4k`) classifying stock entries by the
  `=y` symbols in the full 4k image config while keeping the buckets disjoint
  and summing to the 184-entry stock total)
  and `pack_offline_618_check.py` (builds a deterministic SVR4 `newc` cpio
  overlay of the staged modules and validates `Image-6.18-4k` against the
  stock `boot.img` / `vendor_boot.img` memory bounds, writing an offline pack
  report).
- `scripts/stage_modules_618.py` — rebuilds the 184-entry stock accounting
  with the informational `subclock_coverage` annotation (`SUBCLOCK_COVERED_BY
  = "clk_mt6893.ko"`: the 34 stock clock-domain entries are covered by the
  MT6893 clock aggregator, leaving `hardware_peripheral_remaining = 93`
  inside the unchanged `unported = 127` total; 24 `=y` + 7 GKI core +
  26 staged/absorbed + 127 unported = 184, zero overlap). `EXPECTED_NAMES`
  carries all thirty `wave3` module names (35 entries with the 5 base
  modules) and `WAVE3_STOCK_TARGETS` maps all thirty; no
  `clk-mt6893-*.ko` entry is moved out of the `unported` bucket or added to
  `OOT_RENAME_MAP` / `ABSORBED_ALIASES`. The delete-only
  `scripts/annotate-subclock-coverage` branch artifact is removed.
- `archive/` — Historical snapshots kept for reference only (not built by CI).
- `.github/workflows/` — Automated `lint`, `decompile-dtb`, `build-module`, `verify-kconfig`, and `build-image-4k` checks.
- `PORT_NOTES.md` — Detailed migration notes across kernel revisions.
- `SECURITY.md` — Private vulnerability reporting policy.
- `COPYING` and `LICENSES/` — Dual licensing layout (`GPL-2.0-only` and `MIT`).

## Workflow & Contribution Rules

- Keep `main` protected; develop and debug changes on dedicated branches (`feat/...` or `debug/...`) and merge via pull request after `lint`, `decompile-dtb`, and `build-module` pass.
- Preserve UTF-8 without BOM and LF line endings (enforced by `.gitattributes`).
- Prefix commit subjects by area (`clk:`, `emi:`, `dramc:`, `infracfg:`, `compat:`, `dts:`, `ci:`, `docs:`) and include `Signed-off-by:`.
- Do not commit raw partition dumps (`boot.img`, `vendor_boot.img`, `nvram`, `persist`), credentials, or binaries larger than `50 MB`.

## Licensing

See `COPYING` and `LICENSES/`. Kernel-derived code follows `GPL-2.0-only` (preserving upstream copyright notices), while original build scripts and CI workflows use `MIT`.
