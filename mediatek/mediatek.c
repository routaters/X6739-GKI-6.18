// SPDX-License-Identifier: GPL-2.0
/*
 * mediatek.c - aggregator module init/exit entry point for the unified
 * MT6893 mediatek tree built under droid-ddk (android17-6.18, aarch64).
 *
 * The feicong/android-kernel-build-action@v2 runner requires a
 * <module-name>/<module-name>.c file (here mediatek/mediatek.c) so the
 * out-of-tree build performs real compilation and modpost over the shared
 * kbuild list. The actual objects come from mediatek/Kbuild + mediatek/Makefile.
 */

#include <linux/module.h>
#include <linux/kernel.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Unified MT6893 mediatek module aggregator");
MODULE_AUTHOR("routaters");

static int __init mediatek_init(void)
{
	pr_info("x6739 unified mediatek module tree loaded\n");
	return 0;
}

static void __exit mediatek_exit(void)
{
	pr_info("x6739 unified mediatek module tree unloaded\n");
}

module_init(mediatek_init);
module_exit(mediatek_exit);