# SPDX-License-Identifier: GPL-2.0
# MT6893 (X6739) read-only EFUSE devinfo /proc helper for android17-6.18.
#
# Builds nvmem_mtk-devinfo.ko exposing /proc/mtk_devinfo via struct proc_ops
# and single_open. No MMIO is touched at runtime; the EFUSE geometry is
# reported from the module's static resource table and the device tree is
# read through of_find_node_by_path().
obj-m += nvmem_mtk-devinfo.o
nvmem_mtk-devinfo-y := nvmem_mtk_devinfo.o
