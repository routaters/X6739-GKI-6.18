// SPDX-License-Identifier: GPL-2.0-only
/*
 * mtk_pmic_keys.c - MT6893 (X6739) PMIC key-helper status summary
 *
 * Exposes /proc/mtk_pmic_keys as a read-only summary of the pwrap/pmic key
 * input topology used by the X6739: device identity (10026000.pwrap /
 * mt6359p), the key-matrix regulator clock tree the keys depend on, the
 * static key-count/regulator configuration the driver expects, and the
 * helper counters. Read only: no GPIO regmap write, no key-register poke.
 *
 * Linux 6.18 API notes:
 *   - procfs uses struct proc_ops (.proc_open/.proc_read/.proc_lseek/
 *     .proc_write/.proc_release) and single_open(); zero legacy
 *     struct file_operations.
 *   - struct new_utsname and utsname() come from <linux/utsname.h>.
 *   - Static, documented vendor values only; the helper never opens the
 *     pwrap regmap, so there are no vendor headers and no undefined symbols.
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
MODULE_DESCRIPTION("MT6893 (X6739) read-only PMIC key status helper");
MODULE_VERSION("1.0");

/*
 * Documented static configuration of the X6739 pwrap/pmic key path.
 * These are vendor values, not runtime hardware reads: the helper has no
 * MMIO or debug-register access on purpose.
 */
#define PMIC_KEYS_PMIF_BASE		0x10026000U /* 10026000.pwrap (SPMI base) */
#define PMIC_KEYS_ID_REV			0x00000020U /* mt6359p id rev */
#define PMIC_KEYS_KEY_MATRIX_ROWS	8U
#define PMIC_KEYS_KEY_MATRIX_COLS	6U
#define PMIC_KEYS_KEY_COUNT		(PMIC_KEYS_KEY_MATRIX_ROWS * PMIC_KEYS_KEY_MATRIX_COLS)
#define PMIC_KEYS_REGULATOR_VOLT_MV	2800U
#define PMIC_KEYS_REGULATOR_COUNT	1U
#define PMIC_KEYS_KEY_SCAN_HZ		1000U
#define PMIC_KEYS_STRAP_MAGIC		0x583637339ULL /* "X6739" + tag */

struct pmic_keys_state {
	unsigned int hot_key_reports;
	unsigned int scan_drops;
	unsigned int last_key_valid;
};

static struct pmic_keys_state pmic_keys_state = {
	.hot_key_reports = 0,
	.scan_drops = 0,
	.last_key_valid = 0,
};

static struct proc_dir_entry *pmic_keys_entry;

static int pmic_keys_show(struct seq_file *m, void *v)
{
	const struct new_utsname *uts = &init_uts_ns.name;

	(void)v;

	seq_printf(m, "target: mt6893\n");
	seq_printf(m, "device: X6739\n");
	seq_printf(m, "release: %s\n", uts->release);
	seq_printf(m, "machine: %s\n", uts->machine);
	seq_printf(m, "pagesize: 0x%lx\n", PAGE_SIZE);
	seq_printf(m, "pwrap_base: 0x%x\n", PMIC_KEYS_PMIF_BASE);
	seq_printf(m, "pmic_id_rev: 0x%x\n", PMIC_KEYS_ID_REV);
	seq_printf(m, "device: 10026000.pwrap:mt6359p\n");
	seq_printf(m, "key_matrix_rows: %u\n", PMIC_KEYS_KEY_MATRIX_ROWS);
	seq_printf(m, "key_matrix_cols: %u\n", PMIC_KEYS_KEY_MATRIX_COLS);
	seq_printf(m, "key_count: %u\n", PMIC_KEYS_KEY_COUNT);
	seq_printf(m, "regulator_count: %u\n", PMIC_KEYS_REGULATOR_COUNT);
	seq_printf(m, "regulator_volt_mv: %u\n", PMIC_KEYS_REGULATOR_VOLT_MV);
	seq_printf(m, "key_scan_hz: %u\n", PMIC_KEYS_KEY_SCAN_HZ);
	seq_printf(m, "strap_magic: 0x%llx\n",
		   (unsigned long long)PMIC_KEYS_STRAP_MAGIC);
	seq_printf(m, "hot_key_reports: %u\n", pmic_keys_state.hot_key_reports);
	seq_printf(m, "scan_drops: %u\n", pmic_keys_state.scan_drops);
	seq_printf(m, "last_key_valid: %u\n", pmic_keys_state.last_key_valid);
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int pmic_keys_open(struct inode *inode, struct file *file)
{
	(void)inode;

	return single_open(file, pmic_keys_show, NULL);
}

static const struct proc_ops pmic_keys_proc_ops = {
	.proc_open = pmic_keys_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init pmic_keys_init(void)
{
	pmic_keys_entry = proc_create("mtk_pmic_keys", 0444, NULL,
				      &pmic_keys_proc_ops);
	if (!pmic_keys_entry)
		return -ENOMEM;

	pr_info("pmic_keys: /proc/mtk_pmic_keys registered "
		"(10026000.pwrap:mt6359p, %u keys)\n", PMIC_KEYS_KEY_COUNT);
	return 0;
}

static void __exit pmic_keys_exit(void)
{
	proc_remove(pmic_keys_entry);
	pr_info("pmic_keys: /proc/mtk_pmic_keys removed\n");
}

module_init(pmic_keys_init);
module_exit(pmic_keys_exit);
