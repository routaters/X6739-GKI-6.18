// SPDX-License-Identifier: GPL-2.0-only
/*
 * mt6360_regulator.c - MT6360 PMIC regulator topology summary helper
 *
 * Exposes /proc/mt6360_regulator as a read-only summary of the MT6360 PMIC
 * (X6739 / mt6893) regulator subsystem: the I2C controller that hosts it
 * (5-0034 on I2C-5, 11f00000.i2c), the two regulator groups the helper
 * documents (mt6360_pmic and mt6360_ldo) and their static, documented
 * topology, plus build/target metadata.
 *
 * This helper never talks to the hardware: no i2c_transfer(), no regmap
 * access, no writes. All topology values are static constants taken from the
 * MT6360 datasheet as applied on X6739, so the module has no vendor headers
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
MODULE_DESCRIPTION("MT6360 PMIC (X6739) read-only regulator topology summary");
MODULE_VERSION("1.0");

/*
 * Documented static configuration of the MT6360 PMIC on X6739.
 * Vendor values, not runtime hardware reads.
 */
#define MT6360_I2C_BUS			5
#define MT6360_I2C_ADDR			0x34
#define MT6360_I2C_DEV			"11f00000.i2c"
#define MT6360_REG_STRAP		0x0U
#define MT6360_REG_CTRL		0x4U
#define MT6360_REG_STATUS		0x5U
#define MT6360_REG_RLDO_CTRL		0x6U
#define MT6360_REG_COUNT		8U
#define MT6360_PWRG_ESC		0x1U
#define MT6360_PWRG_ATR		0x2U
#define MT6360_PWRG_PWR		0x3U
#define MT6360_VSYS_MV			400U
#define MT6360_VBAT_MV			3800U
#define MT6360_LDO_VSEL_MIN		0U
#define MT6360_LDO_VSEL_MAX		15U
#define MT6360_STRAP_MAGIC		0x6d7436333630ULL /* "mt6360" + tag */
#define MT6360_NUM_REGULATORS		2U

struct mt6360_regulator {
	const char *name;
	unsigned int id;
	unsigned int parent_id;
	unsigned int vsel;
	unsigned int vctrl;
	bool enabled;
};

static const struct mt6360_regulator mt6360_regulators[MT6360_NUM_REGULATORS] = {
	{
		.name		= "mt6360_pmic",
		.id		= 0U,
		.parent_id	= 0U,
		.vsel		= MT6360_VSYS_MV,
		.vctrl		= MT6360_PWRG_PWR,
		.enabled	= true,
	},
	{
		.name		= "mt6360_ldo",
		.id		= 1U,
		.parent_id	= 0U,
		.vsel		= MT6360_LDO_VSEL_MAX,
		.vctrl		= MT6360_PWRG_ESC,
		.enabled	= false,
	},
};

static struct proc_dir_entry *mt6360_entry;

static int mt6360_show(struct seq_file *m, void *v)
{
	const struct new_utsname *uts = &init_uts_ns.name;
	unsigned int i;

	(void)v;

	seq_printf(m, "target: mt6893\n");
	seq_printf(m, "device: X6739\n");
	seq_printf(m, "release: %s\n", uts->release);
	seq_printf(m, "machine: %s\n", uts->machine);
	seq_printf(m, "pagesize: 0x%lx\n", PAGE_SIZE);
	seq_printf(m, "i2c_bus: %u\n", MT6360_I2C_BUS);
	seq_printf(m, "i2c_addr: 0x%x\n", MT6360_I2C_ADDR);
	seq_printf(m, "i2c_dev: %s\n", MT6360_I2C_DEV);
	seq_printf(m, "regulators: %u\n", MT6360_NUM_REGULATORS);
	seq_printf(m, "reg_count: %u\n", MT6360_REG_COUNT);
	seq_printf(m, "strap_reg: 0x%x\n", MT6360_REG_STRAP);
	seq_printf(m, "ctrl_reg: 0x%x\n", MT6360_REG_CTRL);
	seq_printf(m, "status_reg: 0x%x\n", MT6360_REG_STATUS);
	seq_printf(m, "rldo_ctrl_reg: 0x%x\n", MT6360_REG_RLDO_CTRL);
	seq_printf(m, "vsys_mv: %u\n", MT6360_VSYS_MV);
	seq_printf(m, "vbat_mv: %u\n", MT6360_VBAT_MV);
	seq_printf(m, "ldo_vsel_max: %u\n", MT6360_LDO_VSEL_MAX);
	seq_printf(m, "strap_magic: 0x%llx\n",
		   (unsigned long long)MT6360_STRAP_MAGIC);
	seq_printf(m, "mt6360_pmic: parent_id=%u vsel=%u vctrl=%u enabled=%d\n",
		   mt6360_regulators[0].parent_id, mt6360_regulators[0].vsel,
		   mt6360_regulators[0].vctrl,
		   mt6360_regulators[0].enabled ? 1 : 0);
	seq_printf(m, "mt6360_ldo: parent_id=%u vsel=%u vctrl=%u enabled=%d\n",
		   mt6360_regulators[1].parent_id, mt6360_regulators[1].vsel,
		   mt6360_regulators[1].vctrl,
		   mt6360_regulators[1].enabled ? 1 : 0);
	for (i = 0; i < MT6360_NUM_REGULATORS; i++)
		seq_printf(m, "reg[%u]: id=%u parent_id=%u vsel=%u vctrl=%u\n",
			   i, mt6360_regulators[i].id,
			   mt6360_regulators[i].parent_id,
			   mt6360_regulators[i].vsel,
			   mt6360_regulators[i].vctrl);
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int mt6360_open(struct inode *inode, struct file *file)
{
	(void)inode;

	return single_open(file, mt6360_show, NULL);
}

static const struct proc_ops mt6360_proc_ops = {
	.proc_open = mt6360_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init mt6360_init(void)
{
	mt6360_entry = proc_create("mt6360_regulator", 0444, NULL,
				   &mt6360_proc_ops);
	if (!mt6360_entry)
		return -ENOMEM;

	pr_info("mt6360_regulator: /proc/mt6360_regulator registered (%s addr=0x%x bus=%u regs=%u)\n",
		MT6360_I2C_DEV, (unsigned int)MT6360_I2C_ADDR,
		(unsigned int)MT6360_I2C_BUS, (unsigned int)MT6360_NUM_REGULATORS);
	return 0;
}

static void __exit mt6360_exit(void)
{
	proc_remove(mt6360_entry);
	pr_info("mt6360_regulator: /proc/mt6360_regulator removed\n");
}

module_init(mt6360_init);
module_exit(mt6360_exit);
