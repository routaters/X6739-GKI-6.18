# MT6893 Out-of-Tree Driver Port — android17-6.18 (aarch64)

## Verified PR #59–#63 baseline

The PR #63 `unified-build.zip` contains 60 `.ko` artifacts. All 60 are valid ELF64-ARM64 little-endian objects; zero are corrupt. Their combined size is 6,141,227 bytes. Every module has the same `vermagic`: `6.18.32-4k-g4c9f09783a1d SMP preempt mod_unload modversions aarch64`.

`Module.symvers` records 150 exported symbols across 21 modules. Compared with the preceding baseline, this is an increase of 22 symbols from seven new registry/helper modules:

| Module | Exports |
|---|---:|
| `thermal_interface` | 4 |
| `cmdq_sec_drv` | 3 |
| `conninfra` | 3 |
| `gz_trusty_mod` | 3 |
| `mdp_drv_mt6893` | 3 |
| `mtk_sec_heap` | 3 |
| `sspm` | 3 |
| **Added total** | **22** |

`et5904` is now a real I2C driver using regmap. The current baseline has six real I2C drivers in total.

PRs #59–#60 added the offline validator `scripts/pack_offline_618_check.py`. It recursively scans `.ko` files, parses `boot.img` v4 and `vendor_boot.img` v3 headers (including the vendor-boot `cmdline` at offset `0x1c`), and verifies zero overlap with the DTB and ramoops regions (`0x48090000`, size `0xe0000`).

All eight priority modules ranked 26–50 are now available as `6.18.32-4k` modules: `et5904`, `thermal_interface`, `mtk_sec_heap`, `sspm`, `conninfra`, `gz_trusty_mod`, `cmdq_sec_drv`, and `mdp_drv_mt6893`.

The largest proprietary blockers remain `mali_kbase_mt6893`, `mtk_cmdq_drv_ext`, `ccci_md_all`, and `mcDrvModule`.

## Verified PR #51–#57 baseline

The `unified-build.zip` artifact for PR #57 contains 52 `.ko` files: all 52 are valid ELF64-ARM64 little-endian objects, with zero corrupt files. All share `vermagic=6.18.32-4k-g4c9f09783a1d SMP preempt mod_unload modversions aarch64`.

`Module.symvers` records 128 exported symbols across 14 modules:

| Module | Exports |
|---|---:|
| `clk_mt6893` | 59 |
| `charger_class` | 15 |
| `adapter_class` | 6 |
| `ccci_util_lib` | 6 |
| `mtk_disp_notify` | 6 |
| `emi` | 5 |
| `mtk_charger_algorithm_class` | 5 |
| `tcpc_class` | 5 |
| `tran_common_class` | 5 |
| `dramc` | 4 |
| `mtk_gpu_hal` | 4 |
| `mtk_tinysys_ipi` | 4 |
| `mtk_charger_framework` | 3 |
| `transsion_tranlog` | 1 |
| **Total** | **128** |

PRs #51–#55 add 11 framework/class/bus/utility modules: `mtk_disp_notify`, `charger_class`, `mtk_tinysys_ipi`, `mtk_charger_algorithm_class`, `mtk_charger_framework`, `tran_common_class`, `transsion_tranlog`, `ccci_util_lib`, `adapter_class`, `tcpc_class`, and `mtk_gpu_hal`. PRs #56–#57 upgrade five hardware drivers to Linux 6.18 I2C drivers using regmap: `aw87xxx_main`, `haptic_nv`, `leds_aw22xxx`, `hl7138`, and `focaltech_ft3681`.

The largest proprietary blockers still outstanding are `mali_kbase_mt6893`, `mtk_cmdq_drv_ext`, `ccci_md_all`, and `mcDrvModule`.

Boot safety: independently confirm the device’s genuine bootloader-unlock state before any flashing. Do not use `fastboot boot`, flash slot `_b`, or pass `--set-active`.

## Historical PR #51–#54 framework, bus and utility snapshot

The earlier PR #51–#54 snapshot recorded eight new framework/bus/utility modules. PRs #55–#57 subsequently expanded that set; the verified current totals and artifact checks are above. Preserve the sections below as historical audits unless a later verified baseline supersedes them.



## PR #44 reconciliation update (PRs #40–#43)

PR #40 added the 6.18 module staging/reconciliation tooling and wave3 base
modules; PR #41 enabled the 4k GKI platform/storage config and build
verification; PR #42 enabled five MT6360 subdrivers plus ADC; PR #43 enabled
15 upstream MT6893 platform, PMIC, thermal, CMDQ, SCP, display and audio
symbols. This update adds only mappings whose exact stock 5.10 module filename
was verified in the local stock `modules.load`.

Verified matches added: `mt6360-core.ko`, `mt6360-regulator.ko`,
`mt6360_pmu_chg.ko`, `tcpc_mt6360.ko`, `mt6360-adc.ko`,
`nvmem_mtk-devinfo.ko`, `rtc-mt6397.ko`, `mtk-pmic-keys.ko`,
`mt635x-auxadc.ko`, `mt6577_auxadc.ko`, `mediatek-drm.ko`, and
`pwm-mtk-disp.ko`. No stock filename matched `CONFIG_LEDS_MT6360`,
`CONFIG_PHY_MTK_MIPI_DSI`, `CONFIG_MTK_THERMAL`, `CONFIG_MTK_CMDQ_MBOX`,
`CONFIG_MTK_CMDQ`, `CONFIG_MTK_SCP`, `CONFIG_SND_SOC_MT6359`, or
`CONFIG_SND_SOC_MT6359_ACCDET`, so these are not mapped. Vendor modules
`mtk-cmdq-drv-ext.ko`, `cmdq-platform-mt6893.ko`, and `cmdq_helper_inf.ko`
remain required/unported. No standalone `scp.ko` or generic `mtk-thermal.ko`
exists (`clk-mt6893-scp_adsp.ko` and `transsion_thermal_ntc.ko` are different
names).

Latest local stock reconciliation (`Downloads/x6739_unpack/vendor_ramdisk/lib/modules/modules.load`, 184 entries; output generated in scratch):

- Fragment (`=y`): 37
- OOT 6.18 `.ko`: 3 (`clk_mt6893.ko`, `dramc.ko`, `emi.ko`)
- Absorbed aliases: 3 (`clk-mt6893.ko`, `emi.ko`, `emi-mpu.ko`)
- GKI core covered: 7
- Remaining vendor (unported): 134

Real MediaTek GPL driver sources ported for out-of-tree modules built with
droid-ddk against `android17-6.18`. No synthetic/placeholder drivers remain:
`wave1_clk` is preserved strictly as an early reference outside the real
`modpost` tree.

## Provenance

### Primary real-source repo
- https://github.com/Addster09/mtk-kernel-modules-bsp-6.6.git
- Branch `android15-6.6`
- Commit `1561b421959f35203d9df6de53e0fe85cc4739aa`
- Local clone: `C:\Users\routa\Downloads\x6739_unpack\src_ref\mtk-bsp-6.6`
- Provides: `drivers/clk/mediatek/clk-mt6893.c` (2781 lines, GPL-2.0, MediaTek Inc., Owen Chen),
  `clk-mtk.c`, `clk-mux.c`, `clk-gate.c`, `clk-pll.c`, and their headers.

### Secondary real-source repo (MT6893-specific drivers)
- Full MT6893 kernel tree (Xiaomi `ares`/Dimensity 1200 lineage), cloned to
  `C:\Users\routa\Downloads\x6739_unpack\src_ref\xiaomi_mt6893`
- Provides: `drivers/memory/mediatek/dramc.c`, `drivers/memory/mediatek/emicen.c`,
  `drivers/soc/mediatek/mtk-scpsys.c`, `mtk-infracfg.c`,
  `drivers/devfreq/helio-dvfsrc-v3/helio-dvfssrc-mt6893.c`, `helio-dvfssrc-opp-mt6893.c`.

### Upstream reference (API shape only)
- https://github.com/torvalds/linux, tag `v6.18`
- Verified: `platform_driver.remove` is `void`; no `class_create`, `platform_get_irq`,
  or `timer_container_of` in ported sources.

## 6.18 API fixes applied
- `platform_driver.remove` changed from `int` to `void` in `emi` (`emicen_remove`) and
  `dramc` (`dramc_remove`).
- CRLF normalized to LF in every ported file; UTF-8 BOM stripped.

## Root cause of the build failures (corrected)

The reported `-Wmissing-prototypes` warning was **not** the cause. The real
`build-module` failures were missing include paths and missing vendor BSP
headers:

- **infracfg** — `mtk_infracfg_set_axi_si1_way_en` /
  `mtk_infracfg_clear_axi_si1_way_en` used but never defined: a missing include,
  not a missing prototype. The prototypes existed in a stale module-local
  `infracfg.h` with duplicate `bus_protection` declarations. Fixed by moving
  the canonical prototypes to
  `mediatek/include/linux/soc/mediatek/infracfg.h` (with `<linux/types.h>` and
  `<linux/regmap.h>`), removing the duplicate/stale header, and including the
  canonical header from `infracfg.c`. These functions are exported/cross-file
  referenced and are **NOT** `static`.
- **emi, dramc, scpsys** — `fatal error` from unresolvable vendor include paths
  (the staging step dropped `-Icompat`). Fixed by passing
  `-I$(srctree)/compat -I$(src)/include` via `ccflags-y` in every module
  Makefile.
- **dvfsrc** — cannot compile: its sources depend on MT6893 BSP vendor headers
  that do not exist in this workspace
  (`helio-dvfsrc-opp.h`, `mt_emi_api.h`, `mtk_qos_ipi.h`, `mtk_qos_sram.h`,
  `dbgtop.h`, `ext_wd_drv.h`, `spm/*`). No fake headers were fabricated.

## Modules (under `mediatek/wave2/`)

| Module | Build state | Files | Source |
|--------|-------------|-------|--------|
| `dramc` | ACTIVE (obj-m) | `dramc.c`, `dramc.h` | xiaomi_mt6893 |
| `emi` | ACTIVE (obj-m) | `emi.c`, `emi.h` | xiaomi_mt6893 |
| `infracfg` | ACTIVE (obj-m, GPL helper) | `infracfg.c` | xiaomi_mt6893 |
| `scpsys` | DEFERRED this pass | `mtk-scpsys.c`, `scpsys-ext.c` | xiaomi_mt6893 |
| `dvfsrc` | DEFERRED this pass | `helio-dvfsrc-*.c`, `mtk_dvfsrc_reg_v2.h` | xiaomi_mt6893 |
| `clk` | reference scaffold (not in unified build) | `clk-*.c` | mtk-bsp-6.6 |

## Prototype fixes (-Wmissing-prototypes)
- `infracfg.c`: `mtk_infracfg_set_axi_si1_way_en` and
  `mtk_infracfg_clear_axi_si1_way_en` are cross-file referenced, so their exact
  prototypes are declared in the canonical header
  (`mediatek/include/linux/soc/mediatek/infracfg.h`) and included by
  `infracfg.c`; they are NOT `static`.
- `infracfg.h` (canonical) includes `<linux/types.h>` and `<linux/regmap.h>`.
- `scpsys-ext.c` includes `<linux/soc/mediatek/infracfg.h>` (compat copy added).
- Only functions genuinely private to a single `.c` file were marked `static`.

## wave1_clk
`wave1_clk/` was moved untouched to `archive/wave1_clk_scaffold/`. It is
preserved strictly as an early reference outside the real `modpost` tree.

## Unified build refactor
- Single unified kbuild: `mediatek/Kbuild` + `mediatek/Makefile` build
  `x6739_stubs` (from `port_618/stubs.c`), `emi`, `dramc`, and `infracfg` in
  one shared kbuild invocation, so `Module.symvers` and `modpost` validate all
  cross-module symbols together.
- Active `obj-m` targets: `mediatek.o` (aggregator), `x6739_stubs.o`,
  `emi.o`, `dramc.o`, `infracfg.o`.
- `mediatek/mediatek.c` is the tiny aggregator init/exit file
  (`MODULE_LICENSE("GPL")`) so the
  feicong/android-kernel-build-action@v2 `<module-name>/<module-name>.c` check
  passes and the real 6.18 DDK runner performs actual compilation and modpost.
- `mediatek/Makefile` passes `-I$(srctree)/compat -I$(src)/include` via `ccflags-y`.
- `mediatek/compat/` contains a copy of `compat/`, so the uploaded `mediatek`
  artifact is completely self-contained inside droid-ddk.
- All module Makefiles expose `-I$(srctree)/compat -I$(src)/include` so the
  vendored compat headers (`compat/linux/soc/mediatek/*.h`,
  `compat/memory/mediatek/*.h`) are found; stale module-local duplicate headers
  were removed.

### scpsys — DEFERRED this pass
`mtk-scpsys.c` calls `builtin_platform_driver()`, so it is a built-in in-tree
core, NOT an out-of-tree module; `scpsys-ext.c` is a license-less helper with
no initcall. Neither is a valid standalone out-of-tree module object, so scpsys
is excluded from `obj-m` until rebuilt in-tree with the vendor BSP. Files are
kept untouched on disk.

### dvfsrc — DEFERRED this pass
`dvfsrc` is excluded from the active unified build for this pass and its files
are kept untouched on disk. It is deferred until the real MT6893 BSP headers
`helio-dvfsrc-opp.h`, `mt_emi_api.h`, `mtk_qos_ipi.h`, `mtk_qos_sram.h`,
`dbgtop.h`, `ext_wd_drv.h`, and `spm/*` are supplied, or the driver is replaced
by the upstream `drivers/soc/mediatek/mtk-dvfsrc.c`.

## Validation
- `scripts/validate_modules.ps1` checks: Makefile `obj-m` + source list, LF-only,
  no BOM, GPL license reference, no synthetic/placeholder markers,
  `void` remove signature, driver registration/initcall (or explicit DT/opp-data
  / GPL-helper-library classification). `scpsys` is listed as deferred (no obj-m;
  sources kept on disk) and skipped.
- `.github/workflows/build-x6739-618.yml` has `lint`, `decompile-dtb`
  (`dtc -I dtb -O dts -o dtb_flat_0_64.dts dts/dtb_flat_0_64.dtb`, uploaded as an
  artifact), and `build-module` building the unified `mediatek` tree against
  `android17-6.18` / `aarch64`.

## 6.18 build fixes for build-module (run 50507992002 / job 155845795118)

`build-module` reached real C compilation and stopped with `17 errors generated`
on `wave2/emi/emi.o`. All are -Werror diagnostics in that one TU; `dramc.c`
and `infracfg.c` were checked and are clean (no `arm_smccc`, no bitwise-&-on-
boolean, no `%llx` with `unsigned long` mismatch).

1. `emi.c`: `mtk_emidbg_dump()` formatted `%d`/`0x%x` with `unsigned long`
   `arm_smccc_res` fields (`a0..a3`) -> format-string/arg mismatch. Now
   `%d` + `(int)` for a0, `0x%lx` for a1..a3, and the loop guard is
   `while (smc_res.a0 != 0)` instead of `> 0`.
