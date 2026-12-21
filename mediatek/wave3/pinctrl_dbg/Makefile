// SPDX-License-Identifier: GPL-2.0-only
# MT6893 (X6739) pinctrl debug summary for android17-6.18 (aarch64).
#
# Builds pinctrl-mtk-common-v2_debug.ko exposing /proc/mtk_pinctrl_dbg
# (read-only) via struct proc_ops and single_open. References
# pinctrl@10005000 for DT parity; never pokes pinctrl registers.
obj-m += pinctrl-mtk-common-v2_debug.o
pinctrl-mtk-common-v2_debug-y := pinctrl_mtk_common_v2_debug.o
