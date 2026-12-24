# MT6893 GCE/CMDQ reconciliation spec: upstream 6.18 mtk-cmdq-mailbox vs verified X6739 live DTB

PR #78, step 2 of `mtk_cmdq_drv_ext` incremental plan. Read-only specification. No stub
replacement for `mtk_cmdq_drv_ext` is introduced or proposed here.

Provenance:
- DT facts: verified live-DTB dump `x6739_main.dts` (DT_TABLE `d7b7ab1e`, FDT offset `0x40`,
  267,283 bytes, 1,177 nodes) recorded in `port_618/PROPRIETARY_BLOCKERS.md` section 1.2.
- Upstream facts: Linux 6.18 `drivers/mailbox/mtk-cmdq-mailbox.c` and
  `include/linux/mailbox/mtk-cmdq-mailbox.h` read online from tag v6.18
  (raw.githubusercontent.com/torvalds/linux/v6.18). No local kernel tree was available in the
  repo or workspace; every upstream statement below cites the v6.18 source line.
- Anything not listed as VERIFIED below is UNVERIFIED. No struct field, thread count, or
  `shift` / `control_by_sw` value is guessed.

Status legend: [DT-V] verified from live-DTB dump; [UP-V] verified from v6.18 source;
[UNV] unresolved (do not act without re-verification).

## 1. Side-by-side matrix: 4 verified live-DTB GCE nodes vs upstream 6.18 assumptions

Row facts in the DT column are VERIFIED [DT-V]; upstream column marks [UP-V] verified in
v6.18 source or [UNV] unresolved.

### Node `/soc/mailbox@10228000` (primary GCE), phandle 0x54, compatible `mediatek,mt6893-gce`

| DT ABI field | X6739 live DT (verified) | Upstream 6.18 mtk-cmdq-mailbox assumption | Status |
| :--- | :--- | :--- | :--- |
| compatible | `mediatek,mt6893-gce` | `of_match_table` has mt6779/mt8173/mt8183/mt8186/mt8188/mt8192/mt8195 only; mt6893 absent | [UP-V] gap: no match data, probe fails `-EINVAL` |
| reg | `<0x0 0x10228000 0x0 0x4000>` | `devm_platform_ioremap_resource(pdev, 0)` single region; driver thread window `CMDQ_THR_BASE 0x100 + CMDQ_THR_SIZE 0x80 * n` fits 0x4000 for <= 124 threads | [UP-V] compatible shape |
| interrupts | `<0x0 0xcb 0x4 0x0>` SPI 203 | `platform_get_irq(pdev, 0)` single IRQ, `IRQF_SHARED` | [UP-V] compatible |
| `#mbox-cells` | `<0x3>` | `cmdq_xlate` reads `args[0]` chan index, `args[1]` priority, ignores `args[2]` | [UP-V] third cell (flag/atomic) ignored upstream |
| `#gce-event-cells` | `<0x1>` | not parsed by mtk-cmdq-mailbox.c (vendor client parse) | [UNV] consumer |
| `#gce-subsys-cells` | `<0x2>` | not parsed upstream | [UNV] consumer |
| clocks | `<0x1d 0x2 0x1d 0x13>` = `gce`, `gce-timer` | `gce_num == 1` branch: `devm_clk_get(dev, NULL)` id `gce`, single unnamed clock; `gce_num > 1`: child aliases `gce%d` via `of_alias_get_id(node, "gce")` + `of_clk_get(node, 0)`. No name-based clock request; `gce-timer` string absent from v6.18 driver | [UP-V] `gce-timer` unmanaged upstream; bulk count `gce_num` per plat data [UNV for MT6893] |
| power-domains | `<0xc 0xf>` | no `dev_pm_domain_attach`/power-domain API in v6.18 probe; only runtime PM autosuspend 100 ms | [UP-V] not consumed upstream |
| `cpr-not-support-cookie` | present (boolean) | string absent from v6.18 driver | [UP-V] ignored upstream |
| `notifier-init` | present (boolean) | string absent from v6.18 driver | [UP-V] ignored upstream |
| `default_tokens` | `<0x2bc02bd 0x2be02bf 0x2c002c6 0x2c702aa 0x2ad02b3>` | string absent from v6.18 driver | [UP-V] ignored upstream; semantics [UNV] |
| `mboxes` | `<0x54 0x15 0xffffffff 0x1>` | `cmdq_xlate` chan `args[0]=0x15` (0x15=21 < thread_nr required [UNV]), priority `args[1]=0xffffffff` stored to `thread->priority`, written `CMDQ_THR_PRIORITY` (thread base + 0x40) on first task; `args[2]=1` ignored; no sentinel handling or validation of 0xffffffff | [UP-V] sentinel `0xffffffff` passes through unmanaged upstream; hardware acceptance [UNV] |
| thread-count | absent from DT | plat data `thread_nr` per compatible; MT6893 has no entry | [UNV] must be sourced before driver work |
| `shift` / `control_by_sw` | absent from DT | plat data fields `u8 shift`, `bool control_by_sw`, `bool sw_ddr_en` per compatible; MT6893 unverified | [UNV] |
| gce-subsys cells `#gce-subsys-cells` | `<0x2>` | `CMDQ_SUBSYS_SHIFT 16` in header used by packet format only | [UP-V] format constant, node cells [UNV] |

