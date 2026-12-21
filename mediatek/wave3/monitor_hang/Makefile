// SPDX-License-Identifier: GPL-2.0-only
# MT6893 (X6739) bounded heartbeat / hang monitor helper for android17-6.18
# (aarch64).
#
# Builds monitor_hang.ko exposing /proc/monitor_hang (read-only view plus a
# bounded "hb=<0|1>" toggle parsed with kstrtouint_from_user) via struct
# proc_ops and single_open.
obj-m += monitor_hang.o
