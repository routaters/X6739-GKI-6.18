# Proprietary Blockers Audit: MT6893 (X6739) GKI 6.18

This document records the results of a *read-only* audit of the four largest proprietary blockers on the MediaTek MT6893 platform (Infinix GT 10 Pro / X6739) for porting Android 17 / Linux 6.18. The audit covers Device Tree (DTB `dts/dtb_flat_0_64.dtb`, 1,177 nodes parsed) node mapping, shim/helper components already available in the `X6739-GKI-6.18` repository, and actual *gap* analysis against upstream Linux subsystems.

---

## 1. Device Tree Node Mapping (`dts/dtb_flat_0_64.dtb`)

Target DTB extracted and verified from binary `dts/dtb_flat_0_64.dtb` (FDT v17, 267,283 bytes, total 1,177 nodes). Per Device Tree specification convention, nodes without a `status` property implicitly have status `enabled` (recorded as `(default enabled)`).

### 1.1 GPU / Mali (`mali_kbase_mt6893`)
- **/soc/mali@13000000**
  - `compatible`: `["mediatek,mali", "arm,mali-valhall"]`
  - `reg`: `0x13000000` (size `0x4000`)
  - `status`: `(default enabled)`
  - `interrupts`: `GPU` (0x16a), `MMU` (0x16b), `JOB` (0x16c), `EVENT` (0x16d), `PWR` (0x16e)
- **/soc/mali_dvfs_hint@13fbb000**
  - `compatible`: `["mediatek,mali_dvfs_hint", "syscon"]`
  - `reg`: `0x13fbb000` (size `0x1000`)
  - `status`: `(default enabled)`
- **/soc/gpufreq**
  - `compatible`: `["mediatek,gpufreq"]`
  - `reg`: `0x1020e000` (size `0x1000`), `0x1021e000` (size `0x1000`), `0x10023000` (size `0x1000`), `0x10025000` (size `0x1000`), `0x1002b000` (size `0x1000`), `0x1002e000` (size `0x1000`)
  - `status`: `(default enabled)`
- **/soc/gpufreq_wrapper**
  - `compatible`: `["mediatek,gpufreq_wrapper"]`
  - `reg`: `none`
  - `status`: `(default enabled)`
- **/soc/ged**
  - `compatible`: `["mediatek,ged"]`
  - `reg`: `none`
  - `status`: `(default enabled)`
- **/soc/gpueb@13c00000**
  - `compatible`: `["mediatek,gpueb"]`
  - `reg`: `0x13c40000` (size `0x22000`), `0x13c5fd80` (size `0x280`), `0x13c62004` (size `0x4`), `0x13c62074` (size `0x4`), `0x13c62000` (size `0x4`), `0x13c62078` (size `0x4`)
  - `status`: `(default enabled)`
- **/reserved-memory/reserve-memory-gpueb_share**
  - `compatible`: `["mediatek,reserve-memory-gpueb_share"]`
  - `reg`: `none`
  - `status`: `(default enabled)`

Verified live-DTB dump (`x6739_main.dts`, DT_TABLE `d7b7ab1e`, FDT offset `0x40`, 267,283 bytes, 1,177 nodes):
- `/soc/mali@13000000` (`phandle 0x149`): `compatible = "mediatek,mali", "arm,mali-valhall"`, `reg = <0x0 0x13000000 0x0 0x4000>`, 5 level-high IRQs `"GPU","MMU","JOB","EVENT","PWR"` (`0x16a`..`0x16e` / SPI 362..366), `operating-points-v2 = <0x88>`, `#cooling-cells = <0x2>`, `ged-supply = <0x89>`.
- `/soc/mali_dvfs_hint@13fbb000`: `compatible = "mediatek,mali_dvfs_hint", "syscon"`, `reg = <0x0 0x13fbb000 0x0 0x1000>`, `#clock-cells = <0x1>`.
- `/soc/gpufreq` (`phandle 0x90`): `compatible = "mediatek,gpufreq"`, 6 reg regions (`0x1020e000`, `0x1021e000`, `0x10023000`, `0x10025000`, `0x1002b000`, `0x1002e000`, `0x1000` each), 11 clocks (`clk_mux`, `clk_main_parent`, `clk_sub_parent`, `subsys_mfg_cg`, `mtcmos_mfg_async`, `mtcmos_mfg`, `mtcmos_mfg_core0`, `core1_2`, `core3_4`, `core5_6`, `core7_8`), `nvmem-cells` (`efuse_segment_cell`, `efuse_pod19`), supplies (`gpufreq_wrapper-supply`, `_vgpu-supply`, `_vsram_gpu-supply`).
- `/soc/gpufreq_wrapper` (`phandle 0x8d`): `gpufreq-version = <0x2>`, `dual-buck = <0x0>`.
- `/soc/ged` (`phandle 0x89`): `gpufreq-supply = <0x90>`.
- `/soc/gpueb@13c00000` (`phandle 0x1f2`): `gpueb-support = <0x0>`, `gpueb-logger-support = <0x0>`, `mbox_count = <0x1>`, `mbox_size = <0xa0>`, `slot_size = <0x4>`, 6 reg windows (`0x13c40000`/`0x22000`, `0x13c5fd80`/`0x280`, `0x13c62004`, `0x13c62074`, `0x13c62000`, `0x13c62078`), IRQ `mbox0` (`0x224` / SPI 548), 8 IPI channels (`IPI_ID_PLATFORM`, `GPUFREQ`, `SLEEP`, `TIMER`, `FHCTL`, `CCF`, `GPUMPU`, `FAST_DVFS`), `MEM_ID_LOG = 0x180000`.
- Read-only ABI record; no stub replacement for `mali_kbase_mt6893`.