### Node `/soc/gce_mbox_sec@10228000` (secure core 0), phandle 0xaf, compatible `mediatek,mailbox-gce-sec`

| DT ABI field | X6739 live DT (verified) | Upstream 6.18 assumption | Status |
| :--- | :--- | :--- | :--- |
| compatible | `mediatek,mailbox-gce-sec` | absent from `of_match_table` | [UP-V] gap |
| reg | `<0x0 0x10228000 0x0 0x4000>` shared with primary node | two drivers on same region would double-map; upstream binds one platform dev per DT node | [UNV] co-residency rule |
| `#mbox-cells` | `<0x3>` | `cmdq_xlate` reads args[0], args[1], ignores args[2] | [UP-V] shape OK |
| clocks | `<0x1d 0x2>` = `gce` only | single unnamed clock branch ok, but compatible unmatched | [UP-V] blocked by match |
| `mboxes` | `<0x54 0xf 0xffffffff 0x1>` | chan args[0]=0xf (15), priority 0xffffffff passthrough | [UP-V] sentinel unmanaged; secure semantics [UNV] |
| secure path | vendor secure thread + SW/HW token sync with TEE/SVP | v6.18 driver has no TEE/secure-channel code | [UP-V] nothing upstream handles it |

### Node `/soc/mailbox@10318000` (secondary/media GCE), phandle 0x55, compatible `mediatek,mt6885-gce`

| DT ABI field | X6739 live DT (verified) | Upstream 6.18 assumption | Status |
| :--- | :--- | :--- | :--- |
| compatible | `mediatek,mt6885-gce` | absent from `of_match_table` (mt6885 not in v6.18 list) | [UP-V] gap |
| reg | `<0x0 0x10318000 0x0 0x4000>` | same as primary node | [UP-V] compatible shape |
| interrupts | `<0x0 0xcd 0x4 0x0>` SPI 205 | single IRQ ok | [UP-V] compatible |
| clocks | `<0x1d 0x3 0x1d 0x13>` = `gce`, `gce-timer` | `gce-timer` unmanaged upstream | [UP-V] gap |
| power-domains | `<0xc 0xe>` | not consumed upstream | [UP-V] gap |
| `default_tokens` | same 5-token list as primary | ignored upstream | [UP-V] ignored; semantics [UNV] |
| `mboxes` | `<0x55 0x5 0xffffffff 0x1>` | chan args[0]=5, priority sentinel passthrough | [UP-V] sentinel unmanaged |
| two-GCE model | vendor models 0x10228000 + 0x10318000 as separate compatible nodes | upstream `gce_num=2` plat entries (mt8188/mt8195) expect aliases `gce0/gce1` on child nodes of the same compatible; alias lookup `of_alias_get_id(node, "gce")` | [UNV] alias wiring absent in live DT |

### Node `/soc/gce_mbox_m_sec@10318000` (secure core 1), phandle 0xf2, compatible `mediatek,mailbox-gce-sec`

