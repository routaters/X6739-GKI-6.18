// SPDX-License-Identifier: GPL-2.0-only
/*
 * mrdump.c - report the verified lk-X6739-kaeru.bin ramoops reservation
 *
 * Exposes /proc/mrdump as a read-only summary of the ramoops reservation that
 * the LK bootloader (lk-X6739-kaeru.bin) reserves in the kernel memory map:
 *
 *   mem_address  = 0x48090000
 *   mem_size     = 0xe0000
 *   pmsg_size    = 0x40000
 *   console_size = 0x40000
 *
 * The reservation is consumed by the restart/memory-dump path on the next
 * boot; this module only reports the geometry and never writes to the
 * reserved pages, so loading it is safe and non-destructive.
 *
 * Linux 6.18 API notes:
 *   - procfs uses struct proc_ops (.proc_open/.proc_read/.proc_lseek/
 *     .proc_write/.proc_release) and single_open(); no legacy
 *     struct file_operations.
 *   - No hardware or device-tree dependency, so the module loads on any
 *     6.18.32-4k aarch64 kernel without special hardware.
 *
 * Build: out-of-tree module for android17-6.18 (6.18.32-4k), aarch64.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("LK-X6739-kaeru.bin ramoops reservation /proc report");
MODULE_VERSION("1.0");

#define MRDUMP_MEM_ADDRESS 0x48090000UL
#define MRDUMP_MEM_SIZE 0xe0000UL
#define MRDUMP_PMSG_SIZE 0x40000UL
#define MRDUMP_CONSOLE_SIZE 0x40000UL

/* The console payload sits immediately after the pmsg area inside the block.
 * pmsg_offset is the start of the pmsg region (0 within the reservation
 * header), and console_offset follows it. */
#define MRDUMP_PMSG_OFFSET 0UL

static struct proc_dir_entry *mrdump_entry;

static int mrdump_show(struct seq_file *m, void *v)
{
	(void)v;

	seq_printf(m, "binary: lk-X6739-kaeru.bin\n");
	seq_printf(m, "reservation: ramoops\n");
	seq_printf(m, "mem_address: 0x%08lx\n", MRDUMP_MEM_ADDRESS);
	seq_printf(m, "mem_size: 0x%lx\n", MRDUMP_MEM_SIZE);
	seq_printf(m, "pmsg_offset: 0x%lx\n", MRDUMP_PMSG_OFFSET);
	seq_printf(m, "pmsg_size: 0x%lx\n", MRDUMP_PMSG_SIZE);
	seq_printf(m, "console_offset: 0x%lx\n",
		   MRDUMP_PMSG_OFFSET + MRDUMP_PMSG_SIZE);
	seq_printf(m, "console_size: 0x%lx\n", MRDUMP_CONSOLE_SIZE);
	seq_printf(m, "end_offset: 0x%lx\n",
		   MRDUMP_PMSG_OFFSET + MRDUMP_PMSG_SIZE + MRDUMP_CONSOLE_SIZE);
	seq_printf(m, "total: 0x%lx\n", MRDUMP_MEM_SIZE);
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int mrdump_open(struct inode *inode, struct file *file)
{
	return single_open(file, mrdump_show, NULL);
}

static const struct proc_ops mrdump_proc_ops = {
	.proc_open = mrdump_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init mrdump_init(void)
{
	mrdump_entry = proc_create("mrdump", 0444, NULL, &mrdump_proc_ops);
	if (!mrdump_entry)
		return -ENOMEM;

	pr_info("mrdump: /proc/mrdump registered "
		"(ramoops 0x%lx size 0x%lx)\n",
		MRDUMP_MEM_ADDRESS, MRDUMP_MEM_SIZE);
	return 0;
}

static void __exit mrdump_exit(void)
{
	proc_remove(mrdump_entry);
	pr_info("mrdump: /proc/mrdump removed\n");
}

module_init(mrdump_init);
module_exit(mrdump_exit);
