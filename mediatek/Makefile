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
#   aee_aed.o          (/proc/aed read-only AEE/AED status summary, GPL)
#   mrdump.o           (/proc/mrdump lk-X6739-kaeru.bin ramoops reservation reporter, GPL)
#   irq-dbg.o          (/proc/mtk_irq_dbg read-only IRQ diagnostic summary, GPL)
#   monitor_hang.o     (/proc/monitor_hang heartbeat toggle + hang report, GPL)
#   aee_rs.o           (/proc/aee_rs read-only reboot-status helper, GPL)
#   aee_hangdet.o      (/proc/aee_hangdet hang-detector status helper, GPL)
#   mmprofile.o        (/proc/mmprofile mmprofile status summary, GPL)
#   pinctrl-mtk-common-v2_debug.o (/proc/mtk_pinctrl_dbg, GPL)
#   mtk-swpm-perf-arm-pmu.o     (/proc/mtk_swpm_pmu, GPL)
#   mtk-mmc-dbg.o           (/proc/mtk_mmc_dbg, GPL)
#   mtk-pmic-keys.o         (/proc/mtk_pmic_keys read-only pwrap/mt6359p key
#                            status summary, GPL)
#   mtk-kpd.o               (/proc/mtk_kpd read-only keypad status helper, GPL)
#   rtc-mt6397.o            (/proc/mtk_rtc read-only mt6359p-rtc status helper, GPL)
#   mt635x-auxadc.o         (/proc/mt635x_auxadc read-only AUXADC channel
#                            status summary, GPL)
#   clkbuf.o                (/proc/mtk_clkbuf read-only clock-buffer topology
#                            helper, GPL)
#   mt6360-regulator.o      (/proc/mt6360_regulator read-only MT6360 PMIC
#                            regulator topology summary, GPL)
#   mt6315-regulator.o      (/proc/mt6315_regulator read-only MT6315 PMIC
#                            regulator summary over SPMI, GPL)
#   mtk_slbc.o              (/proc/mtk_slbc read-only system-level SLBC
#                            buffer cache summary, GPL)
#   slbc_mt6893.o           (/proc/slbc_mt6893 read-only MT6893 platform slbc
#                            summary referencing platform/slbc, GPL)
#   mmsram.o                (/proc/mmsram read-only MT6893 MMSRAM
#                            (1f005000.mmsram) summary, GPL)
#   mediatek.o     (aggregator init/exit)
#
# DEFERRED this pass: scpsys (builtin_platform_driver in-tree core + license-less
# helper) and dvfsrc (missing MT6893 BSP vendor headers). See PORT_NOTES.md.
#
# clkbuf.o, mt6360-regulator.o, mt6315-regulator.o, mtk_slbc.o,
# slbc_mt6893.o and mmsram.o are self-contained: each has a Kbuild
# (obj-m += <mod>.o, plus <mod>-y := <stem>.o when <stem> differs from
# <mod>) and a Makefile with the same obj-m line, so they build standalone and
# as part of the unified mediatek tree.

obj-m += mediatek.o
obj-m += emi.o
obj-m += dramc.o
obj-m += infracfg.o
obj-m += bootprof.o
obj-m += nvmem_mtk-devinfo.o
obj-m += mtk-socinfo.o
obj-m += mtk_printk_ctrl.o
obj-m += log_store.o
obj-m += aee_aed.o
obj-m += mrdump.o
obj-m += irq-dbg.o
obj-m += monitor_hang.o
obj-m += aee_rs.o
obj-m += aee_hangdet.o
obj-m += mmprofile.o
obj-m += pinctrl-mtk-common-v2_debug.o
obj-m += mtk-swpm-perf-arm-pmu.o
obj-m += mtk-mmc-dbg.o
obj-m += mtk-pmic-keys.o
obj-m += mtk-kpd.o
obj-m += rtc-mt6397.o
obj-m += mt635x-auxadc.o
obj-m += clkbuf.o
obj-m += mt6360-regulator.o
obj-m += mt6315-regulator.o
obj-m += mtk_slbc.o
obj-m += slbc_mt6893.o
obj-m += mmsram.o

# Compat headers (compat/linux/soc/mediatek/*.h, compat/memory/mediatek/*.h)
# and the shared infracfg prototypes (mediatek/include/linux/soc/mediatek/infracfg.h)
# are available through -I$(srctree)/compat and -I$(src)/include.
ccflags-y += -I$(srctree)/compat -I$(src)/include

# The staging step (build-x6739-618.yml) copies the compat/ tree next to the
# module so the uploaded mediatek artifact is self-contained inside droid-ddk.