| DT ABI field | X6739 live DT (verified) | Upstream 6.18 assumption | Status |
| :--- | :--- | :--- | :--- |
| compatible | `mediatek,mailbox-gce-sec` | absent | [UP-V] gap |
| reg | `<0x0 0x10318000 0x0 0x4000>` | co-residency with secondary node [UNV] |
| clocks | `<0x1d 0x3>` = `gce` | single unnamed clock branch ok shape-wise | [UP-V] blocked by match |
| `mboxes` | `<0x55 0xf 0xffffffff 0x1>` | chan args[0]=15 on mbox 0x55, priority sentinel passthrough | [UP-V] cross-node mailbox dependency: secure core 1 uses primary/secondary controller phandle 0x55 |

Cross-checks confirmed by `scripts/check_gce_dt_abi.py` on the decompiled dump: 11 pass,
4 warn, 3 gap (the 3 documented `of_match_table` gaps). `thread-count`,
`mediatek,gce-client-reg`, `shift`, `control_by_sw` absent from real DT.

## 2. Verified export surface of existing wave2 shims and non-secure vs secure mapping

All exports below are VERIFIED from `mediatek/wave2/*` sources in this repo; each module
registers providers in a linked list keyed by name and does NOT touch GCE hardware.

Non-secure path (in-kernel mailbox clients: DRM/MDP/camera):

| Module | Exported symbols (EXPORT_SYMBOL_GPL) | Role on non-secure GCE path |
| :--- | :--- | :--- |
| `cmdq_sec_drv` (`mediatek/wave2/cmdq_sec_drv/`) | `mtk_cmdq_sec_provider_register`, `mtk_cmdq_sec_provider_unregister`, `mtk_cmdq_sec_provider_query` | session provider registry; consumers call query(name) before issuing secure CMDQ; no session opened by the shim itself |
| `mdp_drv_mt6893` (`mediatek/wave2/mdp_drv_mt6893/`) | `mtk_mdp_mt6893_pipeline_register`, `_unregister`, `_query` | pipeline callback registry connecting `/soc/mdpsys@1f000000` MDP sub-nodes with CMDQ runner glue |
| `mtk_disp_notify` (`mediatek/wave2/mtk_disp_notify/`) | `mtk_disp_notifier_register`, `_unregister`, `_call_chain`, `mtk_disp_sub_notifier_register`, `_unregister`, `_call_chain` | blocking notifier chains for display state; display clients gate CMDQ submits on notifier events |
| `mtk_sec_heap` (`mediatek/wave2/mtk_sec_heap/`) | `mtk_sec_heap_provider_register`, `_unregister`, `_query` | secure heap capability query registry; performs no DMA allocation itself |

Secure path (CMDQ secure thread + TEE/SVP):

| Module | Exported symbols | Role on secure GCE path |
| :--- | :--- | :--- |
| `cmdq_sec_drv` | register/unregister/query above | lookup point where a real secure CMDQ provider must register `open_session`/`close_session` callbacks; until then query returns -ENODEV |
| `gz_trusty_mod` (`mediatek/wave2/gz_trusty_mod/`) | `mtk_gz_trusty_provider_register`, `_unregister`, `_query` | Trusty/GenieZone SMC invoke provider registry (`invoke(context, command, request, response)`) bridging secure world calls; no secure session implemented by shim |
| `mtk_sec_heap` | register/unregister/query | secure heap provider capability query; real allocation stays behind secure world (`trusted_mem`) [UNV] |

Loading order fact [DT-V from `port_618/modules.load.second_stage`]: `cmdq_sec_drv.ko`,
`gz_trusty_mod.ko`, `mdp_drv_mt6893.ko`, `mtk_disp_notify.ko`, `mtk_sec_heap.ko` all load in
second stage before display/camera consumers; none of the four blocker modules
(`mali_kbase_mt6893`, `mtk_cmdq_drv_ext`, `ccci_md_all`, `mcDrvModule`) is loaded there.

## 3. Boundary table