### 1.2 GCE / CMDQ Engine (`mtk_cmdq_drv_ext`)
- **/soc/mailbox@10228000** (GCE / CMDQ Primary Core)
  - `compatible`: `["mediatek,mt6893-gce"]`
  - `reg`: `0x10228000` (size `0x4000`)
  - `status`: `(default enabled)`
  - `clocks`: `gce`, `gce-timer`
  - `#mbox-cells`: `3` (thread_id, priority, flag/atomic)
- **/soc/gce_mbox_sec@10228000** (GCE Secure Core 0)
  - `compatible`: `["mediatek,mailbox-gce-sec"]`
  - `reg`: `0x10228000` (size `0x4000`)
  - `status`: `(default enabled)`
- **/soc/mailbox@10318000** (GCE / CMDQ Secondary / Media Core)
  - `compatible`: `["mediatek,mt6885-gce"]`
  - `reg`: `0x10318000` (size `0x4000`)
  - `status`: `(default enabled)`
  - `clocks`: `gce`, `gce-timer`
  - `#mbox-cells`: `3`
- **/soc/gce_mbox_m_sec@10318000** (GCE Secure Core 1)
  - `compatible`: `["mediatek,mailbox-gce-sec"]`
  - `reg`: `0x10318000` (size `0x4000`)
  - `status`: `(default enabled)`
- **/soc/ktf-cmdq-test** & **/soc/cmdq-test**
  - `compatible`: `["mediatek,ktf-cmdq-test"]` / `["mediatek,cmdq-test"]`
  - `reg`: `none`
  - `status`: `(default enabled)`

6.18 Audit Notes (GCE/CMDQ):
- `of_match_table` 6.18 does not include `mediatek,mt6893-gce`, `mediatek,mt6885-gce`, or `mediatek,mailbox-gce-sec`.
- Sentinel priority `0xffffffff` and clock `gce-timer` are not managed upstream.
- `shift` and `control_by_sw` MT6893 remain `unverified`.

