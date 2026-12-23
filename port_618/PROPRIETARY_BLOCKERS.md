# Proprietary Blockers Audit: MT6893 (X6739) GKI 6.18

Dokumen ini mencatat hasil audit *read-only* terhadap empat blocker proprietary terbesar pada platform MediaTek MT6893 (Infinix GT 10 Pro / X6739) untuk porting Android 17 / Linux 6.18. Audit mencakup pemetaan node Device Tree (DTB `dts/dtb_flat_0_64.dtb`, 1.177 node parsed), komponen shim/helper yang sudah tersedia di repositori `X6739-GKI-6.18`, serta analisis *gap* nyata terhadap subsistem upstream Linux.

---

## 1. Pemetaan Node Device Tree (`dts/dtb_flat_0_64.dtb`)

DTB target diekstrak dan diverifikasi secara biner dari `dts/dtb_flat_0_64.dtb` (FDT v17, 267.283 byte, total 1.177 node).
Sesuai konvensi Device Tree specification, node tanpa properti `status` secara implisit berstatus `enabled` (dicatat sebagai `(default enabled)`).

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

Catatan audit 6.18 (GCE/CMDQ):

- `of_match_table` 6.18 tidak memuat `mediatek,mt6893-gce`, `mediatek,mt6885-gce`, maupun `mediatek,mailbox-gce-sec`.
- Sentinel priority `0xffffffff` dan clock `gce-timer` tidak dikelola upstream.
- `shift` dan `control_by_sw` MT6893 masih `unverified`.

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
  - `compatible`: `["medaitek,svp"]` (nota bene: typo vendor pada string DT)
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

---

## 2. Komponen & Helper Tersedia di Upstream / Repo 6.18

Repositori `X6739-GKI-6.18` dan defconfig fragment `port_618/x6739_gki_618.fragment` telah menyediakan landasan build dan stub interface berikut:

1. **`mtk_gpu_hal`** (`mediatek/wave2/mtk_gpu_hal/`)
   - Modul registri callback GPU frequency & voltage getter (`mtk_gpu_hal_register_ops`, `mtk_gpu_hal_get_cur_freq`, `mtk_gpu_hal_get_cur_volt`). Memunculkan entri `/proc/mtk_gpu_hal` tanpa ketergantungan privat pada `mali_kbase`.
2. **`CONFIG_MTK_CMDQ=y` & `CONFIG_MTK_CMDQ_MBOX=y`** (`port_618/x6739_gki_618.fragment`)
   - Driver GCE Mailbox upstream Linux (`drivers/mailbox/mtk-cmdq-mailbox.c` dan `drivers/soc/mediatek/mtk-cmdq-helper.c`) diaktifkan dalam kernel image 6.18, menyediakan fungsi dasar pembuatan command buffer GCE dan transfer mailbox via Mailbox Framework.
3. **`cmdq_sec_drv`** (`mediatek/wave2/cmdq_sec_drv/`)
   - Helper registri provider secure session (`mtk_cmdq_sec_provider_register`, `mtk_cmdq_sec_provider_query`) untuk menjembatani permintaan eksekusi secure CMDQ dari display/camera ke TEE/SVP.
4. **`mdp_drv_mt6893`** (`mediatek/wave2/mdp_drv_mt6893/`)
   - Shim pipeline callback registry (`mtk_mdp_mt6893_pipeline_register`) yang menghubungkan sub-node Media Data Path (`/soc/mdpsys@1f000000`, `mdp_rdma`, `mdp_wrot`) dengan CMDQ runner.
5. **`ccci_util_lib`** (`mediatek/wave2/ccci_util_lib/`)
   - Helper fungsi state modem (`ccci_util_get_md_state`, `ccci_util_set_md_state`), ring buffer log (`/proc/ccci_util_lib`), serta notifier chain AP-MD blocking.
6. **`gz_trusty_mod`** (`mediatek/wave2/gz_trusty_mod/`)
   - Modul bridge provider GenieZone/Trusty (`mtk_gz_trusty_provider_register`, `mtk_gz_trusty_provider_query`) untuk pemanggilan SMC invoke antar Trusty TEE dan hypervisor GZ.
7. **`CONFIG_MTK_SCP=y`** (`port_618/x6739_gki_618.fragment`)
   - Sub-driver System Control Processor (SCP) coprocessor remoteproc upstream diaktifkan, mengelola daya dan IPI dasar SCP (`/soc/scp@10700000`, `mediatek,scp`).

---

## 3. Real Gap Matrix: Vendor vs. Upstream Generic

Terdapat perbedaan mendasar (*real gaps*) antara opsi generic upstream Linux dan driver vendor proprietary. Asumsi bahwa driver generic upstream dapat langsung menggantikan driver vendor tanpa penyesuaian adalah keliru.

