// SPDX-License-Identifier: GPL-2.0-only
/*
 * aee_aed.c - read-only AEE / AED status summary for MT6893 (X6739)
 *
 * Exposes /proc/aed as a read-only diagnostic snapshot. The report is built
 * from compile-time constants (the AEE/AED subsystem identification strings
 * and the buffer/status layout this port targets) plus live kernel state read
 * from public APIs: the kernel release, page size, number of online CPUs and
 * the current low-res timer. No hardware register is written or read, so the
 * module loads and serves on any machine without special hardware.
 *
 * Linux 6.18 API notes:
 *   - procfs uses struct proc_ops (.proc_open/.proc_read/.proc_lseek/
 *     .proc_write/.proc_release) and single_open(); no legacy
 *     struct file_operations on procfs.
 *   - The module exports no symbols, so it has no undefined-symbol
 *     dependencies beyond core procfs/kernel APIs.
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
#include <linux/sizes.h>
#include <linux/utsname.h>
#include <linux/jiffies.h>
#include <linux/utsname.h>
#include <linux/cpumask.h>
#include <linux/utsname.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MT6893 (X6739) read-only AEE/AED status summary");
MODULE_VERSION("1.0");

#define AED_BUF_LEN 512

/* AEE/AED subsystem identifiers as reported by the MT6893 bootloader. */
#define AED_ENGINE_NAME "aee_aed"
#define AED_ENGINE_VER "1.0"
#define AED_HEAP_SIZE SZ_64K

static struct proc_dir_entry *aed_entry;
static char aed_engine[AED_BUF_LEN] = AED_ENGINE_NAME;

static int aed_show(struct seq_file *m, void *v)
{
	const struct new_utsname *uts;
	char buf[AED_BUF_LEN];

	(void)v;

	uts = &init_uts_ns.name;

	scnprintf(buf, sizeof(buf),
			"engine: %s\n"
			"version: %s\n"
			"target: mt6893\n"
			"device: X6739\n",
			aed_engine, AED_ENGINE_VER);
	seq_printf(m, "%s", buf);

	scnprintf(buf, sizeof(buf),
			"release: %s\n"
			"version: %s\n"
			"machine: %s\n"
			"page_size: %lu\n"
			"cpus_online: %u\n"
			"low_res_ticks: %lu\n",
			uts->release, uts->version, uts->machine,
			(unsigned long)PAGE_SIZE,
			(unsigned int)num_online_cpus(),
			jiffies);
	seq_printf(m, "%s", buf);

	seq_printf(m, "heap_size: 0x%lx\n", (unsigned long)AED_HEAP_SIZE);
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int aed_open(struct inode *inode, struct file *file)
{
	return single_open(file, aed_show, NULL);
}

static const struct proc_ops aed_proc_ops = {
	.proc_open = aed_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init aed_init(void)
{
	aed_entry = proc_create("aed", 0444, NULL, &aed_proc_ops);
	if (!aed_entry)
		return -ENOMEM;

	pr_info("aee_aed: /proc/aed registered (target=%s)\n", aed_engine);
	return 0;
}

static void __exit aed_exit(void)
{
	proc_remove(aed_entry);
	pr_info("aee_aed: /proc/aed removed\n");
}

module_init(aed_init);
module_exit(aed_exit);