6.18 DT ABI check (PR #76, step 1):
- Run `python3 scripts/check_gce_dt_abi.py <decompiled.dts>` after the `decompile-dtb` CI job (`dtc -I dtb -O dts -o dtb_flat_0_64.dts dts/dtb_flat_0_64.dtb`), or `python3 scripts/check_gce_dt_abi.py --self-test` offline.
- Reports PASS/WARN/GAP for the four GCE nodes, three vendor compatibles, `gce-timer`, `0xffffffff` priority sentinel, `thread-count`, `gce-subsys`/`mediatek,gce-client-reg`, and `shift`/`control_by_sw`, plus the documented 6.18 `mtk-cmdq-mailbox` `of_match_table` gaps. Exit 0 by default; `--strict` exits 1 on any GAP.
- Read-only validation only; no stub replacement for `mtk_cmdq_drv_ext` is introduced.
- The `decompile-dtb` CI job in `.github/workflows/build-x6739-618.yml` runs `python3 scripts/check_gce_dt_abi.py dtb_flat_0_64.dts` non-strictly (exit 0 on warnings/gaps).

Verified live-DTB dump (PR #77, `x6739_main.dts`):
- DT_TABLE `d7b7ab1e`, FDT offset `0x40`, 267,283 bytes, 1,177 nodes; `check_gce_dt_abi.py` result: 11 pass, 4 warn, 3 gap.
- `/soc/mailbox@10228000` (`phandle 0x54`): `compatible = "mediatek,mt6893-gce"`, `reg = <0x0 0x10228000 0x0 0x4000>`, `interrupts = <0x0 0xcb 0x4 0x0>` (SPI 203), `#mbox-cells = <0x3>`, `#gce-event-cells = <0x1>`, `#gce-subsys-cells = <0x2>`, `clocks = <0x1d 0x2 0x1d 0x13>` (`gce`, `gce-timer`), `power-domains = <0xc 0xf>`, `cpr-not-support-cookie`, `notifier-init`, `default_tokens = <0x2bc02bd 0x2be02bf 0x2c002c6 0x2c702aa 0x2ad02b3>`, `mboxes = <0x54 0x15 0xffffffff 0x1>`.
- `/soc/gce_mbox_sec@10228000` (`phandle 0xaf`): `compatible = "mediatek,mailbox-gce-sec"`, `reg = <0x0 0x10228000 0x0 0x4000>`, `#mbox-cells = <0x3>`, `clocks = <0x1d 0x2>` (`gce`), `mboxes = <0x54 0xf 0xffffffff 0x1>`.
- `/soc/mailbox@10318000` (`phandle 0x55`): `compatible = "mediatek,mt6885-gce"`, `reg = <0x0 0x10318000 0x0 0x4000>`, `interrupts = <0x0 0xcd 0x4 0x0>` (SPI 205), `#mbox-cells = <0x3>`, `#gce-event-cells = <0x1>`, `#gce-subsys-cells = <0x2>`, `clocks = <0x1d 0x3 0x1d 0x13>` (`gce`, `gce-timer`), `power-domains = <0xc 0xe>`, `cpr-not-support-cookie`, `default_tokens = <0x2bc02bd 0x2be02bf 0x2c002c6 0x2c702aa 0x2ad02b3>`, `mboxes = <0x55 0x5 0xffffffff 0x1>`.
- `/soc/gce_mbox_m_sec@10318000` (`phandle 0xf2`): `compatible = "mediatek,mailbox-gce-sec"`, `reg = <0x0 0x10318000 0x0 0x4000>`, `#mbox-cells = <0x3>`, `clocks = <0x1d 0x3>` (`gce`), `mboxes = <0x55 0xf 0xffffffff 0x1>`.
- `thread-count`, `mediatek,gce-client-reg`, and `shift`/`control_by_sw` are absent from the real DT. `#mbox-cells = <3>`, the `0xffffffff` priority sentinel, and `gce-timer` must be reconciled against Linux 6.18 `drivers/mailbox/mtk-cmdq-mailbox.c` before implementing any driver changes; still no stub replacement.
- Step 2 reconciliation spec: `port_618/CMDQ_MT6893_RECONCILIATION.md` (verified vs unverified upstream 6.18 matrix, shim export surface, boundary table and gate checklist; no stub replacement).

### 1.3 CCCI / Modem / DPMAIF (`ccci_md_all`)
- **/soc/dpmaif@10014000** (Data Packet Management Accelerator Interface)
  - `compatible`: `["mediatek,dpmaif"]`
  - `reg`: `0x10014000` (size `0x1000`), `0x1022d000` (size `0x1000`), `0x1022c000` (size `0x1000`), `0x1022e000` (size `0x1000`)
  - `status`: `(default enabled)`
- **/soc/ccifdriver@10209000** (Cross-Core Interrupt Format AP-MD)
  - `compatible`: `["mediatek,ccci_ccif"]`
  - `reg`: `0x10209000` (size `0x1000`), `0x1020a000` (size `0x1000`)
  - `status`: `(default enabled)`
  - `interrupts`: `0xc2`, `0xc3`
- **/soc/md_ccif4@1024d000**
  - `compatible`: `["mediatek,md_ccif4"]`
  - `reg`: `0x1024d000` (size `0x1000`)
  - `status`: `(default enabled)`
- **/soc/ccci_scp@1023c000** (CCCI SCP Mailbox)
  - `compatible`: `["mediatek,ccci_md_scp"]`
  - `reg`: `0x1023c000` (size `0x1000`), `0x1023d000` (size `0x1000`)
  - `status`: `(default enabled)`
- **/soc/md_auxadc**
  - `compatible`: `["mediatek,md_auxadc"]`
  - `reg`: `none`
  - `status`: `(default enabled)`
- **/soc/md_ccci_rtc**
  - `compatible`: `["mediatek,md_ccci_rtc"]`
  - `reg`: `none`
  - `status`: `(default enabled)`
- **/md_power_throttling**
  - `compatible`: `["mediatek,md-power-throttling"]`
  - `reg`: `none`
  - `status`: `(default enabled)`
- **/pwrap@10026000/mt6359p/mt6359pregulator/buck_vmodem**
  - `compatible`: `none`
  - `reg`: `none`
  - `status`: `(default enabled)`

Verified live-DTB dump (`x6739_main.dts`, DT_TABLE `d7b7ab1e`, FDT offset `0x40`, 267,283 bytes, 1,177 nodes):
- `/soc/dpmaif@10014000` (`phandle 0x1a8`): `compatible = "mediatek,dpmaif"`, 4 reg windows (`0x10014000`, `0x1022d000`, `0x1022c000`, `0x1022e000`, `0x1000` each), IRQ `0xd1` (SPI 209, level-high), `dpmaif_ver = <0x2>`, `dpmaif_cap = <0x4>`, `net_spd_ver = <0x3>`, clocks `infra-dpmaif-clk` (`<0x1d 0x4e>`) & `infra-dpmaif-blk-clk` (`<0x1d 0x27>`), interconnect `icc-mdspd-bw` (`<0x3b 0x24 0x3b 0x0>`), `required-opps = <0x3c 0x3d>`.
- `/soc/ccifdriver@10209000` (`phandle 0x1b2`): `compatible = "mediatek,ccci_ccif"`, 2 reg windows (`0x10209000`, `0x1020a000`, `0x1000` each), `mediatek,sram_size = <0x200>`, IRQs `0xc2`, `0xc3` (SPI 194, 195), 6 clocks (`infra-ccif-ap`, `infra-ccif-md`, `infra-ccif1-ap`, `infra-ccif1-md`, `infra-ccif4-md`, `infra-ccif5-md`), `ccif-pericfg = <0x4c>`.
- `/soc/md_ccif4@1024d000`: `compatible = "mediatek,md_ccif4"`, `reg = <0x0 0x1024d000 0x0 0x1000>`.
- `/soc/ccci_scp@1023c000` (`phandle 0x1b5`): `compatible = "mediatek,ccci_md_scp"`, 2 reg windows (`0x1023c000`, `0x1023d000`, `0x1000` each), clocks `infra-ccif2-ap`, `infra-ccif2-md`.
- `/soc/md_auxadc` (`phandle 0x1b3`): `io-channels = <0x32 0x2>`, `io-channel-names = "md-channel", "md-battery"`.
- `/soc/md_ccci_rtc` (`phandle 0x1b4`): `nvmem-cells = <0x52>`, `nvmem-cell-names = "external-32k"`.
- Read-only ABI record; no stub replacement for `ccci_md_all`.

### 1.4 TEE / Trustonic MobiCore (`mcDrvModule`) & Trusty/MTEE
- **/soc/mobicore** (Trustonic MobiCore Kernel Driver Node)
  - `compatible`: `["trustonic,mobicore"]`
  - `reg`: `none`
  - `status`: `(default enabled)`
  - `trustonic,real-drv`: `0x1`
- **/soc/tee_sanity**
  - `compatible`: `["mediatek,tee_sanity"]`
  - `reg`: `none`
  - `status`: `(default enabled)`
- **/soc/mtee_svp** (MediaTek TEE Secure Video Path)
  - `compatible`: `["medaitek,svp"]` (nota bene: vendor typo in DT string)
  - `reg`: `none`
  - `status`: `(default enabled)`
- **/trusty** (Trusty TEE Base)
  - `compatible`: `["android,trusty-smc-v1"]`
  - `reg`: `none`
  - `status`: `(default enabled)`
- **/trusty/mtee**
  - `compatible`: `["mediatek,trusty-mtee-v1"]`
  - `reg`: `none`
  - `status`: `(default enabled)`
- **/trusty/gz-main** (GenieZone Hypervisor Bridge)
  - `compatible`: `["mediatek,trusty-gz"]`
  - `reg`: `none`
  - `status`: `(default enabled)`
- **/trusty/trusty-irq**, **/trusty/trusty-virtio**, **/trusty/trusty-gz-log**
  - `compatible`: `["android,trusty-irq-v1"]`, `["android,trusty-virtio-v1"]`, `["android,trusty-gz-log-v1"]`
  - `status`: `(default enabled)`

Verified live-DTB dump (`x6739_main.dts`, DT_TABLE `d7b7ab1e`, FDT offset `0x40`, 267,283 bytes, 1,177 nodes):
- `/soc/mobicore` (`phandle 0x1bc`): `compatible = "trustonic,mobicore"`, edge-rising IRQ `0x1f8` (SPI 504, trigger `0x1`), `trustonic,real-drv = <0x1>`.
- `/soc/tee_sanity`: `compatible = "mediatek,tee_sanity"`, edge-rising IRQ `0x1f9` (SPI 505, trigger `0x1`).
- `/soc/mtee_svp` (`phandle 0x1fa`): vendor typo `compatible = "medaitek,svp"`, children `MTEE` (`mediatek,mtk_svp_on_mtee_support`) and `SecureVideoPath` (`mediatek,mtk_sec_video_path_support`).
- `/trusty`: `compatible = "android,trusty-smc-v1"`, `tee-id = <0x0>`, `tee-name = "trusty"`, children `mtee` (`mediatek,trusty-mtee-v1`), `gz-main` (`mediatek,trusty-gz`), `trusty-irq` (`android,trusty-irq-v1`), `trusty-virtio` (`android,trusty-virtio-v1`), `trusty-gz-log` (`android,trusty-gz-log-v1`).
- Read-only ABI record; no stub replacement for `mcDrvModule`.

---

## 2. Components & Helpers Available in Upstream / Repo 6.18

The `X6739-GKI-6.18` repository and defconfig fragment `port_618/x6739_gki_618.fragment` provide the following build foundation and stub interfaces:

1. **`mtk_gpu_hal`** (`mediatek/wave2/mtk_gpu_hal/`)
   - GPU frequency & voltage getter callback registration module (`mtk_gpu_hal_register_ops`, `mtk_gpu_hal_get_cur_freq`, `mtk_gpu_hal_get_cur_volt`). Exposes `/proc/mtk_gpu_hal` entry without private dependency on `mali_kbase`.
2. **`CONFIG_MTK_CMDQ=y` & `CONFIG_MTK_CMDQ_MBOX=y`** (`port_618/x6739_gki_618.fragment`)
   - Upstream Linux GCE Mailbox driver (`drivers/mailbox/mtk-cmdq-mailbox.c` and `drivers/soc/mediatek/mtk-cmdq-helper.c`) enabled in kernel image 6.18, providing basic GCE command buffer creation and mailbox transfer via Mailbox Framework.
3. **`cmdq_sec_drv`** (`mediatek/wave2/cmdq_sec_drv/`)
   - Secure session provider registration helper (`mtk_cmdq_sec_provider_register`, `mtk_cmdq_sec_provider_query`) bridging display/camera secure CMDQ execution requests to TEE/SVP.
4. **`mdp_drv_mt6893`** (`mediatek/wave2/mdp_drv_mt6893/`)
   - Shim pipeline callback registry (`mtk_mdp_mt6893_pipeline_register`) connecting Media Data Path sub-nodes (`/soc/mdpsys@1f000000`, `mdp_rdma`, `mdp_wrot`) with CMDQ runner.
5. **`ccci_util_lib`** (`mediatek/wave2/ccci_util_lib/`)
   - Modem state helper functions (`ccci_util_get_md_state`, `ccci_util_set_md_state`), ring buffer log (`/proc/ccci_util_lib`), and AP-MD blocking notifier chain.
6. **`gz_trusty_mod`** (`mediatek/wave2/gz_trusty_mod/`)
   - GenieZone/Trusty bridge provider module (`mtk_gz_trusty_provider_register`, `mtk_gz_trusty_provider_query`) for SMC invoke calls between Trusty TEE and GZ hypervisor.
7. **`CONFIG_MTK_SCP=y`** (`port_618/x6739_gki_618.fragment`)
   - Upstream System Control Processor (SCP) coprocessor remoteproc sub-driver enabled, managing basic SCP power and IPI (`/soc/scp@10700000`, `mediatek,scp`).

---

## 3. Real Gap Matrix: Vendor vs. Upstream Generic

Fundamental differences (*real gaps*) exist between generic upstream Linux options and proprietary vendor drivers. The assumption that generic upstream drivers can directly replace vendor drivers without adjustment is incorrect.

| Blocked Subsystem | Vendor Proprietary Driver | Upstream / Generic Option | Why Upstream Is Not Yet Equivalent to Vendor Driver |
| :--- | :--- | :--- | :--- |
| **GPU Driver** | `mali_kbase_mt6893` (Mali-G77 MC9 Valhall v1 / CSF-predecessor) | `CONFIG_DRM_PANFROST` | 1. Upstream Panfrost on 6.18 focuses on Midgard/Bifrost GPUs with early Valhall support; Panfrost does not yet support ARM/MediaTek MT6893 private Job Control structure DVFS hint (`0x13fbb000`) & `gpueb` (`0x13c00000`).<br>2. Vendor Mali DDK userspace binaries (`libGLES_mali.so` in ColorOS/MIMU) tightly bound to proprietary `kbase` ioctl ABI (e.g., `KBASE_IOCTL_JOB_SUBMIT`, custom memory allocation).<br>3. `ged` (Global Edge Optimization) subsystem and MTK GPU QoS integration for mobile power/thermal throttling not supported by generic Panfrost. |
| **GCE / CMDQ Execution** | `mtk_cmdq_drv_ext` (Refcount = 43) | `CONFIG_MTK_CMDQ` / `CONFIG_MTK_CMDQ_MBOX` | 1. Vendor `mtk_cmdq_drv_ext` exposes direct ioctl interface to userspace `libcmdq.so` and manages secure execution path (secure thread, SW/HW token synchronization) with TEE/SVP.<br>2. Upstream `mtk-cmdq-helper` acts only as in-kernel mailbox client API for DRM/MDP drivers; upstream does not yet provide complex userspace ioctl interface and management of 43 clients (Display DRM, Camera DIP/ISP/WPE, VDEC/VENC, MDP). |
| **Modem Protocol Interface** | `ccci_md_all` (Refcount = 37) | Generic `REMOTEPROC` / WWAN / TTY | 1. MT6893 modem communicates via proprietary CCCI (Cross-Core Communication Interface) protocol using combination of hardware DPMAIF (`0x10014000`), CCIF (`0x10209000`, `0x1024d000`), and SHM ring buffer.<br>2. Generic `REMOTEPROC` only handles coprocessor firmware boot/reset (like SCP), not high-speed network packet data flow, modem control RPC, SIM hot-plug, and NVRAM handshake required by vendor `muxd` / RIL daemon. |
| **Secure OS / TEE Interface** | `mcDrvModule` (Trustonic MobiCore / TEE) | Generic `CONFIG_TEE` / OP-TEE | 1. X6739 TEE firmware uses Trustonic MobiCore (`trustonic,mobicore`) and MediaTek MTEE/GenieZone (`mediatek,trusty-mtee-v1`), not OP-TEE.<br>2. Upstream generic `CONFIG_TEE` expects OP-TEE SMC ABI (`linaro,optee-tz`). Enabling generic upstream TEE will not open sessions to Trustonic applets (Keymaster/Keystore, DRM Widevine L1, HDCP, Fingerprint) stored in MT6893 secure world firmware. |

---

## 4. Next Safe Bring-Up Priorities

To maintain kernel stability and minimize bootloop/panic risk during early bring-up:

1. **Validate DT GCE ABI Compatibility**:
   - Verify ABI compatibility of GCE DT nodes (`mediatek,mt6893-gce` at `0x10228000` and `mediatek,mt6885-gce` at `0x10318000`) against upstream kernel mailbox driver `CONFIG_MTK_CMDQ`.
   - Ensure mapping supports thread count, subsys offset, and event IDs used by display clients (`mediatek_drm`, `mdp_drv_mt6893`).
2. **Strict Driver Isolation**:
   - **Do not** remove or replace `mtk_cmdq_drv_ext` with stub implementations before full validation against both normal client path (*non-secure client path*) and *secure path* (`cmdq_sec_drv` + TEE) is complete.
   - Keep `cmdq_sec_drv` and `gz_trusty_mod` registration modules in *second-stage module loading* (`port_618/modules.load.second_stage`) so display/camera driver symbol dependencies remain satisfied.