# SPDX-License-Identifier: GPL-2.0
# MT6893 Infracfg helper library ported from MT6893 MTK BSP for android17-6.18.
# Source: xiaomi_mt6893 drivers/soc/mediatek/mtk-infracfg.c
#
# Built out-of-tree with droid-ddk (android17-6.18, aarch64).
# The shared canonical infracfg prototypes live in
# mediatek/include/linux/soc/mediatek/infracfg.h (added to the path via -I$(src)/include),
# so cross-file callers (scpsys-ext.c, etc.) resolve the exact signatures.
obj-m += infracfg.o
infracfg-y := infracfg.o
ccflags-y += -I$(srctree)/compat -I$(src)/include -Iinclude -I.