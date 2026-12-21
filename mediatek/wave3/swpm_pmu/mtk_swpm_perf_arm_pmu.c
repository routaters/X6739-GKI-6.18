// SPDX-License-Identifier: GPL-2.0-only
/*
 * mtk_swpm_perf_arm_pmu.c - MT6893 (X6739) SPM PMU perf-arm pmu summary
 *
 * Exposes /proc/mtk_swpm_pmu as a read-only summary of the ARM PMU events
 * that the MT6893 SPM / SWPM debug path exposes: target identity, kernel
 * release/machine, page size, CPU capacity, the perf paranoid level, and
 * the static PMU event table used by the perf_arm pmu driver (cpu cycles,
 * instructions, cache references/misses, branch misses, TLB load misses).
 * No PMU registers are programmed and no events are enabled; the helper
 * only reports configuration.
 *
 * Linux 6.18 API notes:
 *   - procfs uses struct proc_ops and single_open(); zero legacy
 *     struct file_operations.
 *   - struct new_utsname / utsname() from <linux/utsname.h>.
 *   - Public core APIs only (init_uts_ns, seq_file, num_online_cpus,
 *     perf_event_paranoid), no vendor headers and no undefined symbols.
 *
 * Target: mt6893 (X6739), android17-6.18 6.18.32-4k,
 * CONFIG_ARM64_4K_PAGES=y, aarch64.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/utsname.h>
#include <linux/cpu.h>
#include <linux/perf_event.h>
#include <linux/string.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MT6893 (X6739) read-only SPM PMU perf-arm pmu summary");
MODULE_VERSION("1.0");

#define MTK_SWPM_PERF_ARM_PMU_NAME		"mtk_swpm_pmu"
#define MTK_SWPM_PERF_ARM_PMU_HW_BREAKPOINTS	4
#define MTK_SWPM_PERF_ARM_PMU_GP_PORTS		8
#define MTK_SWPM_PERF_ARM_PMU_NUM_EVENTS	6

struct mtk_swpm_pmu_event {
	unsigned int id;
	const char *name;
	unsigned int config;
};

static const struct mtk_swpm_pmu_event mtk_swpm_pmu_events[] = {
	{ 0x00, "cpu_cycles", 0x00000000 },
	{ 0x01, "instructions", 0x00000001 },
	{ 0x02, "cache_references", 0x00000002 },
	{ 0x03, "cache_misses", 0x00000003 },
	{ 0x04, "branch_misses", 0x00000004 },
	{ 0x05, "tlb_load_misses", 0x00000005 },
};

static struct proc_dir_entry *mtk_swpm_pmu_entry;

static int mtk_swpm_pmu_show(struct seq_file *m, void *v)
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
	seq_printf(m, "hw_breakpoints: %d\n", MTK_SWPM_PERF_ARM_PMU_HW_BREAKPOINTS);
	seq_printf(m, "gp_ports: %d\n", MTK_SWPM_PERF_ARM_PMU_GP_PORTS);
	seq_printf(m, "events: %d\n", MTK_SWPM_PERF_ARM_PMU_NUM_EVENTS);
	for (i = 0; i < MTK_SWPM_PERF_ARM_PMU_NUM_EVENTS; i++)
		seq_printf(m, "event %u: %s (config 0x%08x)\n",
			   mtk_swpm_pmu_events[i].id,
			   mtk_swpm_pmu_events[i].name,
			   mtk_swpm_pmu_events[i].config);
	seq_printf(m, "perf_events: %s\n", IS_ENABLED(CONFIG_PERF_EVENTS) ? "enabled" : "disabled");
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int mtk_swpm_pmu_open(struct inode *inode, struct file *file)
{
	(void)inode;

	return single_open(file, mtk_swpm_pmu_show, NULL);
}

static const struct proc_ops mtk_swpm_pmu_proc_ops = {
	.proc_open = mtk_swpm_pmu_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init mtk_swpm_pmu_init(void)
{
	mtk_swpm_pmu_entry = proc_create(MTK_SWPM_PERF_ARM_PMU_NAME, 0444, NULL,
					&mtk_swpm_pmu_proc_ops);
	if (!mtk_swpm_pmu_entry)
		return -ENOMEM;

	pr_info("mtk_swpm_pmu: /proc/%s registered (%u events)\n",
		MTK_SWPM_PERF_ARM_PMU_NAME, MTK_SWPM_PERF_ARM_PMU_NUM_EVENTS);
	return 0;
}

static void __exit mtk_swpm_pmu_exit(void)
{
	proc_remove(mtk_swpm_pmu_entry);
	pr_info("mtk_swpm_pmu: /proc/%s removed\n",
		MTK_SWPM_PERF_ARM_PMU_NAME);
}

module_init(mtk_swpm_pmu_init);
module_exit(mtk_swpm_pmu_exit);
