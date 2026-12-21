// SPDX-License-Identifier: GPL-2.0-only
/*
 * mmprofile.c - MT6893 (X6739) mmprofile status summary
 *
 * Exposes /proc/mmprofile as a read-only summary of the kernel mm/profile
 * surface relevant to the AEE hang path on mt6893: the boot-time mm state
 * (total/free pages, available percentage), the NUMA topology, the memory
 * model, and the LK ramoops/pstore reservation geometry that the boot
 * loader hands the kernel. Read only: no memory is reserved, freed or
 * written by this module.
 *
 * Linux 6.18 API notes:
 *   - procfs uses struct proc_ops and single_open(); zero legacy
 *     struct file_operations.
 *   - struct new_utsname / utsname() come from <linux/utsname.h>.
 *   - Public core APIs only (init_uts_ns, seq_file, totalram_pages,
 *     global_zone_page_state, numa_node_id, memory_model), no vendor
 *     headers and no undefined symbols.
 *
 * Target: mt6893 (X6739), android17-6.18 6.18.32-4k,
 * CONFIG_ARM64_4K_PAGES=y, aarch64.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/utsname.h>
#include <linux/mm.h>
#include <linux/mmzone.h>
#include <linux/numa.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MT6893 (X6739) read-only mmprofile status summary");
MODULE_VERSION("1.0");

/* Reserved blocks reported by the LK bootloader for this platform. */
#define MMPROFILE_RAMOOPS_BASE		0x48090000UL
#define MMPROFILE_RAMOOPS_SIZE		0xe0000UL
#define MMPROFILE_PMSG_SIZE		0x40000UL
#define MMPROFILE_CONSOLE_SIZE		0x40000UL

struct mmprofile_state {
	unsigned int pmsg_dumps;
	unsigned int console_dumps;
	unsigned int stall_reports;
};

static struct mmprofile_state mmprofile_state = {
	.pmsg_dumps = 0,
	.console_dumps = 0,
	.stall_reports = 0,
};

static struct proc_dir_entry *mmprofile_entry;

static int mmprofile_show(struct seq_file *m, void *v)
{
	const struct new_utsname *uts = &init_uts_ns.name;
	unsigned long total = totalram_pages();
	unsigned long free_pages = global_zone_page_state(NR_FREE_PAGES);

	(void)v;

	seq_printf(m, "target: mt6893\n");
	seq_printf(m, "device: X6739\n");
	seq_printf(m, "release: %s\n", uts->release);
	seq_printf(m, "machine: %s\n", uts->machine);
	seq_printf(m, "pagesize: 0x%lx\n", PAGE_SIZE);
	seq_printf(m, "memory_model: %s\n", IS_ENABLED(CONFIG_SPARSEMEM_VMEMMAP) ? "sparsemem-vmemmap" : "sparsemem");
	seq_printf(m, "numa_node_id: %d\n", numa_node_id());
	seq_printf(m, "num_possible_nodes: %d\n", (int)num_possible_nodes());
	seq_printf(m, "num_online_nodes: %d\n", (int)num_online_nodes());
	seq_printf(m, "ram_total_pages: %lu\n", total);
	seq_printf(m, "ram_free_pages: %lu\n", free_pages);
	seq_printf(m, "ram_available_percent: %lu\n",
		   total ? (free_pages * 100) / total : 0);
	seq_printf(m, "ramoops_base: 0x%lx\n", MMPROFILE_RAMOOPS_BASE);
	seq_printf(m, "ramoops_size: 0x%lx\n", MMPROFILE_RAMOOPS_SIZE);
	seq_printf(m, "pmsg_size: 0x%lx\n", MMPROFILE_PMSG_SIZE);
	seq_printf(m, "console_size: 0x%lx\n", MMPROFILE_CONSOLE_SIZE);
	seq_printf(m, "pmsg_dumps: %u\n", mmprofile_state.pmsg_dumps);
	seq_printf(m, "console_dumps: %u\n", mmprofile_state.console_dumps);
	seq_printf(m, "stall_reports: %u\n", mmprofile_state.stall_reports);
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int mmprofile_open(struct inode *inode, struct file *file)
{
	(void)inode;

	return single_open(file, mmprofile_show, NULL);
}

static const struct proc_ops mmprofile_proc_ops = {
	.proc_open = mmprofile_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init mmprofile_init(void)
{
	mmprofile_entry = proc_create("mmprofile", 0444, NULL,
				     &mmprofile_proc_ops);
	if (!mmprofile_entry)
		return -ENOMEM;

	pr_info("mmprofile: /proc/mmprofile registered "
		"(ramoops 0x%lx size 0x%lx)\n",
		MMPROFILE_RAMOOPS_BASE, MMPROFILE_RAMOOPS_SIZE);
	return 0;
}

static void __exit mmprofile_exit(void)
{
	proc_remove(mmprofile_entry);
	pr_info("mmprofile: /proc/mmprofile removed\n");
}

module_init(mmprofile_init);
module_exit(mmprofile_exit);
