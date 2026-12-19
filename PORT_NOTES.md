# MT6893 Out-of-Tree Driver Port — android17-6.18 (aarch64)

Real MediaTek GPL driver sources ported for out-of-tree modules built with
droid-ddk against `android17-6.18`. No synthetic/placeholder drivers remain:
`wave1_clk` is a clean 6.18-pattern module and all MT6893 clock/scpsys/dramc/emi/
dvfsrc/infracfg files are genuine upstream/vendor sources.

## Provenance

### Primary real-source repo
- `https://github.com/Addster09/mtk-kernel-modules-bsp-6.6.git`
- Branch `android15-6.6`
- Commit `1561b421959f35203d9df6de53e0fe85cc4739aa`
- Local clone: `C:\Users\routa\Downloads\x6739_unpack\src_ref\mtk-bsp-6.6`
- Provides: `drivers/clk/mediatek/clk-mt6893.c` (2781 lines, GPL-2.0, MediaTek Inc., Owen Chen),
  `clk-mtk.c`, `clk-mux.c`, `clk-gate.c`, `clk-pll.c`, and their headers
  (`clk-mtk.h`, `clk-mux.h`, `clk-gate.h`, `include/dt-bindings/clock/mt6893-clk.h`,
  `include/soc/mediatek/mmdvfs_v3.h`, `include/linux/remoteproc/mtk_ccu.h`).

### Secondary real-source repo (MT6893-specific drivers)
- Full MT6893 kernel tree (Xiaomi `ares`/Dimensity 1200 lineage), cloned to
  `C:\Users\routa\Downloads\x6739_unpack\src_ref\xiaomi_mt6893`
- Provides: `drivers/memory/mediatek/dramc.c` (DRAMC controller, `.remove = dramc_remove`),
  `drivers/memory/mediatek/emicen.c` (Emi CEN controller),
  `include/memory/mediatek/dramc.h`, `include/memory/mediatek/emi.h`,
  `drivers/soc/mediatek/mtk-scpsys.c`, `mtk-infracfg.c`,
  `drivers/devfreq/helio-dvfsrc-v3/helio-dvfsrc-mt6893.c`,
  `drivers/devfreq/helio-dvfsrc-v3/helio-dvfsrc-opp-mt6893.c`.
- `include/soc/mediatek/mmdvfs_v3.h` resolves to kernel-only includes
  (`linux/clk-provider.h`, `linux/remoteproc/mtk_ccu.h`), so no extra MTK-internal headers
  were required for the clock module beyond the BSP set above.

### Upstream reference (API shape only)
- `https://github.com/torvalds/linux`, tag `v6.18`
- Confirmed upstream 6.18 has no MT6893 `clk-mt6893.c`, no `drivers/soc/mediatek/mtk-scpsys`,
  and no DRAMC/EMI; it was used only to verify 6.18 API signatures (`platform_driver.remove`
  is `void`, `class_create` single-arg, `timer_container_of` exists in `include/linux/timer.h`).

## 6.18 API fixes applied

- `platform_driver.remove` changed from `int` to `void` in `emi/emi-cen.c` (`emicen_remove`)
  and `dramc/dramc.c` (`dramc_remove`); stray `return 0;` removed from the `void` bodies.
- No `class_create`, `platform_get_irq`, or `timer_container_of` usage remains in the
  ported sources (checked by `scripts/validate_modules.ps1`).
- CRLF normalized to LF in every ported file; UTF-8 BOM stripped.

## Modules (under `mediatek/wave2/`)

