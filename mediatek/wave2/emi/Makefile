# SPDX-License-Identifier: GPL-2.0
# MT6893 EMI CEN controller ported from MT6893 MTK BSP for android17-6.18.
# Source: xiaomi_mt6893 drivers/memory/mediatek/emicen.c
#
# Compat headers (compat/memory/mediatek/emi.h) are exposed through
# -I$(srctree)/compat and the module-local include/ via -I$(src)/include.
obj-m += emi.o
emi-y := emi.o
ccflags-y += -I$(srctree)/compat -I$(src)/include -Iinclude -I.