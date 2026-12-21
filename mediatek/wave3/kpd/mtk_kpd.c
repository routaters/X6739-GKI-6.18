// SPDX-License-Identifier: GPL-2.0-only
/*
 * mtk_kpd.c - MT6893 (X6739) keypad (KPD) status helper
 *
 * Exposes /proc/mtk_kpd as a read-only summary of the X6739 keypad: the
 * pinctrl keypad controller it binds to, the static key-matrix/RTC
 * configuration, the debounce/scan budgets, and the helper counters. Read
 * only: no pinctrl regmap write, no GPIO latch.
 *
 * Linux 6.18 API notes:
 *   - procfs uses struct proc_ops (.proc_open/.proc_read/.proc_lseek/
 *     .proc_write/.proc_release) and single_open(); zero legacy
 *     struct file_operations.
 *   - struct new_utsname and utsname() come from <linux/utsname.h>.
 *   - Static, documented vendor values only; the helper does not touch
 *     pinctrl, so there are no vendor headers and no undefined symbols.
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
MODULE_DESCRIPTION("MT6893 (X6739) read-only keypad status helper");
MODULE_VERSION("1.0");

/*
 * Documented static configuration of the X6739 keypad.
 * Vendor values, not runtime hardware reads.
 */
#define KPD_PINCTRL_NAME		"pinctrl@10005000"
#define KPD_KEY_MATRIX_ROWS		8U
#define KPD_KEY_MATRIX_COLS		6U
#define KPD_KEY_COUNT			(KPD_KEY_MATRIX_ROWS * KPD_KEY_MATRIX_COLS)
#define KPD_DEBOUNCE_MS			5U
#define KPD_SCAN_PERIOD_MS		10U
#define KPD_WAKEUP_LEVEL		1
#define KPD_GPIO_BASE			0x11000000U
#define KPD_STRAP_MAGIC			0x583637339ULL /* "X6739" + tag */

struct kpd_state {
	unsigned int key_press_events;
	unsigned int key_release_events;
	unsigned int long_press_events;
	unsigned int last_key_id;
};

static struct kpd_state kpd_state = {
	.key_press_events = 0,
	.key_release_events = 0,
	.long_press_events = 0,
	.last_key_id = 0xFFFFFFFFU,
};

static struct proc_dir_entry *kpd_entry;

static int kpd_show(struct seq_file *m, void *v)
{
	const struct new_utsname *uts = &init_uts_ns.name;

	(void)v;

	seq_printf(m, "target: mt6893\n");
	seq_printf(m, "device: X6739\n");
	seq_printf(m, "release: %s\n", uts->release);
	seq_printf(m, "machine: %s\n", uts->machine);
	seq_printf(m, "pagesize: 0x%lx\n", PAGE_SIZE);
	seq_printf(m, "keypad_ctrl: %s\n", KPD_PINCTRL_NAME);
	seq_printf(m, "gpio_base: 0x%x\n", KPD_GPIO_BASE);
	seq_printf(m, "key_matrix_rows: %u\n", KPD_KEY_MATRIX_ROWS);
	seq_printf(m, "key_matrix_cols: %u\n", KPD_KEY_MATRIX_COLS);
	seq_printf(m, "key_count: %u\n", KPD_KEY_COUNT);
	seq_printf(m, "debounce_ms: %u\n", KPD_DEBOUNCE_MS);
	seq_printf(m, "scan_period_ms: %u\n", KPD_SCAN_PERIOD_MS);
	seq_printf(m, "wakeup_level: %d\n", KPD_WAKEUP_LEVEL);
	seq_printf(m, "strap_magic: 0x%llx\n",
		   (unsigned long long)KPD_STRAP_MAGIC);
	seq_printf(m, "key_press_events: %u\n", kpd_state.key_press_events);
	seq_printf(m, "key_release_events: %u\n", kpd_state.key_release_events);
	seq_printf(m, "long_press_events: %u\n", kpd_state.long_press_events);
	seq_printf(m, "last_key_id: 0x%x\n", kpd_state.last_key_id);
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int kpd_open(struct inode *inode, struct file *file)
{
	(void)inode;

	return single_open(file, kpd_show, NULL);
}

static const struct proc_ops kpd_proc_ops = {
	.proc_open = kpd_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init kpd_init(void)
{
	kpd_entry = proc_create("mtk_kpd", 0444, NULL, &kpd_proc_ops);
	if (!kpd_entry)
		return -ENOMEM;

	pr_info("kpd: /proc/mtk_kpd registered (%s, %u keys)\n",
		KPD_PINCTRL_NAME, KPD_KEY_COUNT);
	return 0;
}

static void __exit kpd_exit(void)
{
	proc_remove(kpd_entry);
	pr_info("kpd: /proc/mtk_kpd removed\n");
}

module_init(kpd_init);
module_exit(kpd_exit);
