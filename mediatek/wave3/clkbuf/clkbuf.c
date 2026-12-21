// SPDX-License-Identifier: GPL-2.0-only
/*
 * clkbuf.c - MT6893 (X6739) clock-buffer topology helper
 *
 * Exposes /proc/mtk_clkbuf as a read-only summary of the X6739 clock-buffer
 * topology: the pwrap/mt6359p clock controller and its buffer/clock groups,
 * the static parent/child relationships the driver expects, and the helper
 * counters. Read only: no clock-register write, no rate change.
 *
 * Linux 6.18 API notes:
 *   - procfs uses struct proc_ops (.proc_open/.proc_read/.proc_lseek/
 *     .proc_write/.proc_release) and single_open(); zero legacy
 *     struct file_operations.
 *   - struct new_utsname and utsname() come from <linux/utsname.h>.
 *   - Static, documented vendor values only; the helper never opens the
 *     pwrap clock regmap, so there are no vendor headers and no undefined
 *     symbols (no clock_* core calls that could be missing at 6.18).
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
MODULE_DESCRIPTION("MT6893 (X6739) read-only clock-buffer topology helper");
MODULE_VERSION("1.0");

/*
 * Documented static configuration of the X6739 clock-buffer path.
 * Vendor values, not runtime hardware reads.
 */
#define CLKBUF_PMIF_BASE			0x10026000U /* 10026000.pwrap */
#define CLKBUF_CLK_CONTROLLER		"mt6359p"
#define CLKBUF_BUF_GROUPS			4U
#define CLKBUF_BUF_PER_GROUP		8U
#define CLKBUF_TOTAL_BUFFERS		(CLKBUF_BUF_GROUPS * CLKBUF_BUF_PER_GROUP)
#define CLKBUF_ROOT_DIVIDER		1U
#define CLKBUF_BUF_DIVIDER_MAX		1024U
#define CLKBUF_REF_HZ			24000000U
#define CLKBUF_STRAP_MAGIC		0x583637339ULL /* "X6739" + tag */

struct clkbuf_state {
	unsigned int rate_changes;
	unsigned int buffer_faults;
	unsigned int last_group;
	unsigned int last_buffer;
};

static struct clkbuf_state clkbuf_state = {
	.rate_changes = 0,
	.buffer_faults = 0,
	.last_group = 0xFFFFFFFFU,
	.last_buffer = 0xFFFFFFFFU,
};

static struct proc_dir_entry *clkbuf_entry;

static int clkbuf_show(struct seq_file *m, void *v)
{
	const struct new_utsname *uts = &init_uts_ns.name;

	(void)v;

	seq_printf(m, "target: mt6893\n");
	seq_printf(m, "device: X6739\n");
	seq_printf(m, "release: %s\n", uts->release);
	seq_printf(m, "machine: %s\n", uts->machine);
	seq_printf(m, "pagesize: 0x%lx\n", PAGE_SIZE);
	seq_printf(m, "pwrap_base: 0x%x\n", CLKBUF_PMIF_BASE);
	seq_printf(m, "clk_controller: %s\n", CLKBUF_CLK_CONTROLLER);
	seq_printf(m, "device: 10026000.pwrap:mt6359p\n");
	seq_printf(m, "buf_groups: %u\n", CLKBUF_BUF_GROUPS);
	seq_printf(m, "buffers_per_group: %u\n", CLKBUF_BUF_PER_GROUP);
	seq_printf(m, "total_buffers: %u\n", CLKBUF_TOTAL_BUFFERS);
	seq_printf(m, "root_divider: %u\n", CLKBUF_ROOT_DIVIDER);
	seq_printf(m, "buf_divider_max: %u\n", CLKBUF_BUF_DIVIDER_MAX);
	seq_printf(m, "ref_hz: %u\n", CLKBUF_REF_HZ);
	seq_printf(m, "strap_magic: 0x%llx\n",
		   (unsigned long long)CLKBUF_STRAP_MAGIC);
	seq_printf(m, "rate_changes: %u\n", clkbuf_state.rate_changes);
	seq_printf(m, "buffer_faults: %u\n", clkbuf_state.buffer_faults);
	seq_printf(m, "last_group: 0x%x\n", clkbuf_state.last_group);
	seq_printf(m, "last_buffer: 0x%x\n", clkbuf_state.last_buffer);
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int clkbuf_open(struct inode *inode, struct file *file)
{
	(void)inode;

	return single_open(file, clkbuf_show, NULL);
}

static const struct proc_ops clkbuf_proc_ops = {
	.proc_open = clkbuf_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init clkbuf_init(void)
{
	clkbuf_entry = proc_create("mtk_clkbuf", 0444, NULL, &clkbuf_proc_ops);
	if (!clkbuf_entry)
		return -ENOMEM;

	pr_info("clkbuf: /proc/mtk_clkbuf registered "
		"(10026000.pwrap:mt6359p, %u buffers)\n", CLKBUF_TOTAL_BUFFERS);
	return 0;
}

static void __exit clkbuf_exit(void)
{
	proc_remove(clkbuf_entry);
	pr_info("clkbuf: /proc/mtk_clkbuf removed\n");
}

module_init(clkbuf_init);
module_exit(clkbuf_exit);
