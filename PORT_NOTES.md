# MT6893 Out-of-Tree Driver Port — android17-6.18 (aarch64)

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