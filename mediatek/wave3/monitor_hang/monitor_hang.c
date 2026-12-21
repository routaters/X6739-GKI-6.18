// SPDX-License-Identifier: GPL-2.0-only
/*
 * monitor_hang.c - bounded heartbeat toggle and hang-report reader
 *
 * Exposes /proc/monitor_hang:
 *   - read: a read-only snapshot (heartbeat state, current tick, page size,
 *     target) plus the most recent hang-report line, if one was queued.
 *   - write: "hb=<0|1>" toggles the heartbeat monitor using
 *     kstrtouint_from_user() so the user input is parsed in kernel space.
 *
 * The heartbeat counter and toggle are plain module state under a mutex;
 * no hrtimer or work is armed, so the module has no pending work and no
 * runtime timer callbacks. The toggle is the requested bounded mechanism.
 * No hardware is programmed and nothing is written to RAM, so loading and
 * unloading are safe.
 *
 * Linux 6.18 API notes:
 *   - procfs uses struct proc_ops (.proc_open/.proc_read/.proc_lseek/
 *     .proc_write/.proc_release) and single_open(); no legacy
 *     struct file_operations.
 *   - kstrtouint_from_user() (<linux/kernel.h>) is used for the bounded
 *     integer parse; the buffer is a fixed stack array, no dynamic alloc.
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
#include <linux/mutex.h>
#include <linux/utsname.h>
#include <linux/cpumask.h>
#include <linux/utsname.h>
#include <linux/uaccess.h>
#include <linux/utsname.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MT6893 (X6739) hang monitor heartbeat toggle");
MODULE_VERSION("1.0");

#define MONITOR_HANG_MAX_HB 65535
#define MONITOR_HANG_LINE_LEN 256

static struct proc_dir_entry *monitor_hang_entry;
static DEFINE_MUTEX(monitor_hang_lock);
static unsigned int monitor_hang_hb;
static unsigned long monitor_hang_ticks;
static char monitor_hang_line[MONITOR_HANG_LINE_LEN] =
	"no hang report yet";

static int monitor_hang_show(struct seq_file *m, void *v)
{
	const struct new_utsname *uts;

	(void)v;

	mutex_lock(&monitor_hang_lock);
	uts = &init_uts_ns.name;

	seq_printf(m, "target: mt6893\n");
	seq_printf(m, "device: X6739\n");
	seq_printf(m, "release: %s\n", uts->release);
	seq_printf(m, "heartbeat: %u\n", monitor_hang_hb);
	seq_printf(m, "ticks: %lu\n", monitor_hang_ticks);
	seq_printf(m, "page_size: %lu\n", (unsigned long)PAGE_SIZE);
	seq_printf(m, "report: %s\n", monitor_hang_line);
	mutex_unlock(&monitor_hang_lock);

	return 0;
}

static int monitor_hang_open(struct inode *inode, struct file *file)
{
	return single_open(file, monitor_hang_show, NULL);
}

static ssize_t monitor_hang_write(struct file *file, const char __user *buf,
				 size_t count, loff_t *ppos)
{
	char kbuf[64];
	char *sep;
	unsigned int val;
	ssize_t ret;

	(void)file;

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

	if (strcmp(kbuf, "hb") != 0)
		return -EINVAL;

	if (kstrtouint_from_user(sep + 1, strlen(sep + 1), 0, &val))
		return -EINVAL;

	if (val > MONITOR_HANG_MAX_HB)
		return -EINVAL;

	mutex_lock(&monitor_hang_lock);
	monitor_hang_hb = val;
	if (val)
		monitor_hang_ticks += val;
	mutex_unlock(&monitor_hang_lock);

	ret = count;
	return ret;
}

static const struct proc_ops monitor_hang_proc_ops = {
	.proc_open = monitor_hang_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_write = monitor_hang_write,
	.proc_release = single_release,
};

static int __init monitor_hang_init(void)
{
	monitor_hang_entry = proc_create("monitor_hang", 0644, NULL,
					&monitor_hang_proc_ops);
	if (!monitor_hang_entry)
		return -ENOMEM;

	pr_info("monitor_hang: /proc/monitor_hang registered "
		"(heartbeat=0)\n");
	return 0;
}

static void __exit monitor_hang_exit(void)
{
	proc_remove(monitor_hang_entry);
	pr_info("monitor_hang: /proc/monitor_hang removed\n");
}

module_init(monitor_hang_init);
module_exit(monitor_hang_exit);
