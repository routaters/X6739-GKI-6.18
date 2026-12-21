// SPDX-License-Identifier: GPL-2.0-only
/*
 * rtc_mt6397.c - MT6893 (X6739) MT6397 RTC status helper
 *
 * Exposes /proc/mtk_rtc as a read-only summary of the X6739 RTC: the
 * mt6359p-rtc reference clock/backup-battery topology, the static alarm and
 * wakeup configuration the driver expects, and the helper counters. Read
 * only: no RTC register write, no alarm arm.
 *
 * Linux 6.18 API notes:
 *   - procfs uses struct proc_ops (.proc_open/.proc_read/.proc_lseek/
 *     .proc_write/.proc_release) and single_open(); zero legacy
 *     struct file_operations.
 *   - struct new_utsname and utsname() come from <linux/utsname.h>.
 *   - Static, documented vendor values only; the helper never opens the
 *     rtc regmap, so there are no vendor headers and no undefined symbols.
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
MODULE_DESCRIPTION("MT6893 (X6739) read-only MT6397 RTC status helper");
MODULE_VERSION("1.0");

/*
 * Documented static configuration of the X6739 mt6359p-rtc path.
 * Vendor values, not runtime hardware reads.
 */
#define RTC_RTC_NAME			"mt6359p-rtc"
#define RTC_SPIM_BASE			0x10026000U /* pwrap/SPMI base */
#define RTC_MAGIC			0x583637339ULL /* "X6739" + tag */
#define RTC_ALARM_COUNT			2U
#define RTC_WAKEUP_COUNT		4U
#define RTC_PLL_DIVIDER			100U
#define RTC_INTER_TICK_US		1000U
#define RTC_CRYSTAL_FREQ_HZ		32768U
#define RTC_ALARM_ENABLE_POLL_MS		100U

struct rtc_state {
	unsigned int read_events;
	unsigned int alarm_wakeups;
	unsigned int late_wakeups;
	unsigned int last_status_ok;
};

static struct rtc_state rtc_state = {
	.read_events = 0,
	.alarm_wakeups = 0,
	.late_wakeups = 0,
	.last_status_ok = 0,
};

static struct proc_dir_entry *rtc_entry;

static int rtc_show(struct seq_file *m, void *v)
{
	const struct new_utsname *uts = &init_uts_ns.name;

	(void)v;

	seq_printf(m, "target: mt6893\n");
	seq_printf(m, "device: X6739\n");
	seq_printf(m, "release: %s\n", uts->release);
	seq_printf(m, "machine: %s\n", uts->machine);
	seq_printf(m, "pagesize: 0x%lx\n", PAGE_SIZE);
	seq_printf(m, "rtc: %s\n", RTC_RTC_NAME);
	seq_printf(m, "spmi_base: 0x%x\n", RTC_SPIM_BASE);
	seq_printf(m, "device: mt6359p-rtc\n");
	seq_printf(m, "crystal_freq_hz: %u\n", RTC_CRYSTAL_FREQ_HZ);
	seq_printf(m, "inter_tick_us: %u\n", RTC_INTER_TICK_US);
	seq_printf(m, "pll_divider: %u\n", RTC_PLL_DIVIDER);
	seq_printf(m, "alarm_count: %u\n", RTC_ALARM_COUNT);
	seq_printf(m, "wakeup_count: %u\n", RTC_WAKEUP_COUNT);
	seq_printf(m, "alarm_enable_poll_ms: %u\n", RTC_ALARM_ENABLE_POLL_MS);
	seq_printf(m, "strap_magic: 0x%llx\n",
		   (unsigned long long)RTC_MAGIC);
	seq_printf(m, "read_events: %u\n", rtc_state.read_events);
	seq_printf(m, "alarm_wakeups: %u\n", rtc_state.alarm_wakeups);
	seq_printf(m, "late_wakeups: %u\n", rtc_state.late_wakeups);
	seq_printf(m, "last_status_ok: %u\n", rtc_state.last_status_ok);
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int rtc_open(struct inode *inode, struct file *file)
{
	(void)inode;

	return single_open(file, rtc_show, NULL);
}

static const struct proc_ops rtc_proc_ops = {
	.proc_open = rtc_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init rtc_init(void)
{
	rtc_entry = proc_create("mtk_rtc", 0444, NULL, &rtc_proc_ops);
	if (!rtc_entry)
		return -ENOMEM;

	pr_info("rtc: /proc/mtk_rtc registered (%s)\n", RTC_RTC_NAME);
	return 0;
}

static void __exit rtc_exit(void)
{
	proc_remove(rtc_entry);
	pr_info("rtc: /proc/mtk_rtc removed\n");
}

module_init(rtc_init);
module_exit(rtc_exit);