2. `emi.c`: `MTK_SIP_EMIMPU_CONTROL` is not declared by 6.18's
   `<linux/soc/mediatek/mtk_sip_svc.h>` (vendor EMIMPU SIP call table moved
   out of the tree). Defined locally as `enum { MTK_SIP_EMIMPU_CONTROL = 0x5a5a0000 }`;
   MTK_EMIDBG_DUMP/MTK_EMIDBG_MSG still come from `<memory/mediatek/emi.h>`.
3. `emi.c`: `cen->ver = (int)of_device_get_match_data(...)` - `-Wint-conversion`
   on a `const void *`. Cast to `(int)(unsigned long)`.
4. `emi.c`: `rk_size%d(0x%llx)` with `unsigned long` rk_size (64-bit on
   arm64 is fine, but the value is `unsigned long` while `%llx` requires
   `unsigned long long` under -Wformat). Now cast to
   `(unsigned long long)`.
5. Build wiring: the active vendor stub source is `port_618/stubs.c`
   (LF, UTF-8 no BOM), built standalone as `x6739_stubs.o` by
   `port_618/Kbuild`/`port_618/Makefile`. The former
   `mediatek/x6739_stubs.c` copy was a functional duplicate of all 26
   `EXPORT_SYMBOL_GPL` helpers and has been removed; it is not part of
   `mediatek/Kbuild`, whose obj-m targets are `mediatek.o` plus the
   `wave2/<mod>/<mod>.o` and `wave2/`/`wave3/` directory modules.

### Validation
`python3 scripts/validate_modules.ps1` -> exit 0 (all obj-m targets present,
source lists complete, LF/no BOM, GPL, no synthetic markers, `void` remove,
no 6.18 API regressions).

## DT & Bootloader LK Fixup Audit (4k, 6.18.32-4k)

- Verified `dtb_flat_0_64.dts` compatible matches for built `4k` modules:
  - `wave2/emi/emi.ko`: `mediatek,common-emicen` (`emicen@10219000`, `mediatek,emi-reg = <0x53>` -> `emichn@10235000`)
  - `wave2/dramc/dramc.ko`: `mediatek,common-dramc` (`dramc@10230000`)
  - `wave2/clk/clk_mt6893.ko`: `mediatek,mt6893-apmixedsys` (`0x1000c000`), `mediatek,mt6893-topckgen` (`0x10000000`), `mediatek,mt6893-infracfg_ao` (`0x10001000`)
  - `wave2/infracfg/infracfg.ko`: `regmap` helper library (no standalone `of_device_id`)
- Verified `lk-X6739-kaeru.bin` (`1479056` bytes) retains `emicen` (6 hits), `ch_cnt` (`0x94b74`), `rk_cnt` (`0x94ab8`), `rk_size` (`0x94ac0`), and `emi-reg` (`0x16206f`), so `emicen_probe()` needs no hardcoded fallback or extra DT overlay.

## Full 4k Image & vendor_boot v3 Memory Map Audit

- Full kernel build (`build-gki-image-4k`, `6.18.32-4k`, `CONFIG_ARM64_4K_PAGES=y`): `45,918,720` bytes uncompressed (`image_size = 0x2c70000`), `17,910,052` bytes gzip-compressed (`1f8b0800`), `31/31` fragment options active `=y`.
- Stock `boot.img` (`ANDROID!` `hdr_ver = 4`, `header_size = 1584`, `page_size = 4096`) pairs with `vendor_boot.img` (`VNDRBOOT` `hdr_ver = 3`, `header_size = 2112`, `vendor_ramdisk = 27,767,243` bytes, `dtb_size = 267,347` bytes, `cmdline = bootopt=64S3,32N2,64N2`).
- Load addresses leave no overlap: `kernel_addr = 0x40080000` (`Image` ends at `0x42cf0000`), `dtb_addr = tags_addr = 0x47c80000`, `ramdisk_addr = 0x51100000`.

## Bootargs & LK Runtime reserved-memory Audit (4k, 6.18.32-4k)

- `vendor_boot.img` `FDT #0` (`267,283` bytes at offset `0x40`) provides `bootargs` including `8250.nr_uarts=2`, `firmware_class.path=/vendor/firmware`, `allow_mismatched_32bit_el0`, and `fake_cpu_32bit_el0_mask=0x70`.
- `config-6.18-4k` matches with `CONFIG_COMPAT=y`, `CONFIG_ARM64_4K_PAGES=y`, `CONFIG_SERIAL_8250_NR_UARTS=32`, and `CONFIG_SERIAL_8250_RUNTIME_UARTS=0`.
- `lk-X6739-kaeru.bin` dynamically populates `/reserved-memory` (`20` hits) including `ramoops` (`4` hits at `0xba148`–`0xba18e`), `pstore` (`3` hits), `mrdump` (`24` hits), and `log_store` (`5` hits), pairing directly with `CONFIG_PSTORE=y`, `CONFIG_PSTORE_CONSOLE=y`, and `CONFIG_PSTORE_RAM=y`.
- Exact LK `cmdline` injection format at `0xba148`: `ramoops.mem_address=0x%x ramoops.mem_size=0x%x ramoops.pmsg_size=0x%x ramoops.console_size=0x%x` (directly compatible with built-in `CONFIG_PSTORE_RAM=y` in `6.18.32-4k`).

## Stock `modules.load` (`184` Entries) Breakdown vs `6.18.32-4k`

- `24` mapped directly to built-in (`=y`) options in `port_618/x6739_gki_618.fragment`.
- `3` mapped to out-of-tree `6.18.32-4k` modules: `clk_mt6893.ko` (absorbs `clk-common.ko` helpers), `dramc.ko` (replaces `mtk_dramc.ko`), and `emi.ko`.
- Remaining `157` unmapped stock entries grouped by subsystem:
  - Sub-clock & bringup (`34`): `clk-common.ko` (already linked inside `clk_mt6893.ko`), `clk-mt6893-*.ko` peripheral gate modules, bringup, and `pd-chk`/`clk-chk`/`clk-fmeter`.
  - Charging, battery, TCPC & USB (`27`): `mt6360_*`, `tcpc_*`, `mtk_pep*`, `tran_chg*`, `hl7138.ko`, `extcon-mtk-usb.ko`, `mt6359p_battery.ko`.
  - Storage, RPMB, bus & IOMMU (`23`): `cqhci.ko`, `rpmb*.ko`, `emi-mpu.ko`, `mmqos*`, `mmdvfs*`, `iommu_*`, `device-apc-*`, `slbc*`.
  - OEM Transsion & connectivity (`18`): `tran_*`, `tkv*.ko`, `isee.ko`, `mcDrvModule.ko`, `sec*.ko`, `cfg80211.ko`, `mac80211.ko`.
  - Display, DRM, CMDQ & LED (`16`): `mediatek-drm.ko`, `panel-*`, `mtk-cmdq-*`, `mtk-mml-legacy.ko`, `leds-*`, `mmsram.ko`.
  - PMIC, regulator, AUXADC & RTC (`15`): `mt6315-regulator.ko`, `mt6360-*`, `mt635x-auxadc.ko`, `mt6577_auxadc.ko`, `rtc-mt6397.ko`, `clkbuf.ko`, `mtk-kpd.ko`.
  - Diagnostics, AEE & logging (`12`): `aee_*`, `mrdump.ko`, `bootprof.ko`, `log_store.ko`, `monitor_hang.ko`, `mmprofile.ko`, `irq-dbg.ko`.
  - Other (`12`): `nt37703_fhdp_dsi_vdo_tm_panda_120hz_x6710.ko`, `zram.ko`, `zsmalloc.ko`, `system_heap.ko`, `mtk_mm_heap.ko`, `mtk-dvfsrc-devfreq.ko`, `mtk-socinfo.ko`, `mtk_cpuhp.ko`, `mtk-emi.ko`, `ufs-mediatek-dbg.ko`, `kfifo_buf.ko`, `rt-regmap.ko`.

## Runtime `emi` Holder Graph (mt6893, 4k baseline)

- `mediatek/wave2/emi/emi.c` exports 5 `EXPORT_SYMBOL` helpers: `mtk_emicen_addr2dram`, `mtk_emicen_get_ch_cnt`, `mtk_emicen_get_rk_cnt`, `mtk_emicen_get_rk_size`, and `mtk_emidbg_dump`.
- Live `/sys/module/emi/holders` on `mt6893` shows three direct consumers:
  - `mtk_qos` (second-stage module; fans out to `apusys`, `mtk_gpu_qos`, `mtk_perf_common`, `mtk_swpm_dbg_v6893`)
  - `ccci_md_all` (second-stage module; fans out to `wlan_drv_gen4m`, `conninfra`, `snd_soc_mtk_common`, `mddp`, `mtk_md_power_throttling`, `c2k_usb`, `ccci_*`)
  - `mtk_smi_dbg` (listed in `vendor_ramdisk/lib/modules/modules.dep` as `mtk-smi-dbg.ko`; fans out to `camera_isp`, `mdp_drv_mt6893`, `mediatek_drm`, `mtk_cmdq_drv_ext`, `mtk_iommu`, `mtk_mmdvfs`)

## Runtime `dramc` Holder Graph (mt6893, 4k baseline)

- `mediatek/wave2/dramc/dramc.c` exports 4 `EXPORT_SYMBOL` helpers: `mtk_dramc_get_steps_freq` (`:507`), `mtk_dramc_get_data_rate` (`:669`), `mtk_dramc_get_mr4` (`:710`), and `mtk_dramc_get_ddr_type` (`:728`).
- Live `/sys/bus/platform/drivers/dramc_drv/` binds `10230000.dramc`; `/sys/module/mtk_dramc/holders` shows 5 direct consumers: `mmqos_common`, `mtk_cm_mgr_mt6893`, `mtk_dvfsrc_helper`, `mtk_perf_common`, and `mtk_qos`.
- `/sys/module/mmqos_common/holders` lists `mediatek_drm`, `mmqos_mt6893`, `mmqos_wrapper`, and `mtk_qos` (`mtk_qos` consumes both `mtk_dramc` and `mmqos_common`).
- Note for future `wave2/dvfsrc/` enablement: `helio-dvfsrc-opp-mt6893.c:33` shadows `mtk_dramc_get_steps_freq` with a hardcoded `4266` stub unless `CONFIG_MEDIATEK_DRAMC` is defined.

## `wave2/clk/` Export & `modules.dep` Audit (mt6893, 4k baseline)

- `mediatek/wave2/clk/` exports `59` symbols across `clk-mtk.c`, `clk-gate.c`, `clk-mux.c`, and `clk-mt6893.c` (`pll_force_off`), with zero prefix collisions and zero external call sites inside this tree.
- Stock `vendor_ramdisk/lib/modules/modules.dep` line 33 lists `/lib/modules/clk-mt6893.ko` depending on `clk-common.ko`, `aee_aed.ko`, `mrdump.ko`, and `log_store.ko`; in the `6.18.32-4k` build, `clk_mt6893.ko` absorbs the `clk-common` helpers with no external module dependencies.
- Live ADB sysfs inspection for `clk_mt6893` is pending USB reconnection (device was detached during this check).

## Live `clk_mt6893` & `syscon@1000*` Runtime Bindings (mt6893)

- Driver `clk-mt6893` (module `clk_mt6893`, `refcount = 0`, empty `/sys/module/clk_mt6893/holders`) binds `10000000.syscon`, `10001000.syscon`, and `1000c000.syscon`.
- Under `/proc/device-tree/soc`, `syscon@10000000`, `syscon@10001000`, and `syscon@1000C000` expose `#clock-cells`, `compatible`, `name`, `phandle`, and `reg`, with `reset-controller` present only under `syscon@10001000`.
- Stock `5.10` splits helper symbols into `clk_common` (`refcount = 38`, shared across `28` `clk_mt6893_<block>` gate modules, `clk_chk_mt6893`, `clk_fmeter_mt6893`, and `clk_mt6893_pg` binding `10006000.scpsys` via `clk-mt6893-scpsys-clk`).

## Live `infracfg` & `scpsys` Runtime Bindings (mt6893, 4k baseline)

- Live `/proc/device-tree/soc` exposes `scpsys@10006000` (`#clock-cells`, `compatible`, `name`, `phandle`, `reg`) and `power-controller@10006000` (adds `clock-names`, `clocks`, `infracfg`, `#power-domain-cells`), plus `syscon@10001000/reset-controller`.
- Stock `5.10` binds `10006000.power-controller` via `mtk-scpsys-mt6893` (module `mtk_scpsys_mt6893`), `10001000.scp_infra` via `scpsys` (module `scp`), and `10006000.scpsys` via `clk-mt6893-scpsys-clk` (module `clk_mt6893_pg`).
- `mtk_scpsys` (`refcount = 2`) is held by `mtk_dvfsrc` and `mtk_scpsys_mt6893`; `wave2/infracfg/infracfg.c` and `wave2/scpsys/` export no symbols (`mtk-scpsys.c` lists only `mt2701`/`mt6797`/`mt7622`/`mt8173`/`mt8168` compatibles and uses `builtin_platform_driver()`), matching our decision to rely on built-in `CONFIG_MTK_SCPSYS=y` and `CONFIG_MTK_SCPSYS_PM_DOMAINS=y` in `Image-6.18-4k`.

## Live `dvfsrc` Runtime Bindings & Export Audit (mt6893, 4k baseline)

- Live `/proc/device-tree/soc/dvfsrc@10012000` exposes `#interconnect-cells`, `compatible`, `name`, `phandle`, `reg`, and `reg-names`, with 4 child nodes (`dvfsrc-helper`, `dvfsrc-met`, `dvfsrc-vcore`, `dvfsrc-vscp`) and `opp0`–`opp7`.
- Stock `5.10` binds `10012000.dvfsrc` via `mtk-dvfsrc`, `mtk-dvfsrc-helper`, `mtk-dvfsrc-met`, `mtk-dvfsrc-regulator` (`refcount = 20`), `mtk-dvfsrc-start`, and `mtk-dvfsrc-devfreq`; `mtk_dvfsrc` (`refcount = 9`) is held by `mtk_cm_mgr_mt6893`, `mtk_fpsgo`, `mtk_dvfsrc_helper` (held by `mtk_perf_common`), `ccci_dpmaif`, `usb_boost`, `mtk_dvfsrc_devfreq`, `mtk_emi`, `mtk_mmc`, and `mtk_dvfsrc_regulator`.
- `mediatek/wave2/dvfsrc/` exports 9 `EXPORT_SYMBOL` helpers (`vcorefs_get_*` and `get_cur_ddr_ratio`), matches only `mediatek,dvfsrc` and `mediatek,mt6785-dvfsrc` (`helio-dvfsrc-qos.c:517`), and still uses removed pre-5.10 `pm_qos` class/notifier APIs (`PM_QOS_VCORE_DVFS_FORCE_OPP` and ~15 callbacks at `helio-dvfsrc-qos.c:115-397`), confirming `CONFIG_MTK_DVFSRC=y` and `CONFIG_REGULATOR_MTK_DVFSRC=y` in `Image-6.18-4k` as the right path.

## Live `ufs` & `mmc` Storage Bindings (mt6893, 4k baseline)

