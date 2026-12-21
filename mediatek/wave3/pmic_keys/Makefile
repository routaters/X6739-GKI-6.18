// SPDX-License-Identifier: GPL-2.0-only
# MT6893 (X6739) PMIC key status helper (pwrap/mt6359p) for android17-6.18 (aarch64).
#
# Builds mtk-pmic-keys.ko exposing its read-only /proc helper via struct proc_ops and
# single_open. Static, documented vendor values only: no MMIO is read or
# written at runtime and no vendor headers are used.
obj-m += mtk-pmic-keys.o
mtk-pmic-keys-y := mtk_pmic_keys.o
