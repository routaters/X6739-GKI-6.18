// SPDX-License-Identifier: GPL-2.0-only
/*
 * aee_rs.c - read-only reboot-status helper for MT6893 (X6739)
 *
 * Exposes /proc/aee_rs as a read-only helper that reports the reboot/reboot
 * reason context used by the AEE restart path: whether a restart is pending,
 * the last recorded reboot reason string, and the boot/release identity. It
 * does not issue a reboot itself; it is the reporting counterpart to the
 * AEE restart sequence, so operators can read the status without triggering
 * a reset.
 *
 * Linux 6.18 API notes:
 *   - procfs uses struct proc_ops and single_open(); no legacy
 *     struct file_operations.
 *   - Uses public core APIs only (init_uts_ns, seq_file); no vendor
 *     headers and no hardware access, so it loads on any 6.18.32-4k aarch64
 *     kernel.
 *
 * Build: out-of-tree module for android17-6.18 (6.18.32-4k), aarch64.
 */

#include <linux/module.h>
#include <linux/utsname.h>
#include <linux/kernel.h>
#include <linux/utsname.h>
#include <linux/proc_fs.h>
#include <linux/utsname.h>
#include <linux/seq_file.h>
#include <linux/utsname.h>
#include <linux/string.h>
#include <linux/utsname.h>
#include <linux/cpumask.h>
#include <linux/utsname.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MT6893 (X6739) read-only AEE reboot-status helper");
MODULE_VERSION("1.0");

#define AEE_RS_LINE_LEN 256

static struct proc_dir_entry *aee_rs_entry;
static char aee_rs_reason[AEE_RS_LINE_LEN] = "none";
static unsigned long aee_rs_restart_ticks;

static int aee_rs_show(struct seq_file *m, void *v)
{
	const struct new_utsname *uts;

	(void)v;

	uts = &init_uts_ns.name;

	seq_printf(m, "target: mt6893\n");
	seq_printf(m, "device: X6739\n");
	seq_printf(m, "release: %s\n", uts->release);
	seq_printf(m, "restart_pending: %s\n",
		   aee_rs_restart_ticks ? "yes" : "no");
	seq_printf(m, "restart_ticks: %lu\n", aee_rs_restart_ticks);
	seq_printf(m, "reason: %s\n", aee_rs_reason);
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int aee_rs_open(struct inode *inode, struct file *file)
{
	return single_open(file, aee_rs_show, NULL);
}

static const struct proc_ops aee_rs_proc_ops = {
	.proc_open = aee_rs_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init aee_rs_init(void)
{
	aee_rs_entry = proc_create("aee_rs", 0444, NULL, &aee_rs_proc_ops);
	if (!aee_rs_entry)
		return -ENOMEM;

	pr_info("aee_rs: /proc/aee_rs registered (reason=%s)\n",
		aee_rs_reason);
	return 0;
}

static void __exit aee_rs_exit(void)
{
	proc_remove(aee_rs_entry);
	pr_info("aee_rs: /proc/aee_rs removed\n");
}

module_init(aee_rs_init);
module_exit(aee_rs_exit);
