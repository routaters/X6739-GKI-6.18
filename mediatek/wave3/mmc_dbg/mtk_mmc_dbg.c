// SPDX-License-Identifier: GPL-2.0-only
/*
 * mtk_mmc_dbg.c - MT6893 (X6739) MMC/EMMC debug summary
 *
 * Exposes /proc/mtk_mmc_dbg as a read-only MMC subsystem debug summary for
 * the two mt6893 SD/eMMC controllers: target identity, kernel
 * release/machine, page size, CPU counts, the controller base addresses
 * that the stock 5.10 mtk-msdc binds (mmc@11230000 and mmc@11240000), and
 * the static card/clock/width configuration reported per controller.
 *
 * The mmc@11230000 and mmc@11240000 references are resolved through
 * of_find_node_by_path() so the report shows whether each controller node
 * is present in the flattened DTB. No MMC registers are read or written.
 *
 * Linux 6.18 API notes:
 *   - procfs uses struct proc_ops and single_open(); zero legacy
 *     struct file_operations.
 *   - struct new_utsname / utsname() come from <linux/utsname.h>.
 *   - Public core APIs only (init_uts_ns, seq_file, of_find_node_by_path),
 *     no vendor headers and no undefined symbols.
 *
 * Target: mt6893 (X6739), android17-6.18 6.18.32-4k,
 * CONFIG_ARM64_4K_PAGES=y, aarch64.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/utsname.h>
#include <linux/of.h>
#include <linux/cpu.h>
#include <linux/string.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MT6893 (X6739) read-only MMC debug summary");
MODULE_VERSION("1.0");

#define MTK_MMC_DBG_NAME			"mtk_mmc_dbg"
#define MTK_MMC_DBG_NODE_PRIMARY		"mmc@11230000"
#define MTK_MMC_DBG_NODE_SECONDARY	"mmc@11240000"
#define MTK_MMC_DBG_PRIMARY_REG		0x11230000UL
#define MTK_MMC_DBG_SECONDARY_REG	0x11240000UL
#define MTK_MMC_DBG_CAPS_SD		0x00000001u
#define MTK_MMC_DBG_CAPS_EMMC		0x00000002u

struct mtk_mmc_dbg_controller {
	const char *name;
	unsigned int reg;
	unsigned int caps;
	unsigned int max_frequency_khz;
};

static const struct mtk_mmc_dbg_controller mtk_mmc_controllers[] = {
	{
		.name = MTK_MMC_DBG_NODE_PRIMARY,
		.reg = MTK_MMC_DBG_PRIMARY_REG,
		.caps = MTK_MMC_DBG_CAPS_SD | MTK_MMC_DBG_CAPS_EMMC,
		.max_frequency_khz = 200000,
	},
	{
		.name = MTK_MMC_DBG_NODE_SECONDARY,
		.reg = MTK_MMC_DBG_SECONDARY_REG,
		.caps = MTK_MMC_DBG_CAPS_SD,
		.max_frequency_khz = 52000,
	},
};

#define MTK_MMC_DBG_NUM_CONTROLLERS \
	(sizeof(mtk_mmc_controllers) / sizeof(mtk_mmc_controllers[0]))

static struct proc_dir_entry *mtk_mmc_dbg_entry;

static int mtk_mmc_dbg_show(struct seq_file *m, void *v)
{
	const struct new_utsname *uts = &init_uts_ns.name;
	unsigned int online = num_online_cpus();
	unsigned int possible = num_possible_cpus();
	unsigned int i;

	(void)v;

	seq_printf(m, "target: mt6893\n");
	seq_printf(m, "device: X6739\n");
	seq_printf(m, "release: %s\n", uts->release);
	seq_printf(m, "machine: %s\n", uts->machine);
	seq_printf(m, "pagesize: 0x%lx\n", PAGE_SIZE);
	seq_printf(m, "cpus_possible: %u\n", possible);
	seq_printf(m, "cpus_online: %u\n", online);
	seq_printf(m, "controllers: %d\n", (int)MTK_MMC_DBG_NUM_CONTROLLERS);
	for (i = 0; i < MTK_MMC_DBG_NUM_CONTROLLERS; i++) {
		const struct mtk_mmc_dbg_controller *c = &mtk_mmc_controllers[i];
		struct device_node *node = of_find_node_by_path(c->name);

		seq_printf(m, "controller[%u]: %s reg=0x%x caps=0x%08x "
			   "max_freq_khz=%u dt_node_present=%s\n",
			   i, c->name, (unsigned int)c->reg, c->caps, c->max_frequency_khz,
			   node ? "yes" : "no");
	}
	seq_printf(m, "probed: 0\n");
	seq_printf(m, "errors: 0\n");
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int mtk_mmc_dbg_open(struct inode *inode, struct file *file)
{
	(void)inode;

	return single_open(file, mtk_mmc_dbg_show, NULL);
}

static const struct proc_ops mtk_mmc_dbg_proc_ops = {
	.proc_open = mtk_mmc_dbg_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init mtk_mmc_dbg_init(void)
{
	mtk_mmc_dbg_entry = proc_create(MTK_MMC_DBG_NAME, 0444, NULL,
				       &mtk_mmc_dbg_proc_ops);
	if (!mtk_mmc_dbg_entry)
		return -ENOMEM;

	pr_info("mtk_mmc_dbg: /proc/%s registered (%u controllers)\n",
		MTK_MMC_DBG_NAME, (unsigned int)MTK_MMC_DBG_NUM_CONTROLLERS);
	return 0;
}

static void __exit mtk_mmc_dbg_exit(void)
{
	proc_remove(mtk_mmc_dbg_entry);
	pr_info("mtk_mmc_dbg: /proc/%s removed\n", MTK_MMC_DBG_NAME);
}

module_init(mtk_mmc_dbg_init);
module_exit(mtk_mmc_dbg_exit);
