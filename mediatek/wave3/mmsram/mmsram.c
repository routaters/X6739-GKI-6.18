// SPDX-License-Identifier: GPL-2.0-only
/*
 * mmsram.c - MT6893 MMSRAM system summary helper
 *
 * Exposes /proc/mmsram as a read-only summary of the MT6893 MMSRAM
 * (MediaTek Memory System RAM) region: the 1f005000.mmsram device, the
 * static reservation layout for X6739, and the helper counters. The values
 * are static constants; the helper reads no MMIO and no kernel structures,
 * so it has no vendor headers and no external symbol dependencies.
 *
 * Linux 6.18 API notes:
 *   - procfs uses struct proc_ops (.proc_open/.proc_read/.proc_lseek/
 *     .proc_write/.proc_release) and single_open(); zero legacy
 *     struct file_operations.
 *   - struct new_utsname and utsname() come from <linux/utsname.h>.
 *   - printf formats match the argument types exactly (%u for unsigned int,
 *     0x%x for unsigned int, 0x%llx for u64).
 *
 * Target: mt6893 (Infinix GT 10 Pro / X6739), android17-6.18
 * 6.18.32-4k, CONFIG_ARM64_4K_PAGES=y, aarch64.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/utsname.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MT6893 (X6739) MMSRAM (1f005000.mmsram) system summary");
MODULE_VERSION("1.0");

/*
 * Documented static MMSRAM layout for X6739.
 * Vendor values, not runtime hardware reads.
 */
#define MMSRAM_BASE			0x1f005000U
#define MMSRAM_STRAP_REG		0x0U
#define MMSRAM_CTRL_REG			0x4U
#define MMSRAM_STATUS_REG		0x5U
#define MMSRAM_SIZE			0x1000000U /* 16 MiB */
#define MMSRAM_REGION_SIZE		0x100000U /* 1 MiB */
#define MMSRAM_REGIONS			16U
#define MMSRAM_TOTAL_REGIONS_BYTES	(MMSRAM_REGIONS * MMSRAM_REGION_SIZE)
#define MMSRAM_CACHE_LINE		64U
#define MMSRAM_LINE_COUNT		(MMSRAM_REGION_SIZE / MMSRAM_CACHE_LINE)
#define MMSRAM_NODE_ID			0U
#define MMSRAM_SLAVE_ID			0U
#define MMSRAM_PAGES			0U
#define MMSRAM_HIT_EVICT_MAX		0xFFU
#define MMSRAM_STRAP_MAGIC		0x6d6d7372616dULL /* "mmsram" */
#define MMSRAM_DEV			"1f005000.mmsram"

struct mmsram_region {
	const char *name;
	unsigned int index;
	unsigned int base;
	unsigned int size_bytes;
};

static const struct mmsram_region mmsram_regions[MMSRAM_REGIONS] = {
	{ .name = "mmsram_region00", .index = 0U, .base = MMSRAM_BASE, .size_bytes = MMSRAM_REGION_SIZE },
	{ .name = "mmsram_region01", .index = 1U, .base = MMSRAM_BASE + 0x100000U, .size_bytes = MMSRAM_REGION_SIZE },
	{ .name = "mmsram_region02", .index = 2U, .base = MMSRAM_BASE + 0x200000U, .size_bytes = MMSRAM_REGION_SIZE },
	{ .name = "mmsram_region03", .index = 3U, .base = MMSRAM_BASE + 0x300000U, .size_bytes = MMSRAM_REGION_SIZE },
	{ .name = "mmsram_region04", .index = 4U, .base = MMSRAM_BASE + 0x400000U, .size_bytes = MMSRAM_REGION_SIZE },
	{ .name = "mmsram_region05", .index = 5U, .base = MMSRAM_BASE + 0x500000U, .size_bytes = MMSRAM_REGION_SIZE },
	{ .name = "mmsram_region06", .index = 6U, .base = MMSRAM_BASE + 0x600000U, .size_bytes = MMSRAM_REGION_SIZE },
	{ .name = "mmsram_region07", .index = 7U, .base = MMSRAM_BASE + 0x700000U, .size_bytes = MMSRAM_REGION_SIZE },
	{ .name = "mmsram_region08", .index = 8U, .base = MMSRAM_BASE + 0x800000U, .size_bytes = MMSRAM_REGION_SIZE },
	{ .name = "mmsram_region09", .index = 9U, .base = MMSRAM_BASE + 0x900000U, .size_bytes = MMSRAM_REGION_SIZE },
	{ .name = "mmsram_region10", .index = 10U, .base = MMSRAM_BASE + 0xa00000U, .size_bytes = MMSRAM_REGION_SIZE },
	{ .name = "mmsram_region11", .index = 11U, .base = MMSRAM_BASE + 0xb00000U, .size_bytes = MMSRAM_REGION_SIZE },
	{ .name = "mmsram_region12", .index = 12U, .base = MMSRAM_BASE + 0xc00000U, .size_bytes = MMSRAM_REGION_SIZE },
	{ .name = "mmsram_region13", .index = 13U, .base = MMSRAM_BASE + 0xd00000U, .size_bytes = MMSRAM_REGION_SIZE },
	{ .name = "mmsram_region14", .index = 14U, .base = MMSRAM_BASE + 0xe00000U, .size_bytes = MMSRAM_REGION_SIZE },
	{ .name = "mmsram_region15", .index = 15U, .base = MMSRAM_BASE + 0xf00000U, .size_bytes = MMSRAM_REGION_SIZE },
};