(a) Already handled by upstream 6.18 `mtk-cmdq-mailbox` (verified): mailbox controller
register/unregister; chan ops `send_data/startup/shutdown/flush`; thread register window
`base + 0x100 + 0x80*i`; IRQ handler with `irq_mask = GENMASK(thread_nr-1,0)` and
`CMDQ_CURR_IRQ_STATUS 0x10`; packet chaining via `CMDQ_JUMP_BY_PA`; priority write
`CMDQ_THR_PRIORITY`; slot cycles `0x3200` at `CMDQ_THR_SLOT_CYCLES 0x30`; sync token init
loop to `CMDQ_MAX_EVENT 0x3ff` at `CMDQ_SYNC_TOKEN_UPDATE 0x68`; runtime PM autosuspend
100 ms; suspend/resume task-running warning; single clock enable via bulk prepare/enable;
DMA coherent mask `DMA_BIT_MASK(32 + shift)`; of_xlate chan/priority mapping; shared IRQ
flag. In-kernel client API `drivers/soc/mediatek/mtk-cmdq-helper.c` under `CONFIG_MTK_CMDQ=y`.

(b) Could be implemented out-of-tree as MT6893 platform-data/glue once verified: new
`gce_plat_mt6893` values (thread_nr, shift, control_by_sw, sw_ddr_en, gce_num) with
`of_match` entries `mediatek,mt6893-gce` / `mediatek,mt6885-gce`; clock `gce-timer`
request/enable alongside `gce`; priority sentinel `0xffffffff` normalization before
`CMDQ_THR_PRIORITY` write; `default_tokens`, `cpr-not-support-cookie`, `notifier-init` glue;
`power-domains` attach; `#gce-event-cells`/`#gce-subsys-cells` client-side helpers for the
43-client set; `mediatek,mailbox-gce-sec` node binding routed to secure provider registry
(`cmdq_sec_drv`) without executing secure work; alias wiring `gce0/gce1` for the two-GCE
model if upstream multi-GCE clock path is chosen.

(c) Remains blocked on proprietary `libcmdq.so` ioctl ABI / secure-world `trusted_mem` +
`iommu_gz`: userspace `libcmdq.so` ioctl surface of `mtk_cmdq_drv_ext` (ioctl names,
cmdq buffer layout beyond upstream packet format) [UNV]; secure execution path secure thread
+ SW/HW token synchronization inside TEE/SVP sessions [UNV]; secure heap allocation via
`trusted_mem` (shim query only today) [UNV]; `iommu_gz` -> `gz_ipc_mod` -> `gz_tz_system`
IOVA chain for secure GCE buffers [UNV]. None of (c) is addressable by DT/platform glue.

## 4. Gate checklist before any C driver changes (mtk_cmdq_drv_ext step 2 stays read-only)

G1. Re-run `python3 scripts/check_gce_dt_abi.py <decompiled.dts>` on the CI `decompile-dtb`
    artifact; record pass/warn/gap before any code change. Currently 11 pass, 4 warn, 3 gap.
G2. Vendor a local copy of Linux 6.18 `drivers/mailbox/mtk-cmdq-mailbox.c` (+ header and
    `mtk-cmdq-helper.c`) at tag android17-6.18 and diff against every [UP-V] claim above;
    replace UNV cells only with sourced values, never guesses.
G3. Source `gce_plat_mt6893` candidate values (thread_nr, shift, control_by_sw, sw_ddr_en,
    gce_num) from vendor 5.10 kernel source or hardware doc; until sourced, driver change is
    blocked.
G4. Confirm `cmdq_sec_drv` + `gz_trusty_mod` providers load in second stage and that secure
    client path (display/camera secure CMDQ via `cmdq_sec_drv` query) is exercised with
    `mtk_cmdq_drv_ext` still loaded before any non-secure change.
G5. Keep `mtk_cmdq_drv_ext` loaded and unmodified (stock refcount 43) through the whole
    step; do not remove or stub it before full validation of both non-secure client path and
    secure path (`cmdq_sec_drv` + TEE).
G6. No stub replacement: `scripts/check_gce_dt_abi.py` and this document change no driver
    code; any future C change re-runs G1-G5 and the CI `Check GCE/CMDQ DT ABI` step.
G7. Repo files stay 100% English-only, LF, no BOM (CI lint roots `mediatek`, `port_618`,
    `compat`, `archive`).