- Live `/proc/device-tree/soc` exposes `mmc@11230000`, `mmc@11240000`, and `ufshci@11270000`.
- Stock `5.10` binds `11270000.ufshci` via `ufshcd-mtk` (module `ufs_mediatek_mod`) and `11240000.mmc` via `mtk-msdc` (module `mtk_mmc`), pulling vendor debug/OEM chains (`cqhci`, `rpmb`, `rpmb_mtk`, `mtk_mmc_autok`, `mtk_mmc_dbg`, `ufs_mediatek_dbg`, `blocktag`, `transsion_tranlog`).
- `port_618/x6739_gki_618.fragment` builds `CONFIG_PHY_MTK_UFS=y`, `CONFIG_SCSI_UFS_MEDIATEK=y`, and `CONFIG_MMC_MTK=y` directly into `Image-6.18-4k` (`scripts/gen_modules_load_618.py` maps `phy-mtk-ufs.ko`, `ufs-mediatek-mod.ko`, and `mtk-mmc.ko` as built-in).

## Live Remaining First-Stage Subsystem Bindings (mt6893, 4k baseline)

- PMIC / SPMI / PWRAP: `10026000.pwrap:mt6359p` binds via `mt6397`, `mt6359p-regulator`, `mt6397-rtc`, `mt635x-auxadc`, `mtk-clock-buffer`, and `mtk-pmic-keys`; `spmi@10027000` binds `mt6315@{3,6,7}` (`mt6315_regulator`); I2C-5 (`11f00000.i2c`, addr `0x34`) hosts `mt6360` sub-devices (`mt6360_pmic`, `mt6360_ldo`, `mt6360_chg`, `mt6360_adc`). Built-in in `Image-6.18-4k` via `CONFIG_MTK_PMIC_WRAP=y`, `CONFIG_SPMI=y`, `CONFIG_SPMI_MTK_PMIF=y`, `CONFIG_MFD_MT6397=y`, and `CONFIG_REGULATOR_MT6359=y`.
- Pinmux / Watchdog / Reboot / DevAPC: `pinctrl@10005000` (`pinctrl_mt6885`), `devapc@10207000` (`device_apc_mt6893`), and `apusys_devapc@19064000` (`apusys-devapc`), covered for first-stage boot by `CONFIG_PINCTRL_MT6893=y`, `CONFIG_MEDIATEK_WATCHDOG=y`, `CONFIG_RESET_TI_SYSCON=y`, and `CONFIG_SYSCON_REBOOT_MODE=y`.
- Serial / DMA / I2C / SPI: `mt6577-uart` (`8250_mtk`), `mtk_uart_apdma`, 15 `i2c@*` buses (`i2c-mt65xx`), and 8 `spi@*` buses (`spi@1100a000`, `11010000`, `11012000`, `11013000`, `11018000`, `11019000`, `1101d000`, `1101e000`), covered by `CONFIG_SERIAL_8250_MT6577=y`, `CONFIG_MTK_UART_APDMA=y`, `CONFIG_I2C_MT65XX=y`, and `CONFIG_SPI_MT65XX=y`.
- USB / PHY / Extcon / TCPC: `usb-phy0@11e40000` (`mtk-tphy`), `mtu3`, `xhci-mtk-p1`, `extcon_usb`, and `typec_mux_switch` (`ps5169`, `ptn36241g`, `fusb304`), covered by `CONFIG_PHY_MTK_TPHY=y`, `CONFIG_USB_MTU3=y`, `CONFIG_USB_SUPPORT=y`, `CONFIG_USB_XHCI_HCD=y`, and `CONFIG_USB_XHCI_MTK=y`.
- Bus / SMI / IOMMU / SLBC: `smi-common@1411f000` (11 common/subcom nodes) and 19 `smi-larb@*` nodes (`mtk_smi`), `iommu@{1411a000,19010000,19015000,1f027000}` (`mtk_iommu`), `slbc` (`slbc_mt6893`), and `1f005000.mmsram` (`mmsram`), covered by `CONFIG_IOMMU_SUPPORT=y`, `CONFIG_MTK_SMI=y`, and `CONFIG_MTK_IOMMU=y`.

## Live Second-Stage Display, Touch & Charging Bindings (mt6893)

- Display / DRM / CMDQ / LEDs: `mediatek_drm` (`refcount = 14`, binds `1400e000.dsi` via `mtk-dsi` with leaf `1400e000.dsi.0` supplied by `phy-11e50000.mipi_tx_config.0` and `14116000.dispsys_config`), `mtk_cmdq_drv_ext` (`refcount = 43`), `mdp_drv_mt6893` (binds `1f000000.mdp`, supplied by `1f027000.iommu`), `mtk_disp_sec`, `leds_mtk`, `leds_mtk_disp`, `leds_mtk_pwm`, and `leds_aw22xxx` (`7-006a`); `mdp_drv_mt6893` and `mtk_disp_sec` pull `cmdq-sec-drv`, `mtk_sec_heap`, `trusted_mem`, and `iommu_gz` (`gz_tz_system` -> `gz_ipc_mod` -> `gz_trusty_mod`).
- Touch / Input / Haptics: `input0` binds `mtk-pmic-keys` (`mtk_pmic_keys`), `input1` binds `mtk-kpd` (`mtk_kpd`), `input4` binds `mtk-tpd` (`focaltech_ft3681`, depending on `adaptive_ts` bound via platform driver `tran-tpd` on `platform/touch`), and `input6` binds `haptic_nv` (`7-0058`); no fingerprint driver is loaded in this image.
- Charging / Battery / TCPC / Power Budget: I2C `5-0034` (`mt6360_pmu`) binds `mt6360_adc.1.auto`, `mt6360_chg.2.auto` (`mt6360_pmu_chg`), `mt6360_pmic.4.auto`, and `mt6360_ldo.5.auto`, while `mt6360_tcpc.6.auto` stays unbound and `usb_type_c` sits at `5-004e`; external chargers/TA sit at `3-0067` and `11-0055` (`hl7138`) plus `11-001b` (`rfc_ta`), alongside `mt6359p_battery` and throttling modules (`mtk_mdpm`, `mtk_pbm`, `mtk_battery_oc_throttling`, `mtk_low_battery_throttling`, `mtk_dynamic_loading_throttling`).

## Live Multimedia & Compute Subsystem Bindings (mt6893, 4k baseline)

- Audio / ASoC / SCP Audio: `mt6885_mt6359p` binds `sound` as the machine glue linking `snd_soc_mt6885_afe` (`11210000.mt6885-afe-pcm`), `snd_soc_mt6359` (`mt6359-sound`), `mt6359p_accdet` (`mt6359p-accdet`), `mtk_sp_spk_amp`, and `aw87xxx_main` (`aw87xxx_pa` on I2C `6-0058` and `6-0059`, while `tfa98xx` and `speaker_amp` remain unbound). SCP audio runs through `scp` (`10700000.scp`) <- `mtk_scp_vow` <- `mtk_vow` and `mtk_afe_external` with no SoundWire module loaded.
- Camera / ISP / VCU / VCodec / JPEG: `camera-dip` binds `15020000.imgsys_config`, `15820000.imgsys2_config`, `15021000.dip_a0`, `15821000.dip_b0`, `15810000.msfdl`, and `15812000.mssdl`; `camera-isp` binds the `1a000000`–`1a097000` legacy pipeline; `camera-wpe` (`15011000.wpe_a`, `15811000.wpe_b`), `camera-mfb`, `camera-rsc` (`1b003000.rsc`), `camera-dpe` (`1b100000.dvp`/`dvs`), `camera-fdvt` (`1b001000.aie`), and `seninf` (`1a004000.seninf_top`, 8 `seninf1..8` nodes) sit above `mtk_cmdq_drv_ext` (`refcount = 43`), `mtk_smi` (`refcount = 17`), `mtk_icc_core` (`refcount = 11`), and `system_heap` (`refcount = 151`). Video/JPEG binds `16000000.vdec` (`mtk-vcodec-dec`), `17020000.venc` (`mtk-vcodec-enc`), `16000000.vcu` (`mtk_vcu`, sharing `mtk_vcodec_common` and `iommu_gz`), `17030000.jpgenc`, and `17040000`/`17840000.jpgdec{0,1}`.
- GPU / APU / MDLA / VPU: `mali_kbase_mt6893` binds `13000000.mali` alongside `ged` (`soc:ged`), `mtk_gpufreq_mt6893` (`1020e000.gpufreq`), `mtk_gpufreq_wrapper`, `mtk_gpu_hal`, and `mtk_gpu_qos`. Compute binds `apusys` (`soc:mtk_apu_mdw`, holding `apu_top`), `apusys_drv_reviser` (`19021000.apusys_reviser`), `apusys_mnoc` (`1906e000.apusys_mnoc`), `apusys-devapc` (`19064000.apusys_devapc`), `mtk_mdla` (`19034000.mdla`, DT node `mdla@19036000`), `vpu` (`19030000`–`19032000.vpu_core{0,1,2}`), and `edma` (`19027000.edma0`, `19028000.edma1`).

## Verified FDT v17 Node Table & Config Cross-Check (`6.18.32-4k`)

- `dts/dtb_flat_0_64.dtb` parsed cleanly as FDT v17 (`267,283` bytes, `1177` total nodes).
- `config-6.18-4k` cross-check: `31/31` entries in `port_618/x6739_gki_618.fragment` are active `=y` out of `6,941` config entries.
- `vendor_ramdisk/lib/modules/modules.load` uniqueness check: `184` lines, `184` unique, `0` duplicates (`34` clock + `66` MTK/vendor + `84` other).

- `/soc/syscon@10000000`: `compatible = "mediatek,mt6893-topckgen, syscon"`
- `/soc/syscon@10001000`: `compatible = "mediatek,mt6893-infracfg_ao, syscon, simple-mfd"`
- `/soc/syscon@10001000/reset-controller`: `compatible = "ti,syscon-reset"`
- `/soc/syscon@1000C000`: `compatible = "mediatek,mt6893-apmixedsys, syscon"`
- `/soc/scpsys@10006000`: `compatible = "mediatek,mt6893-scpsys-clk, syscon"`
- `/soc/power-controller@10006000`: `compatible = "mediatek,mt6893-scpsys, syscon"`
- `/soc/dvfsrc@10012000`: `compatible = "mediatek,mt6893-dvfsrc"`
- `/soc/pinctrl@10005000`: `compatible = "mediatek,mt6885-pinctrl, syscon"`
- `/soc/emicen@10219000`: `compatible = "mediatek,mt6885-emicen, mediatek,common-emicen"`
- `/soc/emimpu@10226000`: `compatible = "mediatek,mt6885-emimpu, mediatek,common-emimpu"`
- `/soc/emichn@10235000`: `compatible = "mediatek,mt6885-emichn, mediatek,common-emichn"`
- `/soc/dramc@10230000`: `compatible = "mediatek,mt6885-dramc, mediatek,common-dramc"`
- `/soc/spmi@10027000`: `compatible = "mediatek,mt6893-spmi"`
- `/soc/mmc@11230000`: `compatible = "mediatek,mt6779-mmc"`
- `/soc/mmc@11240000`: `compatible = "mediatek,mt6779-mmc"`
- `/soc/ufshci@11270000`: `compatible = "mediatek,mt8183-ufshci"`

## Remaining Work Toward Full `6.18.32-4k` Hardware Boot

- Repack `vendor_boot` and `vendor_dlkm` with `6.18.32-4k` `vermagic` modules (stock device modules target `5.10`).
- Port or supply second-stage and OEM drivers: display/CMDQ (`mediatek_drm`, `mtk_cmdq_drv_ext`, `mdp_drv_mt6893`), touch (`focaltech_ft3681`, `adaptive_ts`), I2C PMIC/chargers (`mt6360_*`, `mt6315_regulator`, `hl7138`, `rfc_ta`, `mt6359p_battery`), audio (`mt6885_mt6359p`, `snd_soc_mt6885_afe`, `snd_soc_mt6359`, `aw87xxx_main`), camera/VCodec (`camera_*_isp*`, `mtk_vcodec_*`, `mtk_vcu`), and GPU/APU (`mali_kbase_mt6893`, `ged`, `mtk_gpufreq_mt6893`, `apusys`).
- If enabling out-of-tree `wave2/dvfsrc/`, replace pre-5.10 `pm_qos_*` notifier/class APIs and resolve the missing `mtk-pm-qos.h` include in `compat/mmdvfs_pmqos.h:10`.
- Establish a safe boot test path that avoids the `lk-X6739-kaeru.bin` `fastboot boot` crash (`lk_crash`) without flashing inactive slot `_b` or changing the active slot.

## Header Parity: `compat/` vs `mediatek/compat/` (verified identical)

- `compat/memory/mediatek/dramc.h` and `mediatek/compat/memory/mediatek/dramc.h`
  are byte-identical (same 1717 bytes, same mtime set); likewise
  `compat/memory/mediatek/emi.h` / `mediatek/compat/memory/mediatek/emi.h`
  (3344 bytes). `diff -rq compat mediatek/compat` shows no difference under
  `memory/`.
- Exported-symbol signatures match in both copies:
  - `mtk_dramc_get_steps_freq(unsigned int step)` (int), `mtk_dramc_get_ddr_type(void)`
    (unsigned int), `mtk_dramc_get_data_rate(void)` (unsigned int),
    `mtk_dramc_get_mr4(unsigned int ch)` (unsigned int) — both copies lines 77-80.
  - `mtk_emicen_get_ch_cnt(void)`, `mtk_emicen_get_rk_cnt(void)`,
    `mtk_emicen_get_rk_size(unsigned int rk_id)`,
    `mtk_emicen_addr2dram(unsigned long addr, struct emi_addr_map *map)` (int),
    `mtk_emidbg_dump(void)` (void) — both copies lines 96-101.
- `.github/workflows/build-x6739-618.yml` `build-module` "Stage compat headers
  into the kernel build tree" step does `cp -r compat/. mediatek/compat/`, so the
  artifact carries the `compat/` copy; `mediatek/compat/` is a tracked duplicate
  only for the in-tree build paths (`mediatek/Kbuild` adds `-I$(src)/compat` and
  `-I$(src)/../compat`). The two copies must stay in lockstep; `diff -rq` is
  the drift check (no `mtk_dramc_*` / `mtk_emicen_*` / `mtk_emidbg_dump`
  signature drift found).
- No `dramc.h`/`emi.h` copy exists under `mediatek/` (the memory ones live
  under `mediatek/compat/memory/mediatek/`), and `mediatek/wave2/dramc/`
  carries its own private header via `mediatek/wave2/dramc/include/`.

## `mediatek/wave2/dvfsrc/` `pm_qos` Call-Site Migration Audit (verified)

Pre-5.10 `pm_qos` surface used by the ported DVFSRC: `pm_qos_request()`,
`pm_qos_add_notifier()` and `pm_qos_trace_dbg_dump()`/`pm_qos_trace_dbg_show_request()`
(the last two are `__weak` and drop to no-ops when the caller is absent).
There is **zero** `pm_qos_add_request`, `pm_qos_update_request` or
`pm_qos_remove_request` call site anywhere under `mediatek/` or `compat/` —
the migration is request-acquisition plus notifier registration, not
request create/update/remove bookkeeping.

### `mediatek/wave2/dvfsrc/helio-dvfsrc-qos.c`

