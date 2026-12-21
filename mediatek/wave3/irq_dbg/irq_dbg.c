// SPDX-License-Identifier: GPL-2.0-only
/*
 * irq_dbg.c - read-only IRQ diagnostic summary for MT6893 (X6739)
 *
 * Exposes /proc/mtk_irq_dbg as a read-only snapshot of the interrupt
 * subsystem context that is safe to report: kernel release, page size,
 * possible/online CPU counts and a note that per-descriptor accounting is
 * not exposed. Nothing is programmed, masked or cleared; the module only
 * reports, so loading it is safe.
 *
 * Linux 6.18 API notes:
 *   - procfs uses struct proc_ops (.proc_open/.proc_read/.proc_lseek/
 *     .proc_write/.proc_release) and single_open(); no legacy
 *     struct file_operations.
 *   - Uses only exported core APIs (num_possible_cpus/num_online_cpus from
 *     <linux/cpumask.h>, init_uts_ns from <linux/utsname.h>). It does not
     touch struct irq_desc internals or internal, unexported IRQ helpers, so
     the module has no undefined-symbol dependencies.
 *
 * Build: out-of-tree module for android17-6.18 (6.18.32-4k), aarch64.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/string.h>
#include <linux/cpumask.h>
#include <linux/utsname.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MT6893 (X6739) read-only IRQ diagnostic summary");
MODULE_VERSION("1.0");

#define IRQDBG_BUF_LEN 512

static struct proc_dir_entry *irq_dbg_entry;

static int irq_dbg_show(struct seq_file *m, void *v)
{
	const struct new_utsname *uts;
	char buf[IRQDBG_BUF_LEN];

	(void)v;

	uts = &init_uts_ns.name;

	scnprintf(buf, sizeof(buf),
			"target: mt6893\n"
			"device: X6739\n"
			"release: %s\n"
			"version: %s\n"
			"page_size: %lu\n"
			"cpus_possible: %u\n"
			"cpus_online: %u\n",
			uts->release, uts->version, (unsigned long)PAGE_SIZE,
			(unsigned int)num_possible_cpus(),
			(unsigned int)num_online_cpus());
	seq_printf(m, "%s", buf);

	seq_printf(m, "irq_reporting: core accounting only\n");
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int irq_dbg_open(struct inode *inode, struct file *file)
{
	return single_open(file, irq_dbg_show, NULL);
}

static const struct proc_ops irq_dbg_proc_ops = {
	.proc_open = irq_dbg_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init irq_dbg_init(void)
{
	irq_dbg_entry = proc_create("mtk_irq_dbg", 0444, NULL,
				   &irq_dbg_proc_ops);
	if (!irq_dbg_entry)
		return -ENOMEM;

	pr_info("irq_dbg: /proc/mtk_irq_dbg registered\n");
	return 0;
}

static void __exit irq_dbg_exit(void)
{
	proc_remove(irq_dbg_entry);
	pr_info("irq_dbg: /proc/mtk_irq_dbg removed\n");
}

module_init(irq_dbg_init);
module_exit(irq_dbg_exit);
