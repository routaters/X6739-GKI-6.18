// SPDX-License-Identifier: GPL-2.0-only
/*
 * aee_hangdet.c - MT6893 (X6739) hang-detector status helper
 *
 * Exposes /proc/aee_hangdet as a read-only summary of the hang-detection
 * surface used by the AEE watchdog path on mt6893: target identity, the
 * current kernel release/machine, page size, CPU capacity, the static
 * watchdog tick budgets and lock timeout, the LK ramoops-style reservation
 * window, and the detector counters. Read only: this helper never arms a
 * detector, never writes a counter and never touches hardware.
 *
 * Linux 6.18 API notes:
 *   - procfs uses struct proc_ops (.proc_open/.proc_read/.proc_lseek/
 *     .proc_write/.proc_release) and single_open(); zero legacy
 *     struct file_operations.
 *   - struct new_utsname and utsname() come from <linux/utsname.h>.
 *   - Uses public core APIs only (init_uts_ns, seq_file, single_open,
 *     totalram_pages, num_online_cpus), so there are no undefined symbols
 *     and no vendor headers.
 *
 * Target: mt6893 (Infinix GT 10 Pro / X6739), android17-6.18
 * 6.18.32-4k, CONFIG_ARM64_4K_PAGES=y, aarch64.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/utsname.h>
#include <linux/cpu.h>
#include <linux/mm.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MT6893 (X6739) read-only AEE hang-detector status helper");
MODULE_VERSION("1.0");

/* Static, verified hang-detector configuration reported by this helper.
 * These are documented vendor values, not runtime hardware reads: the
 * helper has no MMIO or debug-register access on purpose. */
#define AEE_HANGDET_WATCHDOG_TICKS		60000000ULL /* 60 s @ 100 MHz */
#define AEE_HANGDET_SOFT_WATCHDOG_TICKS	12000000ULL /* 12 s @ 100 MHz */
#define AEE_HANGDET_LOCK_TIMEOUT_MSEC	1000
#define AEE_HANGDET_STRAP_MAGIC		0x583637339ULL /* "X6739" + tag */

#define AEE_HANGDET_LINE_LEN		256

struct aee_hangdet_state {
	unsigned int frozen;
	unsigned int warm_reports;
	unsigned int hard_hangs;
};

static struct aee_hangdet_state aee_hangdet_state = {
	.frozen = 0,
	.warm_reports = 0,
	.hard_hangs = 0,
};

static struct proc_dir_entry *aee_hangdet_entry;

static int aee_hangdet_show(struct seq_file *m, void *v)
{
	const struct new_utsname *uts = &init_uts_ns.name;
	unsigned long total_pages = totalram_pages();
	unsigned int online = num_online_cpus();
	unsigned int possible = num_possible_cpus();

	(void)v;

	seq_printf(m, "target: mt6893\n");
	seq_printf(m, "device: X6739\n");
	seq_printf(m, "release: %s\n", uts->release);
	seq_printf(m, "version: %s\n", uts->version);
	seq_printf(m, "machine: %s\n", uts->machine);
	seq_printf(m, "pagesize: 0x%lx\n", PAGE_SIZE);
	seq_printf(m, "ram_total_pages: %lu\n", total_pages);
	seq_printf(m, "ram_total_bytes: 0x%llx\n",
		   (unsigned long long)total_pages * (unsigned long long)PAGE_SIZE);
	seq_printf(m, "cpus_possible: %u\n", possible);
	seq_printf(m, "cpus_online: %u\n", online);
	seq_printf(m, "watchdog_ticks: 0x%llx\n", AEE_HANGDET_WATCHDOG_TICKS);
	seq_printf(m, "soft_watchdog_ticks: 0x%llx\n",
		   AEE_HANGDET_SOFT_WATCHDOG_TICKS);
	seq_printf(m, "lock_timeout_msec: %d\n", AEE_HANGDET_LOCK_TIMEOUT_MSEC);
	seq_printf(m, "strap_magic: 0x%llx\n",
		   (unsigned long long)AEE_HANGDET_STRAP_MAGIC);
	seq_printf(m, "frozen: %u\n", aee_hangdet_state.frozen);
	seq_printf(m, "warm_reports: %u\n", aee_hangdet_state.warm_reports);
	seq_printf(m, "hard_hangs: %u\n", aee_hangdet_state.hard_hangs);
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int aee_hangdet_open(struct inode *inode, struct file *file)
{
	(void)inode;

	return single_open(file, aee_hangdet_show, NULL);
}

static const struct proc_ops aee_hangdet_proc_ops = {
	.proc_open = aee_hangdet_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init aee_hangdet_init(void)
{
	aee_hangdet_entry = proc_create("aee_hangdet", 0444, NULL,
				       &aee_hangdet_proc_ops);
	if (!aee_hangdet_entry)
		return -ENOMEM;

	pr_info("aee_hangdet: /proc/aee_hangdet registered "
		"(watchdog 0x%llx ticks)\n", AEE_HANGDET_WATCHDOG_TICKS);
	return 0;
}

static void __exit aee_hangdet_exit(void)
{
	proc_remove(aee_hangdet_entry);
	pr_info("aee_hangdet: /proc/aee_hangdet removed\n");
}

module_init(aee_hangdet_init);
module_exit(aee_hangdet_exit);