| Blocked Subsystem | Driver Vendor Proprietary | Opsi Upstream / Generic | Alasan Mengapa Upstream Belum Setara dengan Driver Vendor |
| :--- | :--- | :--- | :--- |
| **GPU Driver** | `mali_kbase_mt6893` (Mali-G77 MC9 Valhall v1 / CSF-predecessor) | `CONFIG_DRM_PANFROST` | 1. Panfrost upstream pada 6.18 berfokus pada GPU Midgard/Bifrost dan support Valhall tingkat awal; Panfrost belum mendukung struktur Job Control privat ARM/MediaTek MT6893 DVFS hint (`0x13fbb000`) & `gpueb` (`0x13c00000`).<br>2. Userland Mali DDK binari vendor (`libGLES_mali.so` di ColorOS/MIMU) terikat erat pada ABI `kbase` ioctl privat (misal `KBASE_IOCTL_JOB_SUBMIT`, custom memory allocation).<br>3. Integrasi subsistem `ged` (Global Edge Optimization) dan MTK GPU QoS untuk throttling daya/termal seluler tidak didukung oleh Panfrost generic. |
| **GCE / CMDQ Execution** | `mtk_cmdq_drv_ext` (Refcount = 43) | `CONFIG_MTK_CMDQ` / `CONFIG_MTK_CMDQ_MBOX` | 1. Driver `mtk_cmdq_drv_ext` vendor mengekspos ioctl interface langsung ke `libcmdq.so` pengguna serta mengelola secure execution path (secure thread, SW/HW token synchronization) bersama TEE/SVP.<br>2. Upstream `mtk-cmdq-helper` hanya bertindak sebagai in-kernel mailbox client API untuk driver DRM/MDP; upstream belum menyediakan interface userland ioctl kompleks dan manajemen 43 client (Display DRM, Camera DIP/ISP/WPE, VDEC/VENC, MDP). |
| **Modem Protocol Interface** | `ccci_md_all` (Refcount = 37) | Generic `REMOTEPROC` / WWAN / TTY | 1. Modem MT6893 berkomunikasi melalui protokol proprietary CCCI (Cross-Core Communication Interface) yang menggunakan kombinasi hardware DPMAIF (`0x10014000`), CCIF (`0x10209000`, `0x1024d000`), dan ring buffer SHM.<br>2. Generic `REMOTEPROC` hanya menangani boot/reset firmware coprocessor (seperti SCP), bukan alur paket data jaringan berkecepatan tinggi, control RPC modem, SIM hot-plug, dan NVRAM handshake yang dibutuhkan oleh daemon `muxd` / RIL vendor. |
| **Secure OS / TEE Interface** | `mcDrvModule` (Trustonic MobiCore / TEE) | Generic `CONFIG_TEE` / OP-TEE | 1. Firmware TEE pada X6739 menggunakan Trustonic MobiCore (`trustonic,mobicore`) dan MediaTek MTEE/GenieZone (`mediatek,trusty-mtee-v1`), bukan OP-TEE.<br>2. Generic `CONFIG_TEE` upstream mengharapkan ABI SMC OP-TEE (`linaro,optee-tz`). Mengaktifkan generic TEE upstream tidak akan dapat membuka session ke Trustonic applets (Keymaster/Keystore, DRM Widevine L1, HDCP, Fingerprint) yang tersimpan pada firmware secure world MT6893. |

---

## 4. Prioritas Bring-Up Aman Berikutnya

Untuk mempertahankan kestabilan kernel dan meminimalkan risiko bootloop/panic pada tahap awal bring-up:

1. **Validasi DT GCE ABI Compatibility**:
   - Telusuri kecocokan ABI node DT GCE (`mediatek,mt6893-gce` di `0x10228000` dan `mediatek,mt6885-gce` di `0x10318000`) terhadap driver mailbox kernel upstream `CONFIG_MTK_CMDQ`.
   - Pastikan pemetaannya mendukung jumlah thread, subsys offset, dan event ID yang digunakan oleh client display (`mediatek_drm`, `mdp_drv_mt6893`).
2. **Strict Driver Isolation**:
   - **Jangan** melepaskan atau mengganti `mtk_cmdq_drv_ext` dengan implementasi stubs sebelum validasi penuh terhadap client jalur normal (*non-secure client path*) maupun *secure path* (`cmdq_sec_drv` + TEE) selesai dilakukan.
   - Pertahankan modul registri `cmdq_sec_drv` dan `gz_trusty_mod` di *second-stage module loading* (`port_618/modules.load.second_stage`) agar ketergantungan simbol driver display/camera tetap terpenuhi.
