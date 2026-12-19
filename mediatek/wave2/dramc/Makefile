# SPDX-License-Identifier: GPL-2.0
# MT6893 DRAM controller ported from MT6893 MTK BSP for android17-6.18.
# Source: xiaomi_mt6893 drivers/memory/mediatek/dramc.c
#
# Compat headers (compat/memory/mediatek/dramc.h) are exposed through
# -I$(srctree)/compat and the module-local include/ via -I$(src)/include.
obj-m += dramc.o
dramc-y := dramc.o
ccflags-y += -I$(srctree)/compat -I$(src)/include -Iinclude -I.