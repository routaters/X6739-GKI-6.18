// SPDX-License-Identifier: GPL-2.0-only
# MT6893 (X6739) AEE hang-detector status helper for android17-6.18
# (aarch64).
#
# Builds aee_hangdet.ko exposing /proc/aee_hangdet (read-only) via struct
# proc_ops and single_open. Static vendor configuration only: no MMIO is
# read or written at runtime.
obj-m += aee_hangdet.o
