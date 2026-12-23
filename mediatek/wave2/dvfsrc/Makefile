# SPDX-License-Identifier: GPL-2.0
# MT6893 DVFSRC driver + opp tables, ported from MT6893 MTK BSP (6.6) for android17-6.18.
# Source: xiaomi_mt6893 drivers/devfreq/helio-dvfsrc-v3/helio-dvfsrc-mt6893.c
#         drivers/devfreq/helio-dvfsrc-v3/helio-dvfsrc-opp-mt6893.c
# Real upstream v3 driver (not a stub): ip-v2, opp, qos, smc-control, regs.
#
# Compat headers (compat/memory/mediatek/dramc.h, compat/mt-plat/mtk_devinfo.h)
# are staged next to this module by CI and exposed through -Icompat.
obj-m += mtk-dvfsrc.o
mtk-dvfsrc-y := helio-dvfsrc-mt6893.o helio-dvfsrc-opp-mt6893.o helio-dvfsrc-ip-v2.o helio-dvfsrc-opp.o helio-dvfsrc-qos.o helio-dvfsrc-smc-control.o
ccflags-y += -I$(srctree)/compat -I. -Iinclude