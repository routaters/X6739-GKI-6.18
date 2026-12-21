// SPDX-License-Identifier: GPL-2.0
/*
 * bootprof.c - early boot profiling / platform helper for MT6893 (X6739).
 *
 * Exposes /proc/bootprof, a tiny read/write interface used by early boot
 * tooling to record and read back a monotonic boot phase marker and the
 * platform identification string.
 *
 * Linux 6.18 API notes:
 *   - procfs uses struct proc_ops (not the legacy struct file_operations);
 *     .proc_read / .proc_write are the proc_ops members.
 *   - The module exports no symbols and registers no platform driver, so it
 *     has no undefined-symbol dependencies beyond the core procfs/kernel APIs.
 *
 * Build: out-of-tree module for android17-6.18 (6.18.32-4k), aarch64.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/jiffies.h>
#include <linux/atomic.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MT6893 early boot profiling / platform helper");
MODULE_VERSION("1.0");

#define BOOTPROF_MAX_VALUE 65535
#define BOOTPROF_PLATFORM_LEN 64

static proc_dir_entry *bootprof_entry;
static atomic_t bootprof_phase = ATOMIC_INIT(0);
static char bootprof_platform[BOOTPROF_PLATFORM_LEN] = "mt6893-x6739";

static int bootprof_show(struct seq_file *m, void *v)
{
	int phase = atomic_read(&bootprof_phase);

	seq_printf(m, "phase=%d\n", phase);
	seq_printf(m, "platform=%s\n", bootprof_platform);
	seq_printf(m, "jiffies=%lu\n", jiffies);

	return 0;
}

static int bootprof_open(struct inode *inode, struct file *file)
{
	return single_open(file, bootprof_show, NULL);
}

static ssize_t bootprof_write(struct file *file, const char __user *buf,
			      size_t count, loff_t *ppos)
{
	char kbuf[64];
	char *sep;
	long val;
	ssize_t ret;

	if (*ppos != 0)
		return -EINVAL;

	if (count >= sizeof(kbuf))
		count = sizeof(kbuf) - 1;

	if (copy_from_user(kbuf, buf, count))
		return -EFAULT;

	kbuf[count] = '\0';
	sep = strchr(kbuf, '=');
	if (!sep)
		return -EINVAL;
	*sep = '\0';

	if (strcmp(kbuf, "phase") == 0) {
		val = simple_strtol(sep + 1, NULL, 0);
		if (val < 0 || val > BOOTPROF_MAX_VALUE)
			return -EINVAL;
		atomic_set(&bootprof_phase, (int)val);
		ret = count;
	} else if (strcmp(kbuf, "platform") == 0) {
		strscpy(bootprof_platform, sep + 1, sizeof(bootprof_platform));
		ret = count;
	} else {
		return -EINVAL;
	}

	return ret;
}

static const struct proc_ops bootprof_proc_ops = {
	.proc_open = bootprof_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_write = bootprof_write,
	.proc_release = single_release,
};

static int __init bootprof_init(void)
{
	int ret;

	bootprof_entry = proc_create("bootprof", 0644, NULL,
				    &bootprof_proc_ops);
	if (!bootprof_entry)
		return -ENOMEM;

	pr_info("bootprof: /proc/bootprof registered (platform=%s)\n",
		bootprof_platform);
	return 0;
}

static void __exit bootprof_exit(void)
{
	proc_remove(bootprof_entry);
	pr_info("bootprof: /proc/bootprof removed\n");
}

module_init(bootprof_init);
module_exit(bootprof_exit);