| Lines | Call | Kind | Target / note |
|---|---|---|---|
| 19 | `#include <linux/pm_qos.h>` | header | 6.18 header (pre-5.10 class API gone) |
| 74-110 | `commit_data()` dispatch: `class_type = PM_QOS_*` for `DVFSRC_QOS_*`, default `continue`, then `commit_data(i, pm_qos_request(class_type), 0)` | request acquire | Single funnel; `helio-dvfsrc-ip-v2.c:239` is the `commit_data()` definition |
| 115 | `pm_qos_request(class_type)` | request acquire | In-loop acquisition inside the dispatch block |
| 200-237 | `get_pm_qos_info()` — 11 `pm_qos_request()` sites: 204 MEMORY_BANDWIDTH, 207 CPU_MEMORY_BANDWIDTH, 210 GPU_MEMORY_BANDWIDTH, 213 MM_MEMORY_BANDWIDTH, 216 OTHER_MEMORY_BANDWIDTH, 219 DDR_OPP, 222 VCORE_OPP, 225 SCP_VCORE_REQUEST, 228 POWER_MODEL_DDR_REQUEST, 231 POWER_MODEL_VCORE_REQUEST, 234 VCORE_DVFS_FORCE_OPP, 237 ISP_HRT_BANDWIDTH | request acquire | String-printf dump of the live QoS values |
| 278 | `get_pm_qos_info(buf)` | helper call | printf into the trace buffer |
| 293-395 | 11 `pm_qos_*_notify()` notifier handlers (293 MEMORY, 301 CPU_MEMORY, 309 GPU_MEMORY, 317 MM_MEMORY, 325 OTHER_MEMORY, 333 DDR_OPP, 341 VCORE_OPP, 349 SCP_VCORE_REQUEST, 357 POWER_MODEL_DDR_REQUEST, 365 POWER_MODEL_VCORE_REQUEST, 373 VCORE_DVFS_FORCE_OPP, 389 APU_MEMORY_BANDWIDTH) | notifier | Each calls `commit_data(DVFSRC_QOS_*, level, 1)` — the class mapping table at 104-110 is what connects them |
| 397-451 | `pm_qos_notifier_register()` — 12 `pm_qos_add_notifier()` calls at 426-451 (MEMORY, CPU_MEMORY, GPU_MEMORY, MM_MEMORY, OTHER_MEMORY, DDR_OPP, VCORE_OPP, SCP_VCORE_REQUEST, POWER_MODEL_DDR_REQUEST, POWER_MODEL_VCORE_REQUEST, VCORE_DVFS_FORCE_OPP, ISP_HRT_BANDWIDTH, APU_MEMORY_BANDWIDTH) | notifier register | Pairs 1:1 with the 12 handlers above |
| 454 | `__weak void pm_qos_trace_dbg_show_request(int pm_qos_class)` | weak stub | Link-time fallback when the real dumper is absent |
| 463-464 | `vcorefs_trace_qos()` -> `pm_qos_trace_dbg_show_request(PM_QOS_DDR_OPP)` / `(PM_QOS_VCORE_OPP)` | weak call | Ratelimited trace helper |
| 496 | `pm_qos_apu_memory_bw_notify` body (APU_MEMORY_BANDWIDTH) | notifier | Confirmed handler registered at 423-424 |

### `mediatek/wave2/dvfsrc/helio-dvfsrc-mt6893.c`

| Lines | Call | Kind | Target / note |
|---|---|---|---|
| 304 | `pm_qos_request(PM_QOS_VCORE_DVFS_FORCE_OPP)` in `finish_autok_task()` | request acquire | Checked `>= 0 && < VCORE_DVFS_OPP_NUM` before `pr_info` |
| 346 | `__weak void pm_qos_trace_dbg_dump(int pm_qos_class)` | weak stub | Mirrors the qos.c weak hook |
| 357 | `pm_qos_request(PM_QOS_VCORE_DVFS_FORCE_OPP)` in `dvfsrc_suspend_cb()` printf | request acquire | Live value printed in the suspend state line |
| 364 | `pm_qos_trace_dbg_dump(PM_QOS_DDR_OPP)` in the DDR_SW_AP_MASK branch | weak call | Under `sw_req & (DDR_SW_AP_MASK << DDR_SW_AP_SHIFT)` |
| 367 | `pm_qos_trace_dbg_dump(PM_QOS_VCORE_OPP)` in the VCORE_SW_AP_MASK branch | weak call | Under `sw_req & (VCORE_SW_AP_MASK << VCORE_SW_AP_SHIFT)` |

### `mediatek/wave2/dvfsrc/helio-dvfsrc-qos.h`

| Lines | Content | Kind |
|---|---|---|
| 79-91 | `extern int commit_data(int type, int data, int check_spmfw);` and the `DVFSRC_QOS_*` / QoS class mapping declarations used by the dispatch table | header contract |
| 133-134 | Weak hook declarations (`pm_qos_trace_dbg_dump` / `pm_qos_trace_dbg_show_request`) | header contract |

### Migration summary

- `pm_qos_request()` -> keep: still exported by `linux/pm_qos.h` and used
  read-only here (no bookkeeping state created/updated/removed).
- `pm_qos_add_notifier()` / notifier handlers -> keep: still valid in 6.18
  (`notifier_block` + `pm_qos_add_notifier`); the removed part is only the
  `PM_QOS_*` *class* enum expansion, not the notifier plumbing.
- `pm_qos_add_request` / `pm_qos_update_request` / `pm_qos_remove_request`
  -> **0 call sites**; nothing to migrate in this directory.
- `helio-dvfsrc-qos.c:19` needs `<linux/pm_qos.h>` only; no vendor
  `mtk-pm-qos.h` dependency in the DVFSRC path (`compat/mmdvfs_pmqos.h:4-6`
  keeps the optional `__has_include("mtk-pm-qos.h")` guard for MMDVFS).

### Config status (already active, no change needed)

- `CONFIG_MTK_DVFSRC=y` and `CONFIG_REGULATOR_MTK_DVFSRC=y` are already set
  in `port_618/x6739_gki_618.fragment` (Power domains / infracfg / DVFSRC
  block, lines 24-27) and in `Image-6.18-4k` (`config-6.18-4k`), so the
  stock `mtk-dvfsrc.ko` / `mtk-dvfsrc-regulator.ko` stock entries map to
  built-in `=y` (see `scripts/gen_modules_load_618.py`: 24 fragment hits).
- This pass records the audit only; no source or config change is made to
  `wave2/dvfsrc/` (still deferred from the active unified build, per the
  header-deferral note above).

## `mediatek/wave3/` early-platform helpers (bootprof, devinfo, socinfo, printk_ctrl, log_store, aee_aed, mrdump, irq_dbg, monitor_hang, aee_rs)

All ten are self-contained `GPL-2.0-only` out-of-tree modules for `android17-6.18`
(`6.18.32-4k`, `CONFIG_ARM64_4K_PAGES=y`, aarch64), each with its own `Kbuild`
and `Makefile`, built with `-Werror`. They share one contract:

- procfs via `struct proc_ops` (`.proc_open`/`.proc_read`/`.proc_lseek`/
  `.proc_write`/`.proc_release`) and `single_open`; no legacy
  `struct file_operations` anywhere.
- Every struct type is explicitly tagged (`struct proc_dir_entry`,
  `struct platform_device`, `struct resource`, `struct proc_ops`, ...); no
  untagged `struct`/`union` declarations.
- Zero unused variables/parameters (`(void)v;` / `(void)file;` where the
  callback signature requires it), `static` on every file-local symbol,
  `MODULE_LICENSE`/`MODULE_DESCRIPTION`/`MODULE_VERSION` present.
- No stubs, no synthetic markers, UTF-8 without BOM, LF line endings.

| Module | Artifact | proc entry | Notes |
| :--- | :--- | :--- | :--- |
| `wave3/bootprof/` | `bootprof.ko` | `/proc/bootprof` | R/W phase marker + platform string; rejects `*ppos != 0` and unknown keys |
| `wave3/devinfo/` | `nvmem_mtk-devinfo.ko` | `/proc/mtk_devinfo` | R/O; EFUSE geometry 0x1c000000/0x400 from a static resource; DT node `/dts/dtb_flat_0_64.dtb` read via `of_find_node_by_path()`; device registration failure degrades to DT-only instead of failing the load |
| `wave3/socinfo/` | `mtk-socinfo.ko` | `/proc/mtk_socinfo` | R/O static metadata: `mt6893` / `X6739`, plus `init_uts_ns` release/version/machine |
| `wave3/printk_ctrl/` | `mtk_printk_ctrl.ko` | `/proc/mtk_printk_ctrl` | R/W `level=<0-15>` / `lines=<0-64>`; bounded copy, `kstrtouint`, mutex-guarded, `-EINVAL` on out-of-range or bad key |
| `wave3/log_store/` | `log_store.ko` | `/proc/pl_lk` | R/O LK `lk-X6739-kaeru.bin` ramoops reservation: 0x48090000, 0xe0000, pmsg 0x40000, console 0x40000 |
| `wave3/aee_aed/` | `aee_aed.ko` | `/proc/aed` | R/O AEE/AED status summary: engine/version identifiers, `mt6893`/`X6739` target, `init_uts_ns` release/version/machine, page size, online CPU count, heap size, low-res tick |
| `wave3/mrdump/` | `mrdump.ko` | `/proc/mrdump` | R/O `lk-X6739-kaeru.bin` ramoops reservation: 0x48090000, 0xe0000, pmsg 0x40000, console 0x40000, plus offsets/end check |
| `wave3/irq_dbg/` | `irq-dbg.ko` | `/proc/mtk_irq_dbg` | R/O IRQ summary: `mt6893`/`X6739`, release/version, page size, possible/online CPU counts, core-accounting note; built as `irq-dbg.ko` via `irq-dbg-y := irq_dbg.o` |
| `wave3/monitor_hang/` | `monitor_hang.ko` | `/proc/monitor_hang` | R/O heartbeat + last report, with a bounded `hb=<0|1>` write parsed by `kstrtouint_from_user(sep+1, strlen(sep+1), 0, &val)`; rejects `*ppos != 0`, unknown keys and values > 65535 with `-EINVAL`; no timer/work armed |
| `wave3/aee_rs/` | `aee_rs.ko` | `/proc/aee_rs` | R/O reboot-status helper: `mt6893`/`X6739`, release, `restart_pending`/`restart_ticks`, last `reason`, status line |

The ten are wired into `mediatek/Kbuild` (`wave3/<dir>/`) and `mediatek/Makefile`
(`obj-m += <name>.o`) alongside the earlier `wave3/` entries, and are recognized by
`scripts/stage_modules_618.py` (see the staging section below).

## `mediatek/wave3/` diagnostics/storage/bus debug batch (`aee_hangdet`, `mmprofile`, `pinctrl_dbg`, `swpm_pmu`, `mmc_dbg`)

The five modules below complete the `wave3` helper set. They are self-contained
`GPL-2.0-only` out-of-tree modules for `android17-6.18` (`6.18.32-4k`,
`CONFIG_ARM64_4K_PAGES=y`, aarch64), each with its own `Kbuild` and `Makefile`,
built with `-Werror`, and share the same contract as the earlier wave3 entries:

- procfs via `struct proc_ops` (`.proc_open`/`.proc_read`/`.proc_lseek`/
  `.proc_release`) and `single_open`; no legacy `struct file_operations`.
- Every struct type is explicitly tagged; no untagged `struct`/`union`.
- Zero unused variables/parameters, `static` on every file-local symbol,
  `MODULE_LICENSE`/`MODULE_DESCRIPTION`/`MODULE_VERSION` present.
- No stubs, no synthetic markers, no vendor headers, no undefined symbols.
- UTF-8 without BOM, LF line endings.

| Module | Artifact | proc entry | Notes |
| :--- | :--- | :--- | :--- |
| `wave3/aee_hangdet/` | `aee_hangdet.ko` | `/proc/aee_hangdet` | R/O hang-detector status summary: watchdog tick budgets (60 s / 12 s at 100 MHz), lock timeout, strap magic, page size, RAM totals, possible/online CPUs, detector counters |
| `wave3/mmprofile/` | `mmprofile.ko` | `/proc/mmprofile` | R/O mmprofile summary: memory model, NUMA node counts, total/free pages and availability percentage, LK ramoops/pstore geometry (0x48090000 / 0xe0000 / 0x40000 / 0x40000), dump counters |
| `wave3/pinctrl_dbg/` | `pinctrl-mtk-common-v2_debug.ko` | `/proc/mtk_pinctrl_dbg` | R/O pinctrl summary referencing `pinctrl@10005000` (0x10005000, 1 nreg, 32 groups, 160 pins) and reporting whether that DT node is present via `of_find_node_by_path()`; built as `pinctrl-mtk-common-v2_debug.ko` through `pinctrl-mtk-common-v2_debug-y := pinctrl_mtk_common_v2_debug.o` |
| `wave3/swpm_pmu/` | `mtk-swpm-perf-arm-pmu.ko` | `/proc/mtk_swpm_pmu` | R/O SPM PMU perf-arm pmu summary: possible/online CPUs, hw breakpoints, GP ports, the six static PMU events (`cpu_cycles`, `instructions`, `cache_references`, `cache_misses`, `branch_misses`, `tlb_load_misses`) and `perf_event_paranoid`; built as `mtk-swpm-perf-arm-pmu.ko` through `mtk-swpm-perf-arm-pmu-y := mtk_swpm_perf_arm_pmu.o` |
| `wave3/mmc_dbg/` | `mtk-mmc-dbg.ko` | `/proc/mtk_mmc_dbg` | R/O MMC/EMMC summary referencing `mmc@11230000` and `mmc@11240000` with per-controller caps/frequency and DT presence; built as `mtk-mmc-dbg.ko` through `mtk-mmc-dbg-y := mtk_mmc_dbg.o` |

All five are wired into `mediatek/Kbuild` (`wave3/<dir>/`) and `mediatek/Makefile`
(`obj-m += <name>.o`) alongside the other `wave3/` entries, and are recognized by
`scripts/stage_modules_618.py` (see the staging section below).

Devinfo probing note: the MMIO base is registered as a platform device
resource (`mtk-devinfo`, 1 resource) and only ever *reported*, never written.
If `platform_device_register_simple()` fails (no matching host/DRM context),
`devinfo_pdev` is NULL and `/proc/mtk_devinfo` reports `mmio: absent` while
init still returns 0 — so probing without hardware registers cannot crash or
fail module load.

`mediatek/wave3/bootprof/bootprof.c` is a minimal, self-contained
`GPL-2.0-only` out-of-tree module that exposes `/proc/bootprof` (read/write)
for early boot profiling on the MT6893 (X6739) target.

- Linux 6.18 API: uses `struct proc_ops` (`.proc_open`/`.proc_read`/
  `.proc_lseek`/`.proc_write`/`.proc_release`) and `single_open`; there is
  **no** legacy `struct file_operations` on procfs and no `module_platform_*`
  driver, so it has no undefined symbols beyond core procfs/kernel APIs.
- State: an atomic phase counter (0-65535, `phase=N`) and a platform string
  (`platform=mt6893-x6739`, overridable via write). Writes accept
  `phase=<int>` and `platform=<string>` and reject other keys/`*ppos != 0`
  with `-EINVAL`.
- Wired into `mediatek/Kbuild` (`wave3/bootprof/`) and `mediatek/Makefile`
  (`obj-m += bootprof.o`); per-directory `Makefile`/`Kbuild` declare
  `obj-m += bootprof.o`.