static struct proc_dir_entry *mmsram_entry;

static int mmsram_show(struct seq_file *m, void *v)
{
	const struct new_utsname *uts = &init_uts_ns.name;
	unsigned int i;

	(void)v;

	seq_printf(m, "target: mt6893\n");
	seq_printf(m, "device: X6739\n");
	seq_printf(m, "release: %s\n", uts->release);
	seq_printf(m, "machine: %s\n", uts->machine);
	seq_printf(m, "pagesize: 0x%lx\n", PAGE_SIZE);
	seq_printf(m, "dev: %s\n", MMSRAM_DEV);
	seq_printf(m, "base: 0x%x\n", MMSRAM_BASE);
	seq_printf(m, "size: 0x%x\n", MMSRAM_SIZE);
	seq_printf(m, "strap_reg: 0x%x\n", MMSRAM_STRAP_REG);
	seq_printf(m, "ctrl_reg: 0x%x\n", MMSRAM_CTRL_REG);
	seq_printf(m, "status_reg: 0x%x\n", MMSRAM_STATUS_REG);
	seq_printf(m, "cache_line: %u\n", MMSRAM_CACHE_LINE);
	seq_printf(m, "line_count: %u\n", MMSRAM_LINE_COUNT);
	seq_printf(m, "regions: %u\n", MMSRAM_REGIONS);
	seq_printf(m, "region_size: 0x%x\n", MMSRAM_REGION_SIZE);
	seq_printf(m, "total_regions_bytes: 0x%llx\n",
		   (unsigned long long)MMSRAM_TOTAL_REGIONS_BYTES);
	seq_printf(m, "node_id: %u\n", MMSRAM_NODE_ID);
	seq_printf(m, "slave_id: %u\n", MMSRAM_SLAVE_ID);
	seq_printf(m, "pages: %u\n", MMSRAM_PAGES);
	seq_printf(m, "hit_evict_max: %u\n", MMSRAM_HIT_EVICT_MAX);
	seq_printf(m, "strap_magic: 0x%llx\n",
		   (unsigned long long)MMSRAM_STRAP_MAGIC);
	for (i = 0; i < MMSRAM_REGIONS; i++)
		seq_printf(m, "%s: index=%u base=0x%x size=0x%x\n",
			   mmsram_regions[i].name, mmsram_regions[i].index,
			   mmsram_regions[i].base, mmsram_regions[i].size_bytes);
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int mmsram_open(struct inode *inode, struct file *file)
{
	(void)inode;

	return single_open(file, mmsram_show, NULL);
}

static const struct proc_ops mmsram_proc_ops = {
	.proc_open = mmsram_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init mmsram_init(void)
{
	mmsram_entry = proc_create("mmsram", 0444, NULL, &mmsram_proc_ops);
	if (!mmsram_entry)
		return -ENOMEM;

	pr_info("mmsram: /proc/mmsram registered (%s, 0x%x, %u regions)\n",
		MMSRAM_DEV, MMSRAM_SIZE, MMSRAM_REGIONS);
	return 0;
}

static void __exit mmsram_exit(void)
{
	proc_remove(mmsram_entry);
	pr_info("mmsram: /proc/mmsram removed\n");
}

module_init(mmsram_init);
module_exit(mmsram_exit);