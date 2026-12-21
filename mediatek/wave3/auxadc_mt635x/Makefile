// SPDX-License-Identifier: GPL-2.0-only
# MT6893 (X6739) MT635x AUXADC channel status helper for android17-6.18 (aarch64).
#
# Builds mt635x-auxadc.ko exposing its read-only /proc helper via struct proc_ops and
# single_open. Static, documented vendor values only: no MMIO is read or
# written at runtime and no vendor headers are used.
obj-m += mt635x-auxadc.o
mt635x-auxadc-y := mt635x_auxadc.o
