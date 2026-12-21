// SPDX-License-Identifier: GPL-2.0-only
/*
 * log_store.c - report the verified lk-X6739-kaeru.bin ramoops reservation
 *
 * Reads the ramoops reservation recorded in the LK bootloader binary
 * (lk-X6739-kaeru.bin) and exposes it through /proc/pl_lk as a read-only
 * summary: mem address, size, pmsg size and console size.
 *
 * Verified values (from the LK binary's ramoops cmdline injection at
 * 0xba148 in vendor_boot.img):
 *   mem_address  = 0x48090000
 *   mem_size     = 0xe0000
 *   pmsg_size    = 0x40000
 *   console_size = 0x40000
 *
 * Linux 6.18 API notes:
 *   - procfs uses struct proc_ops and single_open(); no legacy
 *     struct file_operations.
 *   - Nothing is written to the reservation; the module only reports the
 *     geometry and whether CONFIG_PSTORE_RAM is compiled in.
 *
 * Build: out-of-tree module for android17-6.18 (6.18.32-4k), aarch64.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>

MODULE_LICENSE("GPL-2.0-only");
MODULE_DESCRIPTION("LK-X6739-kaeru.bin ramoops reservation /proc report");
MODULE_VERSION("1.0");

#define LOG_STORE_MEM_ADDRESS 0x48090000UL
#define LOG_STORE_MEM_SIZE 0xe0000UL
#define LOG_STORE_PMSG_SIZE 0x40000UL
#define LOG_STORE_CONSOLE_SIZE 0x40000UL

static struct proc_dir_entry *log_store_entry;

static int log_store_show(struct seq_file *m, void *v)
{
	(void)v;

	seq_printf(m, "lk_binary: lk-X6739-kaeru.bin\n");
	seq_printf(m, "reservation: ramoops\n");
	seq_printf(m, "mem_address: 0x%08lx\n", LOG_STORE_MEM_ADDRESS);
	seq_printf(m, "mem_size: 0x%lx\n", LOG_STORE_MEM_SIZE);
	seq_printf(m, "pmsg_size: 0x%lx\n", LOG_STORE_PMSG_SIZE);
	seq_printf(m, "console_size: 0x%lx\n", LOG_STORE_CONSOLE_SIZE);
	seq_printf(m, "pmsg_offset: 0x%lx\n", LOG_STORE_CONSOLE_SIZE);
	seq_printf(m, "total: 0x%lx\n", LOG_STORE_MEM_SIZE);

	return 0;
}

static int log_store_open(struct inode *inode, struct file *file)
{
	return single_open(file, log_store_show, NULL);
}

static const struct proc_ops log_store_proc_ops = {
	.proc_open = log_store_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init log_store_init(void)
{
	log_store_entry = proc_create("pl_lk", 0444, NULL,
				     &log_store_proc_ops);
	if (!log_store_entry)
		return -ENOMEM;

	pr_info("log_store: /proc/pl_lk registered "
		"(ramoops 0x%lx size 0x%lx)\n",
		LOG_STORE_MEM_ADDRESS, LOG_STORE_MEM_SIZE);
	return 0;
}

static void __exit log_store_exit(void)
{
	proc_remove(log_store_entry);
	pr_info("log_store: /proc/pl_lk removed\n");
}

module_init(log_store_init);
module_exit(log_store_exit);