| Module | Files | Source |
|--------|-------|--------|
| `clk` | `clk-mt6893.c` (2781 lines, GPL-2.0 Owen Chen), `clk-mtk.c/.h`, `clk-mux.c/.h`, `clk-gate.c/.h`, `clk-pll.c`, `mt-plat/aee.h`, `mt6893-clk.h`, `mmdvfs_v3.h`, `mtk_ccu.h` | Addster09/mtk-kernel-modules-bsp-6.6 @ 1561b421959f35203d9df6de53e0fe85cc4739aa |
| `dramc` | `dramc.c` (20125 bytes), `dramc.h` | xiaomi_mt6893 |
| `emi` | `emi.c` (was `emi-cen.c`, 35895 bytes), `emi.h` (3344 bytes) | xiaomi_mt6893 |
| `scpsys` | `scpsys.c` (was `mtk-scpsys-mt6893.c`, 17830 bytes, arch_initcall), `mtk-scpsys.c` (34056 bytes), `include/drivers/soc/mediatek/mtk-scpsys.h` (5527 bytes) | xiaomi_mt6893 core; BSP `mtk-scpsys-mt6893.c` |
| `dvfsrc` | `dvfsrc.c` (was `helio-dvfsrc-mt6893.c`, 17017 bytes), `helio-dvfsrc-opp-mt6893.c` (7144 bytes) | xiaomi_mt6893 `drivers/devfreq/helio-dvfsrc-v3/` |
| `infracfg` | `infracfg.c` (was `mtk-infracfg.c`, 3754 bytes, GPL-2.0 Pengutronix helper library) | xiaomi_mt6893 |

Each module has a real `Makefile` with `obj-m += <name>.o` and a `<obj>-y :=` source list.

## GitHub Actions failure (run 50459889527, commit 7b05aed) — root cause and fixes

Full log saved to `ci_error.md` (untracked, via `.git/info/exclude`).

5 `build-module` jobs failed. Two distinct root causes:

1. **dramc — circular object dependency.** Its Makefile had `obj-m += dramc.o` *and*
   `dramc-y := dramc.o`, so make saw `dramc.o <- dramc.o` ("Circular dramc.o <- dramc.o
   dependency dropped") and the linker got a missing `dramc.o`:
   `ld.lld: error: cannot open ./dramc.o: No such file or directory`.
   Fix: removed the redundant `dramc-y := dramc.o` line (source is `dramc.c`, built implicitly).

2. **emi / scpsys / dvfsrc / infracfg — wrong source filename.** The droid-ddk action
   (`feicong/android-kernel-build-action@v2`) requires `<module-name>.c` in the module
   directory, e.g. `emi/emi.c`, `scpsys/scpsys.c`, `dvfsrc/dvfsrc.c`, `infracfg/infracfg.c`,
   but the sources were named `emi-cen.c`, `mtk-scpsys-mt6893.c`,
   `helio-dvfsrc-mt6893.c`, `mtk-infracfg.c`. The action aborted with
   `Module source does not exist: <dir>/<dir>.c` before invoking make.
   Fix: renamed each primary driver source to `<mod>.c` (preserving the real driver body
   with its initcall/arch_initcall and 6.18 `void` remove) and set each Makefile's
   `<mod>-y :=` list to the real source objects (e.g. `scpsys-y := scpsys.o mtk-scpsys.o`).

No API-level or compile errors were present in the failing jobs — all five failed before
the kernel make step (four) or on the Makefile dependency cycle (dramc).

## Validation

- `scripts/validate_modules.ps1` checks: Makefile `obj-m` + source list, LF-only, no BOM,
  GPL license reference, no synthetic/placeholder markers, `void` remove signature,
  driver registration/initcall (or explicit DT/opp-data / GPL-helper-library classification).
- Result: `VALIDATION PASSED: all 6 module dirs ...` exit 0.
- `.github/workflows/build-x6739-618.yml` has `lint`, `upload-module`, and `build-module`
  jobs covering matrix `[x6739_stubs, wave1_clk, emi, dramc, scpsys, dvfsrc, infracfg]`
  against `android17-6.18` / `aarch64` via droid-ddk, LF/UTF-8 no BOM.

## Notes

- `wave1_clk` is retained as a clean 6.18-pattern module (real clock logic, void remove).
- `x6739_stubs` (Transsion telemetry removals) remains alongside the real modules.
- API conformance was verified against v6.18 headers (`platform_device.h`, `class.h`,
  `timer.h`); compile-time validation against the full DDDK was not run in this session.
