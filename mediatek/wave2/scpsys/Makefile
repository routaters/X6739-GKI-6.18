# SPDX-License-Identifier: GPL-2.0
# MT6893 SCPSYS ported from MT6893 MTK BSP for android17-6.18.
# Source: xiaomi_mt6893 drivers/soc/mediatek/mtk-scpsys.c (+ scpsys-ext.c)
#
# DEFERRED THIS PASS (see PORT_NOTES.md):
#   mtk-scpsys.c calls builtin_platform_driver(), so it is a built-in in-tree
#   core, NOT an out-of-tree module. scpsys-ext.c is a helper with no initcall
#   and no MODULE_LICENSE (library-only). Neither is a valid standalone
#   out-of-tree module object, so scpsys is excluded from obj-m until it is
#   rebuilt in-tree with the vendor BSP. Files are kept untouched on disk.
#
# Compat headers (compat/linux/soc/mediatek/scpsys*.h) are exposed through
# -I$(srctree)/compat for the eventual in-tree / module build.
# -I$(srctree)/compat -I$(src)/include -I../infracfg
ccflags-y += -I$(srctree)/compat -I$(src)/include -I../infracfg -I.