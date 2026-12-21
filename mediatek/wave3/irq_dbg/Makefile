// SPDX-License-Identifier: GPL-2.0-only
# SPDX-License-Identifier: GPL-2.0-only
# MT6893 (X6739) read-only IRQ diagnostic helper for android17-6.18 (aarch64).
#
# Builds irq-dbg.ko exposing /proc/mtk_irq_dbg (read-only) via struct proc_ops
# and single_open. The module name is irq-dbg, so the object rule is
# irq-dbg-y := irq_dbg.o (source stem differs from the module name).
obj-m += irq-dbg.o
irq-dbg-y := irq_dbg.o
