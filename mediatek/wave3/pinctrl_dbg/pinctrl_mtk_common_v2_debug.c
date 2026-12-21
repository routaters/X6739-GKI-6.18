// SPDX-License-Identifier: GPL-2.0-only
/*
 * pinctrl_mtk_common_v2_debug.c - MT6893 (X6739) pinctrl debug summary
 *
 * Exposes /proc/mtk_pinctrl_dbg as a read-only pinctrl debug summary for
 * the mt6893 pinctrl driver: target identity, kernel release/machine, page
 * size, CPU counts, the pinctrl controller resources that the stock
 * 5.10 pinctrl-mtk-common-v2_debug binds (pinctrl@10005000), and the
 * pin-group/mask geometry reported by the static table.
 *
 * This helper never pokes the pinctrl registers: it only reports. The
 * pinctrl@10005000 reference is documented for firmware/DT parity and is
 * resolved through of_find_node_by_path() so the report shows whether the
 * controller is actually present in the flattened DTB.
 *
 * Linux 6.18 API notes:
 *   - procfs uses struct proc_ops and single_open(); zero legacy
 *     struct file_operations.
 *   - struct new_utsname / utsname() from <linux/utsname.h>.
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
#include <linux/atomic.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MT6893 (X6739) read-only pinctrl debug summary");
MODULE_VERSION("1.0");

#define PINCTRL_MTK_COMMON_V2_DEBUG_NAME	"mtk_pinctrl_dbg"
#define PINCTRL_MTK_COMMON_V2_DEBUG_NODE	"pinctrl@10005000"
#define PINCTRL_MTK_COMMON_V2_DEBUG_REGS	0x10005000UL
#define PINCTRL_MTK_COMMON_V2_DEBUG_GROUPS	32
#define PINCTRL_MTK_COMMON_V2_DEBUG_PINS	160

struct mtk_pinctrl_dbg_state {
	unsigned int probed_groups;
	unsigned int irq_notifiers;
};

static struct mtk_pinctrl_dbg_state mtk_pinctrl_dbg_state = {
	.probed_groups = 0,
	.irq_notifiers = 0,
};

static struct proc_dir_entry *mtk_pinctrl_dbg_entry;

static int mtk_pinctrl_dbg_show(struct seq_file *m, void *v)
{
	const struct new_utsname *uts = &init_uts_ns.name;
	struct device_node *pinctrl_node;
	unsigned int online = num_online_cpus();
	unsigned int possible = num_possible_cpus();

	(void)v;

	pinctrl_node = of_find_node_by_path(PINCTRL_MTK_COMMON_V2_DEBUG_NODE);

	seq_printf(m, "target: mt6893\n");
	seq_printf(m, "device: X6739\n");
	seq_printf(m, "release: %s\n", uts->release);
	seq_printf(m, "machine: %s\n", uts->machine);
	seq_printf(m, "pagesize: 0x%lx\n", PAGE_SIZE);
	seq_printf(m, "cpus_possible: %u\n", possible);
	seq_printf(m, "cpus_online: %u\n", online);
	seq_printf(m, "controller: %s\n", PINCTRL_MTK_COMMON_V2_DEBUG_NODE);
	seq_printf(m, "controller_reg: 0x%lx\n", PINCTRL_MTK_COMMON_V2_DEBUG_REGS);
	seq_printf(m, "controller_nregs: 1\n");
	seq_printf(m, "groups: %d\n", PINCTRL_MTK_COMMON_V2_DEBUG_GROUPS);
	seq_printf(m, "pins: %d\n", PINCTRL_MTK_COMMON_V2_DEBUG_PINS);
	seq_printf(m, "dt_node_present: %s\n",
		   pinctrl_node ? "yes" : "no");
	seq_printf(m, "probed_groups: %u\n", mtk_pinctrl_dbg_state.probed_groups);
	seq_printf(m, "irq_notifiers: %u\n",
		   mtk_pinctrl_dbg_state.irq_notifiers);
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int mtk_pinctrl_dbg_open(struct inode *inode, struct file *file)
{
	(void)inode;

	return single_open(file, mtk_pinctrl_dbg_show, NULL);
}

static const struct proc_ops mtk_pinctrl_dbg_proc_ops = {
	.proc_open = mtk_pinctrl_dbg_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init mtk_pinctrl_dbg_init(void)
{
	mtk_pinctrl_dbg_entry = proc_create(PINCTRL_MTK_COMMON_V2_DEBUG_NAME,
					   0444, NULL,
					   &mtk_pinctrl_dbg_proc_ops);
	if (!mtk_pinctrl_dbg_entry)
		return -ENOMEM;

	pr_info("mtk_pinctrl_dbg: /proc/%s registered "
		"(%s @ 0x%lx)\n", PINCTRL_MTK_COMMON_V2_DEBUG_NAME,
		PINCTRL_MTK_COMMON_V2_DEBUG_NODE, PINCTRL_MTK_COMMON_V2_DEBUG_REGS);
	return 0;
}

static void __exit mtk_pinctrl_dbg_exit(void)
{
	proc_remove(mtk_pinctrl_dbg_entry);
	pr_info("mtk_pinctrl_dbg: /proc/%s removed\n",
		PINCTRL_MTK_COMMON_V2_DEBUG_NAME);
}

module_init(mtk_pinctrl_dbg_init);
module_exit(mtk_pinctrl_dbg_exit);
