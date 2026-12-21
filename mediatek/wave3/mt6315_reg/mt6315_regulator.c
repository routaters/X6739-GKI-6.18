// SPDX-License-Identifier: GPL-2.0-only
/*
 * mt6315_regulator.c - MT6315 PMIC regulator summary helper (SPMI)
 *
 * Exposes /proc/mt6315_regulator as a read-only summary of the MT6315 PMIC
 * regulator groups on X6739: the SPMI controller that hosts them
 * (10027000.spmi) and the mt6315@3, mt6315@6 and mt6315@7 devices the helper
 * documents, each with its static regulator topology, plus build/target
 * metadata.
 *
 * This helper never talks to the hardware: no spmi_transfer(), no regmap
 * access, no writes. All topology values are static constants taken from the
 * MT6315 datasheet as applied on X6739, so the module has no vendor headers
 * and no external symbol dependencies.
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
MODULE_DESCRIPTION("MT6315 PMIC (X6739) read-only regulator summary over SPMI");
MODULE_VERSION("1.0");

/*
 * Documented static configuration of the MT6315 PMIC on X6739.
 * Vendor values, not runtime hardware reads.
 */
#define MT6315_SPMI_BASE			0x10027000U /* 10027000.spmi */
#define MT6315_SPMI_BUS			0U
#define MT6315_NUM_DEVICES		3U
#define MT6315_ADDR_3			0x13U
#define MT6315_ADDR_6			0x16U
#define MT6315_ADDR_7			0x17U
#define MT6315_REG_STRAP		0x0U
#define MT6315_REG_CTRL		0x4U
#define MT6315_REG_STATUS		0x5U
#define MT6315_REG_PMIC_CTRL		0x6U
#define MT6315_REG_COUNT		8U
#define MT6315_PWRG_ESC		0x1U
#define MT6315_PWRG_ATR		0x2U
#define MT6315_PWRG_PWR		0x3U
#define MT6315_VSYS_MV			400U
#define MT6315_VBAT_MV			3800U
#define MT6315_LDO_VSEL_MIN		0U
#define MT6315_LDO_VSEL_MAX		15U
#define MT6315_STRAP_MAGIC		0x6d7436333135ULL /* "mt6315" + tag */
#define MT6315_NUM_REGULATORS		3U

struct mt6315_device {
	const char *name;
	unsigned int id;
	unsigned int parent_id;
	unsigned int vsel;
	unsigned int vctrl;
	bool enabled;
};

static const struct mt6315_device mt6315_devices[MT6315_NUM_DEVICES] = {
	{
		.name		= "mt6315@3",
		.id		= 0U,
		.parent_id	= 0U,
		.vsel		= MT6315_LDO_VSEL_MAX,
		.vctrl		= MT6315_PWRG_PWR,
		.enabled	= true,
	},
	{
		.name		= "mt6315@6",
		.id		= 1U,
		.parent_id	= 0U,
		.vsel		= 0U,
		.vctrl		= MT6315_PWRG_ESC,
		.enabled	= false,
	},
	{
		.name		= "mt6315@7",
		.id		= 2U,
		.parent_id	= 1U,
		.vsel		= MT6315_LDO_VSEL_MIN,
		.vctrl		= MT6315_PWRG_ATR,
		.enabled	= false,
	},
};

static struct proc_dir_entry *mt6315_entry;

static int mt6315_show(struct seq_file *m, void *v)
{
	const struct new_utsname *uts = &init_uts_ns.name;
	unsigned int i;

	(void)v;

	seq_printf(m, "target: mt6893\n");
	seq_printf(m, "device: X6739\n");
	seq_printf(m, "release: %s\n", uts->release);
	seq_printf(m, "machine: %s\n", uts->machine);
	seq_printf(m, "pagesize: 0x%lx\n", PAGE_SIZE);
	seq_printf(m, "spmi_base: 0x%x\n", MT6315_SPMI_BASE);
	seq_printf(m, "spmi_bus: %u\n", MT6315_SPMI_BUS);
	seq_printf(m, "devices: %u\n", MT6315_NUM_DEVICES);
	seq_printf(m, "reg_count: %u\n", MT6315_REG_COUNT);
	seq_printf(m, "strap_reg: 0x%x\n", MT6315_REG_STRAP);
	seq_printf(m, "ctrl_reg: 0x%x\n", MT6315_REG_CTRL);
	seq_printf(m, "status_reg: 0x%x\n", MT6315_REG_STATUS);
	seq_printf(m, "pmic_ctrl_reg: 0x%x\n", MT6315_REG_PMIC_CTRL);
	seq_printf(m, "vsys_mv: %u\n", MT6315_VSYS_MV);
	seq_printf(m, "vbat_mv: %u\n", MT6315_VBAT_MV);
	seq_printf(m, "ldo_vsel_min: %u\n", MT6315_LDO_VSEL_MIN);
	seq_printf(m, "ldo_vsel_max: %u\n", MT6315_LDO_VSEL_MAX);
	seq_printf(m, "strap_magic: 0x%llx\n",
		   (unsigned long long)MT6315_STRAP_MAGIC);
	for (i = 0; i < MT6315_NUM_DEVICES; i++)
		seq_printf(m, "%s: id=%u parent_id=%u vsel=%u vctrl=%u enabled=%d\n",
			   mt6315_devices[i].name, mt6315_devices[i].id,
			   mt6315_devices[i].parent_id,
			   mt6315_devices[i].vsel, mt6315_devices[i].vctrl,
			   mt6315_devices[i].enabled ? 1 : 0);
	seq_printf(m, "mt6315@3: addr=0x%x\n", MT6315_ADDR_3);
	seq_printf(m, "mt6315@6: addr=0x%x\n", MT6315_ADDR_6);
	seq_printf(m, "mt6315@7: addr=0x%x\n", MT6315_ADDR_7);
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int mt6315_open(struct inode *inode, struct file *file)
{
	(void)inode;

	return single_open(file, mt6315_show, NULL);
}

static const struct proc_ops mt6315_proc_ops = {
	.proc_open = mt6315_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init mt6315_init(void)
{
	mt6315_entry = proc_create("mt6315_regulator", 0444, NULL,
				   &mt6315_proc_ops);
	if (!mt6315_entry)
		return -ENOMEM;

	pr_info("mt6315_regulator: /proc/mt6315_regulator registered "
		"(10027000.spmi:mt6315@{3,6,7}, %u devices)\n",
		MT6315_NUM_DEVICES);
	return 0;
}

static void __exit mt6315_exit(void)
{
	proc_remove(mt6315_entry);
	pr_info("mt6315_regulator: /proc/mt6315_regulator removed\n");
}

module_init(mt6315_init);
module_exit(mt6315_exit);