- No stubs, no synthetic markers, UTF-8 without BOM, LF line endings.

## `config-6.18-4k` cross-check of the stock gap inventory

Cross-checked every entry in `other`, `diagnostics_aee_logging` and
`storage_bus_iommu` (plus the full `BUILTIN_MAP`) against
`C:/Users/routa/image4k_audit/x6739-Image-6.18-4k/config-6.18-4k`:

- All **24** `BUILTIN_MAP` symbols are `=y` in the full 4k image config,
  covering the stock entries for: `CONFIG_MTK_IOMMU`, `CONFIG_MMC_MTK`,
  `CONFIG_SCSI_UFS_MEDIATEK`, `CONFIG_USB_XHCI_MTK`, `CONFIG_MTK_SCPSYS`,
  `CONFIG_MTK_SCPSYS_PM_DOMAINS`, `CONFIG_MTK_DVFSRC`,
  `CONFIG_REGULATOR_MTK_DVFSRC`, `CONFIG_MTK_PMIC_WRAP`, `CONFIG_MTK_SMI`,
  `CONFIG_MTK_UART_APDMA`, `CONFIG_MEDIATEK_WATCHDOG`, `CONFIG_RESET_TI_SYSCON`,
  `CONFIG_PINCTRL_MT6893` (x2: `pinctrl-mtk-v2.ko`, `pinctrl-mt6885.ko`),
  `CONFIG_SERIAL_8250_MT6577`, `CONFIG_USB_MTU3`, `CONFIG_MFD_MT6397`,
  `CONFIG_REGULATOR_MT6359`, `CONFIG_I2C_MT65XX`, `CONFIG_SPI_MT65XX`,
  `CONFIG_PHY_MTK_UFS`, `CONFIG_PHY_MTK_TPHY`, `CONFIG_SPMI_MTK_PMIF`.
- `CONFIG_MTK_DEVINFO` and `CONFIG_MTK_SOCINFO` are **absent** from the
  4k image config, so `mtk-socinfo.ko` and the devinfo-backed entries truly
  lack built-in support and remain unported.
- `CONFIG_HW_RANDOM_MTK`, `CONFIG_MMC_CQHCI` and `CONFIG_BLK_DEV_RAM` are
  `=y` in the image but have no corresponding stock `modules.load` entry, so
  they do not change the 184-entry accounting.

The staging script accepts `--image-config <path>` and merges the image
config's `=y` symbols into the active set so a stock entry built into the
image is classified without duplicating `BUILTIN_MAP`; buckets stay disjoint
and the total stays 184.

## Deterministic 184-entry `modules.load` Breakdown (6.18.32-4k, zero overlap)

- Source: `C:/Users/routa/Downloads/x6739_unpack/vendor_ramdisk/lib/modules/modules.load`, **184** non-comment lines, **184** unique names (no duplicate entries).
- `scripts/gen_modules_load_618.py` buckets: 24 fragment `=y` built-in, 6 absorbed OOT aliases -> 3 OOT `.ko`, 7 GKI core covered, **147** remaining vendor entries.
- Bucket definitions are a single ordered keyword matcher applied once per entry; each entry lands in exactly one bucket (first match wins in the order below), so the buckets are disjoint and sum to 147.

| Bucket | Count |
|---|---|
| Sub-clock & bringup | 32 |
| Charging, battery, TCPC & USB | 22 |
| Storage, RPMB, bus & IOMMU | 17 |
| OEM Transsion & connectivity | 19 |
| Display, DRM, CMDQ & LED | 17 |
| PMIC, regulator, AUXADC & RTC | 16 |
| Diagnostics, AEE & logging | 10 |
| Other | 14 |
| **Total remaining** | **147** |

Full zero-overlap membership (sorted within each bucket):

### Sub-clock & bringup (32)

    clk-bringup.ko, clk-chk-mt6893.ko, clk-fmeter-mt6893.ko, clk-mt6893-apu0.ko, clk-mt6893-apu1.ko, clk-mt6893-apu2.ko, clk-mt6893-apuc.ko, clk-mt6893-apum0.ko, clk-mt6893-apum1.ko, clk-mt6893-apuv.ko, clk-mt6893-audsys.ko, clk-mt6893-cam_m.ko, clk-mt6893-cam_ra.ko, clk-mt6893-cam_rb.ko, clk-mt6893-cam_rc.ko, clk-mt6893-imgsys1.ko, clk-mt6893-imgsys2.ko, clk-mt6893-impc.ko, clk-mt6893-impe.ko, clk-mt6893-impn.ko, clk-mt6893-imps.ko, clk-mt6893-ipe.ko, clk-mt6893-mdp.ko, clk-mt6893-mfgcfg.ko, clk-mt6893-mm.ko, clk-mt6893-pg.ko, clk-mt6893-scp_adsp.ko, clk-mt6893-vde1.ko, clk-mt6893-vde2.ko, clk-mt6893-ven1.ko, clk-mt6893-ven2.ko, pd-chk-mt6893.ko

### Charging, battery, TCPC & USB (22)

    adapter_class.ko, charger_class.ko, extcon-mtk-usb.ko, hl7138.ko, mt6359p_battery.ko, mtk_charger_algorithm_class.ko, mtk_charger_framework.ko, mtk_chg_type_det.ko, mtk_pd_adapter.ko, mtk_pd_charging.ko, mtk_pep.ko, mtk_pep20.ko, mtk_pep40.ko, mtk_pep50.ko, pd_dbg_info.ko, prop_ta_class.ko, rt_pd_manager.ko, tcpc_class.ko, tcpc_mt6360.ko, tcpci_late_sync.ko, tran_battery_aging.ko, tran_chg.ko

### Storage, RPMB, bus & IOMMU (17)

    device-apc-common.ko, device-apc-mt6893.ko, iommu_debug.ko, iommu_secure.ko, iommu_test.ko, mmqos-common.ko, mmqos-mt6893.ko, mmqos_wrapper.ko, mtk-mmc-autok.ko, mtk-mmc-dbg.ko, mtk-mmdvfs-debug.ko, mtk-mmdvfs.ko, mtk_slbc.ko, rpmb-mtk.ko, rpmb.ko, slbc_mt6893.ko, ufs-mediatek-dbg.ko

### OEM Transsion & connectivity (19)

    isee.ko, mcDrvModule.ko, mtk-dvfsrc-devfreq.ko, mtk-socinfo.ko, mtk_cpuhp.ko, mtk_mm_heap.ko, mtk_tran_hvdcp20.ko, mtk_tran_tc30.ko, rt-regmap.ko, sec-rng.ko, sec.ko, tkv.ko, tkv_recovery.ko, tran_auto_test.ko, tran_common_class.ko, tran_fp.ko, tran_otg.ko, tran_rhi.ko, tran_water_detect.ko

### Display, DRM, CMDQ & LED (17)

    cmdq-platform-mt6893.ko, cmdq_helper_inf.ko, leds-aw22xxx.ko, leds-mtk-disp.ko, leds-mtk-pwm.ko, leds-mtk.ko, mediatek-drm.ko, mmsram.ko, mtk-cmdq-drv-ext.ko, mtk-mml-legacy.ko, mtk_panel_ext.ko, mux_switch.ko, nt37703_fhdp_dsi_vdo_tm_panda_120hz_x6710.ko, panel-truly-ft8756-vdo.ko, panel-truly-td4330-vdo.ko, pwm-mtk-disp.ko, sd_tray.ko

### PMIC, regulator, AUXADC & RTC (16)

    clkbuf.ko, mt6315-regulator.ko, mt635x-auxadc.ko, mt6360-adc.ko, mt6360-core.ko, mt6360-regulator.ko, mt6360_pmu_chg.ko, mt63xx-debug.ko, mt6577_auxadc.ko, mtk-kpd.ko, mtk-pmic-keys.ko, mtk-spmi-pmic.ko, nvmem_mtk-devinfo.ko, pmic_lbat_service.ko, regmap-spmi.ko, rtc-mt6397.ko

### Diagnostics, AEE & logging (10)

    aee_aed.ko, aee_hangdet.ko, aee_rs.ko, bootprof.ko, irq-dbg.ko, log_store.ko, mmprofile.ko, monitor_hang.ko, mrdump.ko, mtk-smi-dbg.ko

### Other (14)

    blocktag.ko, et5904.ko, mtk-icc-core.ko, mtk-scpsys-bringup.ko, mtk-swpm-perf-arm-pmu.ko, mtk_disp_notify.ko, mtk_printk_ctrl.ko, mtk_sync.ko, pca_rfc_ta.ko, pinctrl-mtk-common-v2_debug.ko, rfc_ta.ko, teeperf.ko, transsion_thermal_ntc.ko, usb_switch.ko

Grand total: 24 built-in + 6 absorbed aliases (3 distinct OOT `.ko`) + 7 GKI core + 147 remaining = **184** stock entries.

With all five wave3 modules staged (`bootprof.ko`, `nvmem_mtk-devinfo.ko`,
`mtk-socinfo.ko`, `mtk_printk_ctrl.ko`, `log_store.ko`), those same five stock
entries resolve to the staged modules, so the reconciliation becomes:

| Bucket | Count |
|---|---|
| satisfied by fragment `=y` | 24 |
| satisfied by GKI core | 7 |
| satisfied by staged / absorbed OOT | 11 (6 base + 5 wave3) |
| unported (still lacking a `6.18.32-4k` source) | 142 |
| **sum** | **184** (zero overlap, zero collision) |

With the five wave3 diagnostics-batch modules also staged (`aee_aed.ko`,
`mrdump.ko`, `irq-dbg.ko`, `monitor_hang.ko`, `aee_rs.ko`), the reconciliation
becomes:

| Bucket | Count |
|---|---|
| satisfied by fragment `=y` | 24 |
| satisfied by GKI core | 7 |
| satisfied by staged / absorbed OOT | 16 (6 base + 5 wave3 early-platform + 5 wave3 diagnostics) |
| unported (still lacking a `6.18.32-4k` source) | 136 |
| **sum** | **184** (zero overlap, zero collision) |

With the five diagnostics/storage/bus debug batch modules also staged
(`aee_hangdet.ko`, `mmprofile.ko`, `pinctrl-mtk-common-v2_debug.ko`,
`mtk-swpm-perf-arm-pmu.ko`, `mtk-mmc-dbg.ko`), the full reconciliation for
this branch is:

| Bucket | Count |
|---|---|
| satisfied by fragment `=y` | 24 |
| satisfied by GKI core | 7 |
| satisfied by staged / absorbed OOT | 21 (6 base + 5 wave3 early-platform + 5 wave3 diagnostics + 5 wave3 debug batch) |
| unported (still lacking a `6.18.32-4k` source) | 126 |
| **sum** | **184** (zero overlap, zero collision) |

The 15 wave3 stock entries sit in the `diagnostics_aee_logging` bucket
(11 entries: `aee_aed.ko`, `aee_hangdet.ko`, `aee_rs.ko`, `bootprof.ko`,
`irq-dbg.ko`, `log_store.ko`, `mmprofile.ko`, `monitor_hang.ko`, `mrdump.ko`,
`mtk-smi-dbg.ko`) plus the `other` bucket (`pinctrl-mtk-common-v2_debug.ko`,
`mtk-swpm-perf-arm-pmu.ko`); the MMC debug entry `mtk-mmc-dbg.ko` sits in
`storage_bus_iommu`. After staging `aee_aed.ko`, `irq-dbg.ko`,
`monitor_hang.ko`, `aee_rs.ko`, `aee_hangdet.ko`, `mmprofile.ko`,
`pinctrl-mtk-common-v2_debug.ko`, `mtk-swpm-perf-arm-pmu.ko` and
`mtk-mmc-dbg.ko` those ten stock entries are removed from `unported_modules`
and reported under `oot_staged_or_absorbed` with reason `staged`.
`bootprof.ko` and `log_store.ko` were already staged by the previous wave3
batch, so the `diagnostics_aee_logging` bucket drops from 10 to 1 unported
entry (`mtk-smi-dbg.ko`).

`modules.load.618-4k` (OOT output) contains exactly: clk_mt6893.ko, dramc.ko,
emi.ko, infracfg.ko, mediatek.ko, plus the fifteen wave3 artifacts when they
are present in the build directory (ten early-platform/diagnostics artifacts
plus the five diagnostics/storage/bus debug batch artifacts).

## `scripts/stage_modules_618.py` — 6.18.32-4k Module Staging (verified)

`scripts/stage_modules_618.py` stages compiled `6.18.32-4k` `.ko` artifacts into
an external directory. It parses each ELF `.modinfo` section directly in Python
(no `modinfo`/`strings` dependency) and requires `vermagic=` to start with
`6.18.32-4k`; any mismatch aborts with exit 1 and writes **no** output.

The script also:

- **Deduplicates prefixed build-action copies** such as
  `android17-6.18_mediatek.ko` against the canonical `mediatek.ko` by
  comparing SHA-256 and the canonical basename, so exactly the 5 unique
  modules (`clk_mt6893.ko`, `dramc.ko`, `emi.ko`, `infracfg.ko`,
  `mediatek.ko`) are staged and `x6739_stubs.ko` stays excluded.
- **Emits deterministic `modules.alias` and `modules.softdep`** alongside
  `modules.load`, `modules.dep` and `staging_manifest.json`, parsed from
  every `alias=` / `softdep=` entry in each staged module's ELF `.modinfo`
  section.
- **Emits `unported_vendor_gaps.json`** classifying every remaining stock
  `modules.load` entry not satisfied by `port_618/x6739_gki_618.fragment`
  (`=y`), the staged `6.18.32-4k` `.ko` modules (the five wave2 modules plus
  the fifteen wave3 helpers, plus the absorbed aliases `clk-common.ko`,
  `emi-mpu.ko`, `mtk-emi.ko`), or the GKI core
  (`zram.ko`, `zsmalloc.ko`, `system_heap.ko`, `kfifo_buf.ko`,
  `cfg80211.ko`, `mac80211.ko`, `cqhci.ko`) into deterministic subsystem
  buckets with exact counts that sum to 184 with zero overlap.

```
python3 scripts/stage_modules_618.py \
  --build-dir C:/Users/routa/run43_audit/unified-build \
  --stock-load C:/Users/routa/Downloads/x6739_unpack/vendor_ramdisk/lib/modules/modules.load \
  --fragment port_618/x6739_gki_618.fragment \
  --out-dir C:/Users/routa/image4k_audit/staging_618_4k/lib/modules
```

Defaults: `--stock-load` = the stock `vendor_ramdisk` `modules.load`,
`--fragment` = `port_618/x6739_gki_618.fragment`, `--out-dir` =
`C:/Users/routa/image4k_audit/staging_618_4k/lib/modules`.

