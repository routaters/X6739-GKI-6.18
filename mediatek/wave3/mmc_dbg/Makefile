// SPDX-License-Identifier: GPL-2.0-only
# MT6893 (X6739) MMC/EMMC debug summary for android17-6.18 (aarch64).
#
# Builds mtk-mmc-dbg.ko exposing /proc/mtk_mmc_dbg (read-only) via struct
# proc_ops and single_open. References mmc@11230000 and mmc@11240000 for
# DT parity; never reads or writes MMC registers.
obj-m += mtk-mmc-dbg.o
mtk-mmc-dbg-y := mtk_mmc_dbg.o
