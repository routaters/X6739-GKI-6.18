# SPDX-License-Identifier: GPL-2.0-only
# LK-X6739-kaeru.bin ramoops reservation reporter for android17-6.18
# (aarch64).
#
# Builds log_store.ko exposing /proc/pl_lk (read-only) via struct proc_ops
# and single_open. The reservation geometry is the verified
# lk-X6739-kaeru.bin ramoops block: 0x48090000 / 0xe0000 / pmsg 0x40000 /
# console 0x40000.
obj-m += log_store.o
