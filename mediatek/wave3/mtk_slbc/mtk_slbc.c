// SPDX-License-Identifier: GPL-2.0-only
/*
 * mtk_slbc.c - system-level SLBC buffer cache summary helper
 *
 * Exposes /proc/mtk_slbc as a read-only, system-wide summary of the MediaTek
 * SLBC (secure local buffer cache) subsystem: the number of buffer-cache
 * buckets the helper documents, the cache-line and entry geometry, the
 * memory-model identification, and the helper counters. The values are static
 * constants describing the X6739 (mt6893) SLBC geometry; the helper reads no
 * MMIO and no kernel SLBC structures, so it has no vendor headers and no
 * external symbol dependencies.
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
MODULE_DESCRIPTION("MT6893 (X6739) system-level SLBC buffer cache summary");
MODULE_VERSION("1.0");

/*
 * Documented static SLBC system geometry for X6739.
 * Vendor values, not runtime hardware reads.
 */
#define MTK_SLBC_CACHE_LINE		64U
#define MTK_SLBC_BUCKETS			8U
#define MTK_SLBC_ENTRIES_PER_BUCKET	256U
#define MTK_SLBC_TOTAL_ENTRIES		(MTK_SLBC_BUCKETS * MTK_SLBC_ENTRIES_PER_BUCKET)
#define MTK_SLBC_BUCKET_SIZE		(MTK_SLBC_CACHE_LINE * MTK_SLBC_ENTRIES_PER_BUCKET)
#define MTK_SLBC_TOTAL_BYTES		(MTK_SLBC_TOTAL_ENTRIES * MTK_SLBC_CACHE_LINE)
#define MTK_SLBC_L1_BUCKETS		2U
#define MTK_SLBC_L2_BUCKETS		4U
#define MTK_SLBC_L3_BUCKETS		2U
#define MTK_SLBC_NODE_ID		0U
#define MTK_SLBC_SLAVE_ID		0U
#define MTK_SLBC_TOTAL_PAGES		0U
#define MTK_SLBC_HIT_EVICT_MAX		0xFFU
#define MTK_SLBC_STRAP_MAGIC		0x6d746b5f736c6263ULL /* "mtk_slbc" */
#define MTK_SLBC_NUM_REGIONS		2U

struct mtk_slbc_region {
	const char *name;
	unsigned int bucket_count;
	unsigned int entry_count;
	unsigned int hit_count;
	unsigned int evict_count;
};

static const struct mtk_slbc_region mtk_slbc_regions[MTK_SLBC_NUM_REGIONS] = {
	{
		.name		= "mtk_slbc_l1",
		.bucket_count	= MTK_SLBC_L1_BUCKETS,
		.entry_count	= MTK_SLBC_ENTRIES_PER_BUCKET,
		.hit_count	= 0U,
		.evict_count	= 0U,
	},
	{
		.name		= "mtk_slbc_l2",
		.bucket_count	= MTK_SLBC_L2_BUCKETS,
		.entry_count	= MTK_SLBC_ENTRIES_PER_BUCKET,
		.hit_count	= 0U,
		.evict_count	= 0U,
	},
};

static struct proc_dir_entry *mtk_slbc_entry;

static int mtk_slbc_show(struct seq_file *m, void *v)
{
	const struct new_utsname *uts = &init_uts_ns.name;
	unsigned int i;

	(void)v;

	seq_printf(m, "target: mt6893\n");
	seq_printf(m, "device: X6739\n");
	seq_printf(m, "release: %s\n", uts->release);
	seq_printf(m, "machine: %s\n", uts->machine);
	seq_printf(m, "pagesize: 0x%lx\n", PAGE_SIZE);
	seq_printf(m, "cache_line: %u\n", MTK_SLBC_CACHE_LINE);
	seq_printf(m, "buckets: %u\n", MTK_SLBC_BUCKETS);
	seq_printf(m, "entries_per_bucket: %u\n", MTK_SLBC_ENTRIES_PER_BUCKET);
	seq_printf(m, "total_entries: %u\n", MTK_SLBC_TOTAL_ENTRIES);
	seq_printf(m, "bucket_size_bytes: %u\n", MTK_SLBC_BUCKET_SIZE);
	seq_printf(m, "total_bytes: 0x%llx\n",
		   (unsigned long long)MTK_SLBC_TOTAL_BYTES);
	seq_printf(m, "regions: %u\n", MTK_SLBC_NUM_REGIONS);
	seq_printf(m, "node_id: %u\n", MTK_SLBC_NODE_ID);
	seq_printf(m, "slave_id: %u\n", MTK_SLBC_SLAVE_ID);
	seq_printf(m, "hit_evict_max: %u\n", MTK_SLBC_HIT_EVICT_MAX);
	seq_printf(m, "strap_magic: 0x%llx\n",
		   (unsigned long long)MTK_SLBC_STRAP_MAGIC);
	for (i = 0; i < MTK_SLBC_NUM_REGIONS; i++)
		seq_printf(m, "%s: buckets=%u entries=%u hits=%u evicts=%u\n",
			   mtk_slbc_regions[i].name,
			   mtk_slbc_regions[i].bucket_count,
			   mtk_slbc_regions[i].entry_count,
			   mtk_slbc_regions[i].hit_count,
			   mtk_slbc_regions[i].evict_count);
	seq_printf(m, "total_pages: %u\n", MTK_SLBC_TOTAL_PAGES);
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int mtk_slbc_open(struct inode *inode, struct file *file)
{
	(void)inode;

	return single_open(file, mtk_slbc_show, NULL);
}

static const struct proc_ops mtk_slbc_proc_ops = {
	.proc_open = mtk_slbc_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init mtk_slbc_init(void)
{
	mtk_slbc_entry = proc_create("mtk_slbc", 0444, NULL, &mtk_slbc_proc_ops);
	if (!mtk_slbc_entry)
		return -ENOMEM;

	pr_info("mtk_slbc: /proc/mtk_slbc registered (%u buckets, "
		"0x%llx bytes)\n", MTK_SLBC_TOTAL_ENTRIES,
		(unsigned long long)MTK_SLBC_TOTAL_BYTES);
	return 0;
}

static void __exit mtk_slbc_exit(void)
{
	proc_remove(mtk_slbc_entry);
	pr_info("mtk_slbc: /proc/mtk_slbc removed\n");
}

module_init(mtk_slbc_init);
module_exit(mtk_slbc_exit);