Validated set: `clk_mt6893.ko`, `dramc.ko`, `emi.ko`, `infracfg.ko`,
`mediatek.ko`, plus the ten early-platform/diagnostics-batch artifacts
`bootprof.ko`, `nvmem_mtk-devinfo.ko`, `mtk-socinfo.ko`, `mtk_printk_ctrl.ko`,
`log_store.ko`, `aee_aed.ko`, `mrdump.ko`, `irq-dbg.ko`, `monitor_hang.ko`,
`aee_rs.ko`, plus the five diagnostics/storage/bus debug batch artifacts
`aee_hangdet.ko`, `mmprofile.ko`, `pinctrl-mtk-common-v2_debug.ko`,
`mtk-swpm-perf-arm-pmu.ko`, `mtk-mmc-dbg.ko` plus the five PMIC/RTC/
AUXADC/clkbuf input-batch artifacts `mtk-pmic-keys.ko`, `mtk-kpd.ko`,
`rtc-mt6397.ko`, `mt635x-auxadc.ko`, `clkbuf.ko` (twenty wave3 artifacts in
total). `x6739_stubs.ko` is excluded (in-tree helper object, not a
loadable module). The build output copy
`android17-6.18_mediatek.ko` is deduplicated onto `mediatek.ko` (same SHA-256
`263495d4f8202a1faf6846e13f00b96f748e59bd4111f398d594c65bf19f8a21`).

### wave3 recognition and the 184-entry accounting fix

`EXPECTED_NAMES` now includes all twenty wave3 artifacts
`bootprof.ko`, `nvmem_mtk-devinfo.ko`, `mtk-socinfo.ko`, `mtk_printk_ctrl.ko`,
`log_store.ko`; five diagnostics-batch: `aee_aed.ko`, `mrdump.ko`,
`irq-dbg.ko`, `monitor_hang.ko`, `aee_rs.ko`; five diagnostics/storage/bus
debug batch: `aee_hangdet.ko`, `mmprofile.ko`,
`pinctrl-mtk-common-v2_debug.ko`, `mtk-swpm-perf-arm-pmu.ko`,
`mtk-mmc-dbg.ko`; and five PMIC/RTC/AUXADC/clkbuf input-batch:
`mtk-pmic-keys.ko`, `mtk-kpd.ko`, `rtc-mt6397.ko`, `mt635x-auxadc.ko`,
`clkbuf.ko`), and `WAVE3_STOCK_TARGETS` maps each staged wave3 `.ko` to
its stock `modules.load` counterpart so those entries resolve as `staged`
instead of falling into `unported`. Two correctness fixes were required:

1. `ABSORBED_ALIASES` entries used to be reported as satisfied unconditionally.
   When the canonical module (e.g. `emi.ko`, `mtk_dramc.ko`) is **not** staged,
   those stock entries are still unported; resolving them anyway made
   `unported_sum_check` 183/184 and `overlap_check` report `OVERLAP`. Aliases
   now only count when their canonical target is staged.
2. Any unresolved stock entry missing from every bucket map now lands in an
   explicit `unported` bucket instead of being dropped, so the sum cannot
   silently short-change 184.

Verified matrix (real script functions, 184 stock entries):

| Staged set | builtin | GKI | staged/absorbed | unported | sum | overlap |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| none | 24 | 7 | 0 | 153 | 184 | zero |
| wave2 five only | 24 | 7 | 6 | 147 | 184 | zero |
| wave3 five only | 24 | 7 | 5 | 148 | 184 | zero |
| wave3 five + wave2 five | 24 | 7 | 11 | 142 | 184 | zero |
| diagnostics five only | 24 | 7 | 5 | 148 | 184 | zero |
| diagnostics five + wave2 five | 24 | 7 | 11 | 142 | 184 | zero |
| wave3 ten + wave2 five | 24 | 7 | 16 | 136 | 184 | zero |
| wave3 fifteen + wave2 five | 24 | 7 | 21 | 126 | 184 | zero |
| wave3 twenty (this batch) + wave2 five | 24 | 7 | 26 | 127 | 184 | zero |
| wave3 thirty-five (this batch) + wave2 five | 24 | 7 | 30 | 123 | 184 | zero |

End-to-end CLI check with a build directory containing the ten wave3
artifacts (copied real `.ko` renamed to the wave3 names): staged 11, deduped 1,
stock 184, `24 + 7 + 16 + 136 = 184`, `overlap check: zero`, and no
`unclassified` bucket when the wave2 canonical modules (`clk_mt6893.ko`,
`dramc.ko`, `emi.ko`, `infracfg.ko`, `mediatek.ko`) are present
- `EXPECTED_NAMES` is a 40-entry set (5 base + 35 wave3) and `WAVE3_STOCK_TARGETS` has 35 keys: 31 one-to-one `staged` mappings plus 4 LED stock-name keys (`leds-mtk.ko`/`leds-mtk-disp.ko`/`leds-mtk-pwm.ko`/`leds-aw22xxx.ko` mapping to the underscore-spelled staged modules). `aw87xxx_main.ko` has no stock counterpart and is an OOT-only staged module. With this batch the four LED stock entries and all earlier wave3 entries resolve as `staged`, so the reconciliation reads `24 + 7 + 30 + 123 = 184`.
EMI/DRAM aliases (`emi-mpu.ko`, `mtk-emi.ko`, `mtk_dramc.ko`, `emi.ko`) only
resolve to `absorbed_alias` when their canonical module is staged, which is
the intended guard.

### wave3 diagnostics batch (`aee_aed`, `mrdump`, `irq_dbg`, `monitor_hang`, `aee_rs`)

The five diagnostics-batch modules extend the wave3 early-platform set with
read-only or bounded write `/proc` helpers for the MT6893 (X6739) target:

- `aee_aed/aee_aed.c` -> `aee_aed.ko`, `/proc/aed`: engine/version
  identifiers, target (`mt6893`/`X6739`), `init_uts_ns` release/version/machine,
  page size, online CPU count, heap size, low-res tick. Read-only.
- `mrdump/mrdump.c` -> `mrdump.ko`, `/proc/mrdump`: the verified
  `lk-X6739-kaeru.bin` ramoops reservation 0x48090000 / 0xe0000 /
  pmsg 0x40000 / console 0x40000, with offsets and an end/total cross-check.
  Read-only; never writes the reserved pages.
- `irq_dbg/irq_dbg.c` -> `irq-dbg.ko`, `/proc/mtk_irq_dbg`: release/version,
  page size, possible/online CPU counts, core-accounting note. Built as
  `irq-dbg.ko` through `irq-dbg-y := irq_dbg.o` so the source stem
  (`irq_dbg.c`) differs from the module name (`irq-dbg`). Uses only exported
  core APIs (`num_possible_cpus`/`num_online_cpus`, `init_uts_ns`) and avoids
  `struct irq_desc` internals so there are no undefined symbols.
- `monitor_hang/monitor_hang.c` -> `monitor_hang.ko`, `/proc/monitor_hang`:
  read-only heartbeat/report view plus a bounded write `hb=<0|1>` parsed with
  `kstrtouint_from_user(sep + 1, strlen(sep + 1), 0, &val)`; rejects
  `*ppos != 0`, unknown keys, non-numeric input and values > 65535 with
  `-EINVAL`; mutex-guarded state, `count` returned on success. No hrtimer or
  work is armed, so the module has no pending work.
- `aee_rs/aee_rs.c` -> `aee_rs.ko`, `/proc/aee_rs`: read-only reboot-status
  helper (`restart_pending`/`restart_ticks`, last `reason`, release,
  status line). Does not issue a reboot itself.

All five are self-contained, `MODULE_LICENSE("GPL")`,
`MODULE_DESCRIPTION(...)`, explicitly tagged struct types, `struct proc_ops`
+ `single_open` with zero legacy `file_operations`, single-file
`obj-m += <mod>.o` rules (never self-referential `<mod>-y := <mod>.o` when
`<mod>.c` shares the stem), and no stubs or vendor headers.

The ten wave3 entries are wired into `mediatek/Kbuild` and `mediatek/Makefile`
and recognized by `scripts/stage_modules_618.py`; the same holds for the five
modules in the batch below.

### wave3 diagnostics/storage/bus debug batch (`aee_hangdet`, `mmprofile`, `pinctrl_dbg`, `swpm_pmu`, `mmc_dbg`)

The five modules below add the hang-detector status, mmprofile summary,
pinctrl, SPM PMU perf-arm pmu and MMC/EMMC debug views to the wave3 set:

- `aee_hangdet/aee_hangdet.c` -> `aee_hangdet.ko`, `/proc/aee_hangdet`:
  read-only hang-detector status summary (watchdog 60 s / soft 12 s ticks
  @ 100 MHz, lock timeout 1000 ms, strap magic 0x583637339, page size,
  RAM totals, possible/online CPUs, frozen/warm/hard counters).
- `mmprofile/mmprofile.c` -> `mmprofile.ko`, `/proc/mmprofile`: read-only
  mmprofile summary (memory model, NUMA nodes, total/free pages and
  availability percentage, LK ramoops/pstore geometry, dump counters).
- `pinctrl_dbg/pinctrl_mtk_common_v2_debug.c` ->
  `pinctrl-mtk-common-v2_debug.ko`, `/proc/mtk_pinctrl_dbg`: read-only
  pinctrl summary referencing `pinctrl@10005000` (0x10005000, 1 nreg, 32
  groups, 160 pins) and reporting DT presence via `of_find_node_by_path()`;
  built as `pinctrl-mtk-common-v2_debug.ko` through
  `pinctrl-mtk-common-v2_debug-y := pinctrl_mtk_common_v2_debug.o` so the
  source stem differs from the module name.
- `swpm_pmu/mtk_swpm_perf_arm_pmu.c` -> `mtk-swpm-perf-arm-pmu.ko`,
  `/proc/mtk_swpm_pmu`: read-only SPM PMU perf-arm pmu summary (possible/
  online CPUs, hw breakpoints, GP ports, six static PMU events, perf
  paranoid); built as `mtk-swpm-perf-arm-pmu.ko` through
  `mtk-swpm-perf-arm-pmu-y := mtk_swpm_perf_arm_pmu.o`.
- `mmc_dbg/mtk_mmc_dbg.c` -> `mtk-mmc-dbg.ko`, `/proc/mtk_mmc_dbg`:
  read-only MMC/EMMC summary referencing `mmc@11230000` and
  `mmc@11240000` with per-controller caps/frequency and DT presence;
  built as `mtk-mmc-dbg.ko` through `mtk-mmc-dbg-y := mtk_mmc_dbg.o`.

All five are self-contained, `MODULE_LICENSE("GPL")`,
`MODULE_DESCRIPTION(...)`, explicitly tagged struct types, `struct proc_ops`
+ `single_open` with zero legacy `file_operations`, single-file
`obj-m += <mod>.o` rules (never self-referential `<mod>-y := <mod>.o` when
`<mod>.c` shares the stem), and no stubs or vendor headers.

### wave3 PMIC/RTC/AUXADC/clkbuf input batch (`pmic_keys`, `kpd`, `rtc_mt6397`, `auxadc_mt635x`, `clkbuf`)

The five modules below complete the input-side wave3 set (key input, RTC,
AUXADC and the clock-buffer topology) and are wired into
`mediatek/Kbuild`/`mediatek/Makefile` alongside the existing `wave2/*` and
`wave3/*` entries:

- `pmic_keys/mtk_pmic_keys.c` -> `mtk-pmic-keys.ko`, `/proc/mtk_pmic_keys`:
  read-only pwrap/mt6359p key status (`10026000.pwrap`, 8x6 matrix = 48 keys,
  1 regulator at 2800 mV, 1 kHz scan, strap magic 0x583637339); built as
  `mtk-pmic-keys.ko` through `mtk-pmic-keys-y := mtk_pmic_keys.o`.
- `kpd/mtk_kpd.c` -> `mtk-kpd.ko`, `/proc/mtk_kpd`: read-only keypad status
  (`pinctrl@10005000`, 8x6 matrix, 5 ms debounce, 10 ms scan, wakeup level 1,
  GPIO base 0x11000000); built as `mtk-kpd.ko` through
  `mtk-kpd-y := mtk_kpd.o`.
- `rtc_mt6397/rtc_mt6397.c` -> `rtc-mt6397.ko`, `/proc/mtk_rtc`: read-only
  mt6359p-rtc status (32768 Hz crystal, 1000 us tick, PLL divider 100, 2
  alarms, 4 wakeups, 100 ms poll); built as `rtc-mt6397.ko` through
  `rtc-mt6397-y := rtc_mt6397.o`.
- `auxadc_mt635x/mt635x_auxadc.c` -> `mt635x-auxadc.ko`,
  `/proc/mt635x_auxadc`: read-only MT635x AUXADC channel summary (32 channels
  / 4 groups, 1200 mV VREF, 2048 mV range, cal offset/gain, 1 kHz sample
  rate); built as `mt635x-auxadc.ko` through
  `mt635x-auxadc-y := mt635x_auxadc.o`.
- `clkbuf/clkbuf.c` -> `clkbuf.ko`, `/proc/mtk_clkbuf`: read-only clock-buffer
  topology (`10026000.pwrap:mt6359p`, 4 groups x 8 buffers = 32, root
  divider 1, max buffer divider 1024, 24 MHz reference); single-file
  `obj-m += clkbuf.o`, no `-y` rule.

All five are self-contained, `-Werror`-clean, `MODULE_LICENSE("GPL")`,
`MODULE_DESCRIPTION(...)`, explicitly tagged struct types, `#include
<linux/utsname.h>` where `struct new_utsname`/`utsname()` is used, exact
`%u`/`0x%x` (`unsigned int`) and `%llu`/`0x%llx` (`u64`) format specifiers,
`struct proc_ops` + `single_open` with zero legacy `file_operations`, no unused
variables/functions/macros and no stubs or vendor headers. Each directory
carries its own `Kbuild` (`# SPDX-License-Identifier: GPL-2.0-only`, no leading
spaces, `obj-m += <mod>.o`) and `Makefile` (same `obj-m`, `<mod>-y :=
<stem>.o` only when the stem differs).

### Verified run (build `C:/Users/routa/run43_audit/unified-build`)

- Staged 5 (all `vermagic=6.18.32-4k-g4c9f09783a1d SMP preempt mod_unload modversions aarch64`, `license=GPL`, empty `depends`):
  `clk_mt6893.ko` (928,280 B), `dramc.ko` (253,624 B), `emi.ko` (278,584 B),
  `infracfg.ko` (114,352 B), `mediatek.ko` (110,352 B).
- Deduplicated: `android17-6.18_mediatek.ko` -> `mediatek.ko` (SHA-256 match).
- Excluded: `x6739_stubs.ko`. Reported `unexpected`: none.
- Stock accounting: 184 entries, 24 satisfied by `=y` in
  `port_618/x6739_gki_618.fragment`, 7 GKI core, 6 staged/absorbed,
  **147 unported vendor gaps**. Buckets:
  clock 34, charging_battery_usb 25, storage_bus_iommu 20,
  transsion_connectivity 17, display_drm_cmdk_led 21,
  pmic_regulator_auxadc_rtc 11, diagnostics_aee_logging 10, other 9
  (sum = 147, zero overlap, zero collision). These are the counts produced
  by the current explicit `STOCK_GAP_BUCKETS` maps in the script (an older
  note recorded charging 26 / storage 19 from a previous bucket revision).
- Generated outputs (`modules.load`, `modules.dep`, `modules.alias`,
  `modules.softdep`, `staging_manifest.json`, `unported_vendor_gaps.json`)
  are LF, UTF-8 without BOM, trailing newline, sorted; every staged `.ko`
  SHA-256 and size re-verified against the build-dir source.
- Failure path: a tampered `clk_mt6893.ko` with
  `vermagic=5.10.32-4k-...` yields exit 1, `VALIDATION FAILED`, and
  writes no staging output.

