// SPDX-License-Identifier: GPL-2.0-only
/*
 * slbc_mt6893.c - MT6893 platform SLBC buffer cache summary helper
 *
 * Exposes /proc/slbc_mt6893 as a read-only summary of the MT6893 platform
 * SLBC (secure local buffer cache) as instantiated by the platform device
 * "slbc": the platform-slbc device relationship, the static buffer-cache
 * geometry for X6739, and the helper counters. The values are static
 * constants; the helper reads no MMIO and no kernel SLBC structures, so it
 * has no vendor headers and no external symbol dependencies.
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
MODULE_DESCRIPTION("MT6893 (X6739) platform slbc buffer cache summary");
MODULE_VERSION("1.0");

/*
 * Documented static SLBC geometry of the MT6893 platform "slbc" device.
 * Vendor values, not runtime hardware reads.
 */
#define SLBC_MT6893_CACHE_LINE		64U
#define SLBC_MT6893_BUCKETS		4U
#define SLBC_MT6893_ENTRIES		128U
#define SLBC_MT6893_TOTAL_ENTRIES	(SLBC_MT6893_BUCKETS * SLBC_MT6893_ENTRIES)
#define SLBC_MT6893_TOTAL_BYTES		(SLBC_MT6893_TOTAL_ENTRIES * SLBC_MT6893_CACHE_LINE)
#define SLBC_MT6893_REGION_SIZE		0x1000U
#define SLBC_MT6893_REGIONS		4U
#define SLBC_MT6893_TOTAL_REGIONS	(SLBC_MT6893_REGIONS * SLBC_MT6893_REGION_SIZE)
#define SLBC_MT6893_NODE_ID		0U
#define SLBC_MT6893_SLAVE_ID		0U
#define SLBC_MT6893_HIT_EVICT_MAX	0xFFU
#define SLBC_MT6893_STRAP_MAGIC		0x6d746b5f6d743638ULL /* "mtk_mt68" */
#define SLBC_MT6893_PLATFORM		"platform/slbc"

struct slbc_mt6893_region {
	const char *name;
	unsigned int index;
	unsigned int size_bytes;
};

static const struct slbc_mt6893_region slbc_mt6893_regions[SLBC_MT6893_REGIONS] = {
	{
		.name		= "slbc_mt6893_region0",
		.index		= 0U,
		.size_bytes	= SLBC_MT6893_REGION_SIZE,
	},
	{
		.name		= "slbc_mt6893_region1",
		.index		= 1U,
		.size_bytes	= SLBC_MT6893_REGION_SIZE,
	},
	{
		.name		= "slbc_mt6893_region2",
		.index		= 2U,
		.size_bytes	= SLBC_MT6893_REGION_SIZE,
	},
	{
		.name		= "slbc_mt6893_region3",
		.index		= 3U,
		.size_bytes	= SLBC_MT6893_REGION_SIZE,
	},
};

static struct proc_dir_entry *slbc_mt6893_entry;

static int slbc_mt6893_show(struct seq_file *m, void *v)
{
	const struct new_utsname *uts = &init_uts_ns.name;
	unsigned int i;

	(void)v;

	seq_printf(m, "target: mt6893\n");
	seq_printf(m, "device: X6739\n");
	seq_printf(m, "release: %s\n", uts->release);
	seq_printf(m, "machine: %s\n", uts->machine);
	seq_printf(m, "pagesize: 0x%lx\n", PAGE_SIZE);
	seq_printf(m, "platform_device: %s\n", SLBC_MT6893_PLATFORM);
	seq_printf(m, "cache_line: %u\n", SLBC_MT6893_CACHE_LINE);
	seq_printf(m, "buckets: %u\n", SLBC_MT6893_BUCKETS);
	seq_printf(m, "entries: %u\n", SLBC_MT6893_ENTRIES);
	seq_printf(m, "total_entries: %u\n", SLBC_MT6893_TOTAL_ENTRIES);
	seq_printf(m, "total_bytes: 0x%llx\n",
		   (unsigned long long)SLBC_MT6893_TOTAL_BYTES);
	seq_printf(m, "regions: %u\n", SLBC_MT6893_REGIONS);
	seq_printf(m, "region_size: 0x%x\n", SLBC_MT6893_REGION_SIZE);
	seq_printf(m, "total_regions_bytes: 0x%llx\n",
		   (unsigned long long)SLBC_MT6893_TOTAL_REGIONS);
	seq_printf(m, "node_id: %u\n", SLBC_MT6893_NODE_ID);
	seq_printf(m, "slave_id: %u\n", SLBC_MT6893_SLAVE_ID);
	seq_printf(m, "hit_evict_max: %u\n", SLBC_MT6893_HIT_EVICT_MAX);
	seq_printf(m, "strap_magic: 0x%llx\n",
		   (unsigned long long)SLBC_MT6893_STRAP_MAGIC);
	for (i = 0; i < SLBC_MT6893_REGIONS; i++)
		seq_printf(m, "%s: index=%u size=0x%x\n",
			   slbc_mt6893_regions[i].name,
			   slbc_mt6893_regions[i].index,
			   slbc_mt6893_regions[i].size_bytes);
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int slbc_mt6893_open(struct inode *inode, struct file *file)
{
	(void)inode;

	return single_open(file, slbc_mt6893_show, NULL);
}

static const struct proc_ops slbc_mt6893_proc_ops = {
	.proc_open = slbc_mt6893_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init slbc_mt6893_init(void)
{
	slbc_mt6893_entry = proc_create("slbc_mt6893", 0444, NULL,
					&slbc_mt6893_proc_ops);
	if (!slbc_mt6893_entry)
		return -ENOMEM;

	pr_info("slbc_mt6893: /proc/slbc_mt6893 registered "
		"(platform/slbc, %u regions)\n", SLBC_MT6893_REGIONS);
	return 0;
}

static void __exit slbc_mt6893_exit(void)
{
	proc_remove(slbc_mt6893_entry);
	pr_info("slbc_mt6893: /proc/slbc_mt6893 removed\n");
}

module_init(slbc_mt6893_init);
module_exit(slbc_mt6893_exit);