// SPDX-License-Identifier: GPL-2.0-only
# MT6893 (X6739) MT6397 RTC status helper (mt6359p-rtc) for android17-6.18 (aarch64).
#
# Builds rtc-mt6397.ko exposing its read-only /proc helper via struct proc_ops and
# single_open. Static, documented vendor values only: no MMIO is read or
# written at runtime and no vendor headers are used.
obj-m += rtc-mt6397.o
rtc-mt6397-y := rtc_mt6397.o