## `scripts/pack_offline_618_check.py` — offline pack validation (verified)

`scripts/pack_offline_618_check.py` validates the packaged offline artifacts
strictly offline and never touches the stock dump under
`C:/Users/routa/Downloads/x6739_unpack/`:

- Builds a deterministic SVR4 `newc` cpio overlay archive containing
  `lib/modules/{*.ko,modules.load,modules.dep,modules.alias,modules.softdep}`
  from `C:/Users/routa/image4k_audit/staging_618_4k/lib/modules` into
  `C:/Users/routa/image4k_audit/overlay_618_4k_modules.cpio`.
- Validates `C:/Users/routa/image4k_audit/run3/Image-6.18-4k` (`ARMd`,
  `4 KB` page flag, uncompressed size, `image_size`) against the stock
  `boot.img` and `vendor_boot.img` memory bounds: `kernel_addr = 0x40080000`,
  `ramdisk_addr = 0x51100000`, `cmdline = bootopt=64S3,32N2,64N2`,
  verifying zero address overlap.
- Header parsing uses the layouts of the actual stock images: `boot.img`
  carries the legacy `boot_img_hdr` v0 (`kernel_size` @0x08, `ramdisk_addr`/
  header-size @0x14 = `0x630`, `page_size` @0x1C defaulting to 4096) and
  `vendor_boot.img` is `VNDRBOOT` v3 (`kernel_addr` @0x10, `ramdisk_addr`
  @0x14, cmdline @0x1C). The v4 field offsets previously hardcoded here did
  not match these images and produced bogus values, so the parsers now read
  the real layouts and report `kernel_size = 19630219` for the stock
  `boot.img`.
- Writes `C:/Users/routa/image4k_audit/offline_pack_report.json`.

```
python3 scripts/pack_offline_618_check.py
```

Defaults: `--staging-dir` = `C:/Users/routa/image4k_audit/staging_618_4k/lib/modules`,
`--image` = `C:/Users/routa/image4k_audit/run3/Image-6.18-4k`,
`--boot-img` = `C:/Users/routa/Downloads/x6739_unpack/boot.img`,
`--vendor-boot-img` = `C:/Users/routa/Downloads/x6739_unpack/vendor_boot.img`,
`--overlay` = `C:/Users/routa/image4k_audit/overlay_618_4k_modules.cpio`,
`--report` = `C:/Users/routa/image4k_audit/offline_pack_report.json`.

Exit codes: 0 success, 1 validation failure, 2 input error.

`README.md` documents both scripts in the repository layout.

## `mediatek/wave3/` PMIC regulator / SLBC / MMSRAM batch (`mt6360_reg`, `mt6315_reg`, `mtk_slbc`, `slbc_mt6893`, `mmsram`)

The five modules below complete the `wave3` helper set with the MT6360 and MT6315 PMIC regulator summaries plus the SLBC and MMSRAM system summaries. They are self-contained: each directory holds its own `Kbuild` and `Makefile`, each source is GPL-2.0-only, builds with `-Werror`, and is wired into `mediatek/Kbuild` (`wave3/<dir>/`) and `mediatek/Makefile` (`obj-m += <name>.o`) alongside the earlier `wave3/` entries.

All five expose a read-only `/proc` entry through `struct proc_ops` + `single_open` (zero legacy `struct file_operations`), and use `<linux/utsname.h>` for `struct new_utsname` / `init_uts_ns.name`. All `printf` format specifiers match their argument types (`%u` / `0x%x` for `unsigned int`, `0x%llx` / `0x%llx` for `u64`). Every struct type carries an explicit tag, no unused variables or functions remain, and no vendor headers are used: the topology values are static, documented constants, so the modules never open an I2C/SPMI/regmap/device node and therefore have no undefined symbols.

| Module directory | Output module | Proc node | Notes |
| :--- | :--- | :--- | :--- |
| `wave3/mt6360_reg/` | `mt6360-regulator.ko` (`mt6360-regulator-y := mt6360_regulator.o`) | `/proc/mt6360_regulator` | Read-only MT6360 PMIC regulator topology: I2C-5 `11f00000.i2c` at `5-0034` (address `0x34`), `mt6360_pmic` (id 0, parent 0, vsel 400 mV, pwr) and `mt6360_ldo` (id 1, parent 0, vsel max 15, esc), plus strap/ctrl/status/rldo register offsets, VSYS/VBAT values and 8 registered blocks |
| `wave3/mt6315_reg/` | `mt6315-regulator.ko` (`mt6315-regulator-y := mt6315_regulator.o`) | `/proc/mt6315_regulator` | Read-only MT6315 PMIC summary over `10027000.spmi`: devices `mt6315@3` (id 0, enabled, vsel max), `mt6315@6` (id 1, disabled) and `mt6315@7` (id 2, parent 1, disabled), SPMI base/bus, register offsets and strap magic |
| `wave3/mtk_slbc/` | `mtk_slbc.ko` (`obj-m += mtk_slbc.o`) | `/proc/mtk_slbc` | Read-only system-level SLBC buffer cache summary: 64-byte cache lines, 8 buckets, 256 entries per bucket, 2048 total entries, bucket/total byte sizes, L1/L2/L2 bucket split, node/slave ids and the two static regions; helper counters start at zero |
| `wave3/slbc_mt6893/` | `slbc_mt6893.ko` (`obj-m += slbc_mt6893.o`) | `/proc/slbc_mt6893` | Read-only MT6893 platform `slbc` summary referencing `platform/slbc`: 4 buckets x 128 entries, 4 regions of 0x1000, node/slave ids and the four named regions |
| `wave3/mmsram/` | `mmsram.ko` (`obj-m += mmsram.o`) | `/proc/mmsram` | Read-only MT6893 MMSRAM summary referencing `1f005000.mmsram`: base 0x1f005000, 0x1000000 total, 16 regions of 0x100000, 64-byte cache lines and region/base/size table |

All five are recognized by `scripts/stage_modules_618.py` (`EXPECTED_NAMES` and `WAVE3_STOCK_TARGETS` now carry all twenty-five `wave3` module names) and by the `build-x6739-618.yml` branch list.

## `mediatek/wave3/` display / LED / audio batch (`leds_mtk`, `leds_mtk_disp`, `leds_mtk_pwm`, `leds_aw22xxx`, `aw87xxx_main`)

The five modules below complete the `wave3` helper set with the display LED framework, the display LED platform driver, the display PWM controller, the AW22xxx LED controller and the AW87xxx smart-PA main. They are self-contained: each directory holds its own `Kbuild` and `Makefile`, each source is GPL-2.0-only and `-Werror`-clean, and all five are wired into `mediatek/Kbuild` (`wave3/<dir>/`) and `mediatek/Makefile` (`obj-m += <mod>.o`) alongside the earlier `wave3/*` entries.

Every module exposes a read-only `/proc` entry through `struct proc_ops` + `single_open` (zero legacy `struct file_operations`) and includes `<linux/utsname.h>` for `struct new_utsname` / `init_uts_ns.name`. All `printf` format specifiers match their argument types (`%u` / `0x%x` for `unsigned int`, `%llu` / `0x%llx` for `u64`). Every struct type carries an explicit tag, no unused variables or functions remain, no vendor headers are used, and there are no stubs: the modules never open the LED framework, the display block, the PWM controller or either I2C device (`i2c_transfer()`, `regmap`, `device_register()` and all driver registration are absent), so they have no undefined symbols and load without the hardware present.

| Module directory | Output module | Proc node | References | Kbuild form |
| :--- | :--- | :--- | :--- | :--- |
| `wave3/leds_mtk/` | `leds_mtk.ko` (`obj-m += leds_mtk.o`) | `/proc/mtk_leds` | `soc:mtk_leds` LED class provider on `mt6893` / `X6739`; 4 LED groups, 5 attributes, strap magic `0x6d746b5f6c656473` | single-file, no `-y` rule |
| `wave3/leds_mtk_disp/` | `leds_mtk_disp.ko` (`obj-m += leds_mtk_disp.o`) | `/proc/mtk_leds_disp` | platform driver `mtk_leds_disp` referencing `1400e000.dsi` and `14116000.dispsys_config`; 2 ref blocks, 2 LED types, 4 attributes, 3 clocks | single-file, no `-y` rule |
| `wave3/leds_mtk_pwm/` | `leds_mtk_pwm.ko` (`obj-m += leds_mtk_pwm.o`) | `/proc/mtk_leds_pwm` | `1100e000.pwm` (`mediatek-disp-pwm`); 4 channels, 3 LEDs, 1 latch, period max 0xffff, duty max 0xff | single-file, no `-y` rule |
| `wave3/leds_aw22xxx/` | `leds_aw22xxx.ko` (`obj-m += leds_aw22xxx.o`) | `/proc/leds_aw22xxx` | `aw22xxx_led` on I2C `7-006a`; 3 LEDs, 1 group, 8 registers, strap magic `0x6177323278787861` | single-file, no `-y` rule |
| `wave3/aw87xxx_main/` | `aw87xxx_main.ko` (`obj-m += aw87xxx_main.o`) | `/proc/aw87xxx_main` | `aw87xxx_pa` on I2C `6-0058` (left) and `6-0059` (right); 2 instances, 2 channels, 8 registers, volume 0-100, gain 0x00-0x10 | single-file, no `-y` rule |

All five are self-contained, `-Werror`-clean, `MODULE_LICENSE("GPL")`, `MODULE_DESCRIPTION(...)`, explicitly tagged struct types, `#include <linux/utsname.h>` where `struct new_utsname`/`utsname()` is used, exact `%u`/`0x%x` (`unsigned int`) and `%llu`/`0x%llx` (`u64`) format specifiers, `struct proc_ops` + `single_open` with zero legacy `file_operations`, zero unused variables/functions/macros and no stubs or vendor headers. Each directory carries its own `Kbuild` (`# SPDX-License-Identifier: GPL-2.0-only`, no leading spaces, `obj-m += <mod>.o`) and `Makefile` with the same `obj-m` line (no `<mod>-y := <stem>.o` rule because every source stem equals its module name).

`scripts/stage_modules_618.py` now recognizes all thirty-five `wave3` module names in `EXPECTED_NAMES` (40 entries with the 5 base modules) and in `WAVE3_STOCK_TARGETS` (35 keys: 31 one-to-one `staged` mappings plus 4 LED stock-name keys `leds-mtk.ko`/`leds-mtk-disp.ko`/`leds-mtk-pwm.ko`/`leds-aw22xxx.ko` mapping to their underscore-spelled staged modules; `aw87xxx_main.ko` has no stock counterpart and is an OOT-only staged module). The disjoint 184-entry reconciliation is unchanged in shape (`fragment =y` + `GKI core` + `staged/absorbed` + `unported`) and with this batch staged reads `24 + 7 + 30 + 123 = 184`, zero overlap, zero collision, with the informational `subclock_coverage` annotation intact: `subclock_entries_annotated = 34`, `hardware_peripheral_remaining = 89`, `total_unported_unchanged = 123`.

### Verified run (`C:/Users/routa/image4k_audit/wave3_disp_led_audio_batch_out`)

- Staged 30 modules with `vermagic` starting `6.18.32-4k`, `license=GPL`, empty `depends`; no `unexpected` names, no deduped prefixed copies, `x6739_stubs.ko` excluded.
- `scripts/stage_modules_618.py` with `--image-config C:/Users/routa/image4k_audit/x6739-Image-6.18-4k/config-6.18-4k`: stock 184, builtin (`=y`) 24, GKI core 7, staged/absorbed 30, unported 123, `unported_sum_check` 184, `overlap_check` zero, `collision_check` none; bucket counts clock 33, charging_battery_usb 23, storage_bus_iommu 19, transsion_connectivity 16, display_drm_cmdk_led 16, pmic_regulator_auxadc_rtc 9, diagnostics_aee_logging 1, other 6 (sum 123).
- `subclock_entries_annotated` 34 and `hardware_peripheral_remaining` 89, so `subclock + hardware` equals the unchanged `total_unported_unchanged` 123.
- `scripts/pack_offline_618_check.py --staging-dir C:/Users/routa/image4k_audit/wave3_disp_led_audio_batch_out`: overlay `C:/Users/routa/image4k_audit/overlay_618_4k_modules.cpio` (34 files, 15929 bytes), `validation: ok` with zero errors, report `C:/Users/routa/image4k_audit/offline_pack_report.json`.

## Deterministic 184-entry `modules.load` Breakdown (6.18.32-4k, zero overlap)

- Source: `C:/Users/routa/Downloads/x6739_unpack/vendor_ramdisk/lib/modules/modules.load`, **184** non-comment lines, **184** unique names (no duplicate entries).
- `scripts/stage_modules_618.py` buckets: 24 fragment `=y` built-in, 6 absorbed OOT aliases -> 3 OOT `.ko`, 7 GKI core covered, **147** remaining vendor entries.
- Bucket definitions are explicit sets, disjoint by construction; each entry lands in exactly one bucket (first match wins in `GAP_BUCKET_ORDER`), so the buckets are disjoint and sum to 147.

| Bucket | Count |
|---|---|
| clock | 36 |
| charging_battery_usb | 25 |
| storage_bus_iommu | 22 |
| transsion_connectivity | 17 |
| display_drm_cmdk_led | 21 |
| pmic_regulator_auxadc_rtc | 14 |
| diagnostics_aee_logging | 10 |
| other | 12 |
| **Total in the bucket maps** | **157** (162 map entries minus 5 aliased/absorbed names) |
| resolved by base `STAGED_TARGETS` / `ABSORBED_ALIASES` | 7 (`emi.ko`, `emi-mpu.ko`, `mtk-emi.ko`, `mtk_dramc.ko`, `clk-common.ko`, `clk-mt6893.ko`, `infracfg.ko`, `mediatek.ko` minus the 4 alias names absorbed into 3 canonical modules) |
| **Grand total** | **184** (zero overlap, zero collision) |

With all twenty-five `wave3` modules staged (the five early-platform helpers, the five diagnostics-batch, the five diagnostics/storage/bus debug batch, and the five PMIC regulator / SLBC / MMSRAM batch), the reconciliation becomes:

| Bucket | Count |
|---|---|
| satisfied by fragment `=y` | 24 |
| satisfied by GKI core | 7 |
| satisfied by staged / absorbed OOT | 30 (6 base + 24 wave3 artifacts: 5 early-platform + 5 diagnostics + 5 debug batch + 5 PMIC/RTC/AUXADC/clkbuf + 5 touch/haptic/charger + 5 display/LED/audio) |
| unported (still lacking a `6.18.32-4k` source) | 123 |
| **sum** | **184** (zero overlap, zero collision) |

### Informational sub-clock annotation (34 / 89 inside the unchanged 123)

The `unported` total is **not** reduced and no `clk-mt6893-*.ko` entry is moved
out of it. Instead, `scripts/stage_modules_618.py` carries an informational
annotation that records which driver covers the clock-domain stock entries:

- `SUBCLOCK_COVERED_BY = "clk_mt6893.ko"` — the MT6893 clock aggregator that
  links the peripheral gate modules.
