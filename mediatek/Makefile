# SPDX-License-Identifier: GPL-2.0
# Unified kbuild for MT6893 out-of-tree modules.
#
# This Makefile is included by the top-level kernel Makefile (arch/arm64/Makefile)
# to build the unified MT6893 module tree (mediatek/mediatek.c aggregator plus
# the real object modules). Built against the main kernel source tree (KDIR).

# Active unified targets:
#   x6739_stubs.o  (vendor stub core from port_618/stubs.c)
#   emi.o          (MemoryEmiCen module)
#   dramc.o        (DRAM module)
#   infracfg.o     (Infracfg helper, GPL)
#   bootprof.o     (/proc/bootprof early boot profiling helper, GPL)
#   nvmem_mtk-devinfo.o (/proc/mtk_devinfo EFUSE devinfo helper, GPL)
#   mtk-socinfo.o      (/proc/mtk_socinfo SoC metadata helper, GPL)
#   mtk_printk_ctrl.o  (/proc/mtk_printk_ctrl verbosity control, GPL)
#   log_store.o        (/proc/pl_lk LK ramoops reservation reporter, GPL)
#   mediatek.o     (aggregator init/exit)
#
# DEFERRED this pass: scpsys (builtin_platform_driver in-tree core + license-less
# helper) and dvfsrc (missing MT6893 BSP vendor headers). See PORT_NOTES.md.

obj-m += mediatek.o
obj-m += emi.o
obj-m += dramc.o
obj-m += infracfg.o
obj-m += bootprof.o
obj-m += nvmem_mtk-devinfo.o
obj-m += mtk-socinfo.o
obj-m += mtk_printk_ctrl.o
obj-m += log_store.o

# Compat headers (compat/linux/soc/mediatek/*.h, compat/memory/mediatek/*.h)
# and the shared infracfg prototypes (mediatek/include/linux/soc/mediatek/infracfg.h)
# are available through -I$(srctree)/compat and -I$(src)/include.
ccflags-y += -I$(srctree)/compat -I$(src)/include

# The staging step (build-x6739-618.yml) copies the compat/ tree next to the
# module so the uploaded mediatek artifact is self-contained inside droid-ddk.