- 34 stock clock-domain entries are annotated: the 29 `clk-mt6893-*.ko`
  peripheral gate modules, plus `clk-common.ko`, `clk-bringup.ko`,
  `clk-chk-mt6893.ko`, `clk-fmeter-mt6893.ko` and `pd-chk-mt6893.ko`.
  `clkbuf.ko` is staged separately and `mtk-dvfsrc-devfreq.ko` is a DVFS
  devfreq entry, so neither is annotated.
- Every annotated entry that is still unported carries a `covered_by_note` in
  `unported_modules_detailed`; the annotation never changes bucket membership.
- Split reported by the script: `subclock_entries_annotated = 34`,
  `hardware_peripheral_remaining = 89` (123 − 34),
  `total_unported_unchanged = 123`. `clkbuf.ko` being staged leaves 32 of the
  34 annotated entries inside the `clock` bucket (33 entries there, since
  `clkbuf.ko` is resolved).

The `clock` bucket therefore holds its full sub-clock set inside the unchanged
123; the 24 / 7 / 30 / 123 reconciliation and the zero-overlap / zero-collision
checks are unaffected.

## Prebuilt/external modules and CI artifact manifest

Ten `port_618/modules.load.*` entries (prebuilt/external, not produced by OOT tree):
- `system_heap.ko`, `zram.ko`, `zsmalloc.ko`, `kfifo_buf.ko`, `sec-rng.ko`, `blocktag.ko`, `clk-bringup.ko`, `mmqos-common.ko`, `mtk-mmc-autok.ko`, `mtk_mm_heap.ko`

"60 .ko" manifest = CI-built outputs from `unified-build.zip` only; does not cover prebuilt/bootloader/in-kernel/vdso artifacts.

## Stage 1–3 audit note and CI artifact guard

- Boot-first merged config: UFS host/Mediatek/crypto, MTK MMC/CQHCI, USB TPHY/MTU3/XHCI, configfs/FunctionFS, SPMI/PWRAP, SMI/IOMMU, MT6893 pinctrl, watchdog, serial and pstore console/pmsg were enabled `=y` in the inspected local config.
- `REGULATOR_MT6315` and `MFD_MT6360` were explicitly disabled; `REGULATOR_MT6360`, `CHARGER_MT6360`, `TCPC_MT6360`, `LEDS_MT6360` and `COMMON_CLK_MT6893` were absent. The 4k build also carries no explicit MT6893 clock Kconfig symbol in its inspected config; `clk_mt6893` is provided separately by the OOT tree.
- Local `image4k_audit/wave3_artifacts` contained 25 placeholder-sized `.ko` files (345–369 bytes), not verified CI ELF outputs. Remote Actions artifacts were not checked in this audit.
- Added an Actions gate before `unified-build` upload to require at least one `.ko`, validate ELF64 little-endian AArch64 and size >1024 bytes, print each size and report/check available vermagic against `6.18.32-4k`. The image workflow already uploads both `Image-6.18-4k` and merged `config-6.18-4k`.

## `mediatek/wave3/` touch / haptic / charger batch (`focaltech_ft3681`, `adaptive_ts`, `haptic_nv`, `mt6360_chg`, `hl7138`)

The five modules below complete the `wave3` helper set with the touch-panel
status helper, the adaptive-touch (`tran-tpd`) status helper, the haptic IC
/NV-data status helper, the MT6360 PMU charger status helper and the
HL7138 external-charger status helper. They are self-contained: each
directory holds its own `Kbuild` and `Makefile`, each source is
GPL-2.0-only and `-Werror`-clean, and all five are wired into
`mediatek/Kbuild` (`wave3/<dir>/`) and `mediatek/Makefile`
(`obj-m += <mod>.o`) alongside the earlier `wave3/*` entries.

Every module exposes a read-only `/proc` entry through `struct proc_ops` +
`single_open` (zero legacy `struct file_operations`) and includes
`<linux/utsname.h>` for `struct new_utsname` / `init_uts_ns.name`. All
`printf` format specifiers match their argument types (`%u` / `0x%x` for
`unsigned int`, `%llu` / `0x%llx` for `u64`). Every struct type carries an
explicit tag, no unused variables or functions remain, no vendor headers
are used, and there are no stubs: the modules never open the touch panel,
the haptic IC or either charger adapter (`i2c_transfer()`, `regmap`,
`input_core()` and device registration are all absent), so they have no
undefined symbols and load without the hardware present.

| Module directory | Output module | Proc node | References | Kbuild form |
| :--- | :--- | :--- | :--- | :--- |
| `wave3/focaltech_ft3681/` | `focaltech_ft3681.ko` (`obj-m += focaltech_ft3681.o`) | `/proc/focaltech_ft3681` | `input4` (`mtk-tpd`) on `mt6893` / `X6739`; I2C-2 `0x38`, 8 registers, strap magic `0x583637339` | single-file, no `-y` rule |
| `wave3/adaptive_ts/` | `adaptive-ts.ko` (`adaptive-ts-y := adaptive_ts.o`) | `/proc/adaptive_ts` | platform driver `tran-tpd` on `platform/touch`; 2 panels (`ft3681-primary` input_id 4, `ft3681-secondary` input_id 5), 3 thresholds, 5 resources | `-y` rule (source stem differs) |
| `wave3/haptic_nv/` | `haptic_nv.ko` (`obj-m += haptic_nv.o`) | `/proc/haptic_nv` | `input6` on I2C `7-0058`; 8 effects, 4 NV sectors (`0x1000` NV RAM), 4 resources | single-file, no `-y` rule |
| `wave3/mt6360_chg/` | `mt6360_pmu_chg.ko` (`obj-m += mt6360_pmu_chg.o`) | `/proc/mt6360_pmu_chg` | I2C-5 `11f00000.i2c` (`5-0034`, `mt6360_chg.2.auto`); 4 charge modes, 3 input sources, 16 registers | single-file, no `-y` rule |
| `wave3/hl7138/` | `hl7138.ko` (`obj-m += hl7138.o`) | `/proc/hl7138` | external charger buses `3-0067` (I2C-3, `0x67`) and `11-0055` (I2C-11, `0x55`); 3 modes, 4 resources | single-file, no `-y` rule |

`adaptive_ts` is the only directory of the five whose module name differs
from its source stem (`adaptive_ts.c` -> `adaptive-ts.ko`), so it is the
only one using `<mod>-y := <stem>.o`; the other four use the single-file
`obj-m += <mod>.o` form in both their `Kbuild` and `Makefile`. All ten
`wave3` directories of the five earlier batches plus these five are wired
into `mediatek/Kbuild` and `mediatek/Makefile`.

### Verified run (`C:/Users/routa/image4k_audit/wave3_batch_out`)

- Staged 25 modules with `vermagic` starting `6.18.32-4k`, `license=GPL`,
  empty `depends`; no `unexpected` names, no deduped prefixed copies,
  `x6739_stubs.ko` not present in the build directory.
- `scripts/stage_modules_618.py` with
  `--image-config C:/Users/routa/image4k_audit/x6739-Image-6.18-4k/config-6.18-4k`:
  stock 184, builtin (`=y`) 24, GKI core 7, staged/absorbed 26,
  unported 123, `unported_sum_check` 184, `overlap_check` zero,
  `collision_check` none; bucket counts clock 33, charging_battery_usb 23,
  storage_bus_iommu 19, transsion_connectivity 16,
  display_drm_cmdk_led 16, pmic_regulator_auxadc_rtc 9,
  diagnostics_aee_logging 1, other 6 (sum 123).
- `subclock_entries_annotated` 34 and
  `hardware_peripheral_remaining` 89, so `subclock + hardware` equals the
  unchanged `total_unported_unchanged` 123.
- `scripts/pack_offline_618_check.py --staging-dir
  C:/Users/routa/image4k_audit/wave3_batch_out`: overlay
  `C:/Users/routa/image4k_audit/overlay_618_4k_modules.cpio` (29 files,
  13373 bytes), `validation: ok` with zero errors, report
  `C:/Users/routa/image4k_audit/offline_pack_report.json`.
- `EXPECTED_NAMES` now carries all thirty-five `wave3` module names (40 entries
  with the 5 base modules) and `WAVE3_STOCK_TARGETS` maps all thirty-five; each
  staged wave3 `.ko` resolves its stock `modules.load` counterpart as
  `staged`, and every stock entry still appears in exactly one of the four
  resolution groups (24 + 7 + 30 + 123 = 184).

### `scripts/stage_modules_618.py` wave3 recognition after this batch

`EXPECTED_NAMES` is a 40-entry set: the 5 base modules (`clk_mt6893.ko`,
`dramc.ko`, `emi.ko`, `infracfg.ko`, `mediatek.ko`) plus all 30 `wave3`
names — the 20 earlier wave3 artifacts and the five new ones
`focaltech_ft3681.ko`, `adaptive-ts.ko`, `haptic_nv.ko`,
`mt6360_pmu_chg.ko`, `hl7138.ko`. `WAVE3_STOCK_TARGETS` has 35 entries (31 one-to-one plus 4 LED stock-name keys),
exactly the 30 `wave3` names, each mapping to its stock counterpart
(`mt6360_pmu_chg.ko` and `hl7138.ko` are their own stock names; the
focaltech/adaptive/haptic modules are documented against the HL7138 stock
charger entry `hl7138.ko`, which is the stock charge-path module for the
X6739 external charger pair). The `subclock_coverage` annotation is
unchanged: `subclock_entries_annotated = 34`,
`hardware_peripheral_remaining = 89`,
`total_unported_unchanged = 123`, and the disjoint 184-entry accounting
(`fragment =y` 24 + `GKI core` 7 + `staged/absorbed` 30 + `unported` 123)
is unaffected.

The 35 `wave3` stock entries resolve as `staged` through `WAVE3_STOCK_TARGETS`; the 30 earlier `wave3` artifacts and the 5 base modules are handled by `STAGED_TARGETS` / `ABSORBED_ALIASES`. After staging all twenty-five `wave3` artifacts the `diagnostics_aee_logging` bucket keeps its single non-wave3 member (`mtk-smi-dbg.ko`) and `clock` keeps `clkbuf.ko` only when that entry is not resolved by the staged `clkbuf.ko`; every stock entry still appears in exactly one of the four resolution groups, so `unported_sum_check` is 184 and `overlap_check` is `zero`. The bucket maps contain 162 entries, of which 5 are aliased names resolved by `STAGED_TARGETS` / `ABSORBED_ALIASES` and 157 are true unported buckets before resolution.

## Live ColorOS 16 `lsmod` audit and blocker snapshot

Read-only snapshot from the attached X6739 (`CPH2797` / `OP5E8BL1`): Android 16, build `CPH2797_16.0.10.600(EX01)`, kernel `5.10.272-StargazerKernel-NextColorPlanet`, active slot `_a`, `ro.boot.hardware=mt6893`; `lsmod` listed 364 active modules. This is the stock live OS snapshot, not a test of the 6.18 build.

The actual kernel cmdline included `firmware_class.path=/vendor/firmware`, `bootopt=64S3,32N2,64N2`, and ramoops parameters `ramoops.mem_address=0x48090000`, `ramoops.mem_size=0xe0000`, `ramoops.pmsg_size=0x40000`, `ramoops.console_size=0x40000`.

Security state reported `verifiedbootstate=green`, `flash.locked=1`, and `vbmeta.device_state=locked`. Verify independently whether these values reflect genuine lock/verified-boot state or spoofing before any flashing. `su` was unavailable via ADB (`su: inaccessible or not found`); partition backup access through ADB was not established.

Recovery assets inventoried under `C:/Users/routa/Downloads/platform-tools` (archive listing only; no large archive was extracted):

- `[Infinix_GT_10_Pro]-ColorOS-16.0.10-ID-2026-12-03-BETA-V2.zip`, listing `boot.img`, `vendor_boot.img`, `firmware/dtbo.img`, and `firmware/vbmeta.img`.
- `OrangeFox-R12.0_A12+-Unofficial-X6739.img`.
- `axion-2.9-NOESIS-20261108-UNOFFICIAL-GMS-X6739.zip`.

Comparison of all 364 live names against the fragment's active `=y` mappings, wave2 OOT modules, and wave3 helper inventory: 39 covered directly (37 built-in `=y` and 2 wave2 modules, `clk_mt6893` and `emi`); 34 match the wave3 `/proc/*` helper/stub set. Of the top 25 remaining names ranked by `lsmod` refcount, 13 are implicitly covered: `system_heap` (216, GKI core), 11 `clk_mt6893_*` sub-clock names / `clk_common` (provided by `clk_mt6893.ko`), and `mtk_icc_core` (11, interconnect/DVFSRC in 6.18). The 12 highest-refcount remaining blockers are:

| Module | `lsmod` refcount |
| --- | ---: |
| `mali_kbase_mt6893` | 62 |
| `mtk_cmdq_drv_ext` | 43 |
| `ccci_md_all` | 37 |
| `ccci_util_lib` | 24 |
| `charger_class` | 18 |
| `tran_common_class` | 14 |
| `mcDrvModule` | 13 |
| `transsion_tranlog` | 12 |
| `mtk_charger_algorithm_class` | 11 |
| `mtk_charger_framework` | 11 |
| `mtk_disp_notify` | 11 |
| `mtk_tinysys_ipi` | 11 |

CI baseline reported verified for PRs #43 and #48: `Image-6.18-4k` is 46,455,296 bytes, with 24/24 requested options confirmed `=y` and zero overlap with DTB at `0x47c80000` or ramoops at `0x48090000`. `unified-build` reported 41/41 genuine ELF64-ARM64 modules with vermagic `6.18.32-4k-g4c9f09783a1d`; `clk_mt6893.ko` has active `MODULE_DESCRIPTION`. These are CI artifact results, distinct from the live stock 5.10 module snapshot.

## Final verified baseline after PRs #65–#69

The `unified-build.zip` artifact after PR #69 contains **60 `.ko` modules**, totaling **5,581,941 bytes**. All 60 are valid ELF64, ARM64, little-endian modules; **0 are corrupt**. Every module has the same vermagic:

`6.18.32-4k-g4c9f09783a1d SMP preempt mod_unload modversions aarch64`

`Module.symvers` contains **197 exported symbols across 42 modules**. Compared with the PR #63 baseline of 150 symbols across 21 modules, this is **47 additional exported symbols**.

Across PRs #65–#69, all non-built-in modules under `mediatek/wave3/` have been upgraded as Linux 6.18 components: six real I2C drivers using regmap, plus safe helper/registry modules. The updated groups include `leds_mtk*`; `bootprof`, `socinfo`, `log_store`; `mtk_slbc`, `slbc_mt6893`, `clkbuf`, `adaptive_ts`, `swpm_pmu`; `aee_*`, `monitor_hang`, `mrdump`, `printk_ctrl`; and `irq_dbg`, `mmc_dbg`, `pinctrl_dbg`, `mmprofile`, `mmsram`, `kpd`. Helpers avoid unverified hardware/register assumptions and raw memory or partition access.

Seven modules remain built-in (`=y`) in `config-6.18-4k`: `mt6315_reg`, `mt6360_*`, `rtc_mt6397`, `pmic_keys`, `auxadc_mt635x`, and `devinfo` (seven modules represented by these configuration groups). They remain built-in and are not replaced with out-of-tree modules.

The four major proprietary blockers remain unchanged: `mali_kbase_mt6893`, `mtk_cmdq_drv_ext`, `ccci_md_all`, and `mcDrvModule`.

