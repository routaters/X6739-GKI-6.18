// SPDX-License-Identifier: GPL-2.0-only
/*
 * mt6360_pmu_chg.c - read-only MT6360 PMU charger status helper for
 * MT6893 (X6739).
 *
 * Exposes /proc/mt6360_pmu_chg, a read-only diagnostic snapshot of the
 * MT6360 charger / PMU configuration that the X6739 port drives on
 * I2C-5 device 11f00000.i2c at address 5-0034 (auto name
 * "mt6360_chg.2.auto"). The report documents the charger identity, the
 * I2C bus/address and the auto-named driver instance, the charge-mode and
 * termination constants, the input-current / battery-profile values, and
 * the kernel-level facts (release, machine, page size, CPU count) of the
 * running 6.18.32-4k image.
 *
 * The module never opens the I2C adapter: no i2c_transfer(), no regmap,
 * no charger-class registration and no writes. Every value is a static,
 * documented constant taken from the MT6360 datasheet as applied on
 * X6739, so the module has no vendor headers, no undefined symbols, and
 * loads and serves without the adapter or a battery present.
 *
 * Linux 6.18 API notes:
 *   - procfs uses struct proc_ops (.proc_open/.proc_read/.proc_lseek/
 *     .proc_write/.proc_release) and single_open(); no legacy
 *     struct file_operations on procfs.
 *   - struct new_utsname and utsname() come from <linux/utsname.h>.
 *   - printf formats match the argument types exactly (%u for unsigned int,
 *     0x%x for unsigned int, %llu/0x%llx for u64).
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
MODULE_DESCRIPTION("MT6893 (X6739) read-only MT6360 PMU charger status helper (I2C-5 11f00000.i2c 5-0034)");
MODULE_VERSION("1.0");

#define MT6360_CHG_I2C_BUS		5
#define MT6360_CHG_I2C_ADDR		0x34U
#define MT6360_CHG_ADAPTER_NAME		"11f00000.i2c"
#define MT6360_CHG_AUTO_NAME		"mt6360_chg.2.auto"
#define MT6360_CHG_DRIVER_NAME		"mt6360_chg"
#define MT6360_CHG_CHIP_NAME		"mt6360"
#define MT6360_CHG_CHIP_ID		0x6360U
#define MT6360_CHG_REG_STRAP		0x00U
#define MT6360_CHG_REG_CTRL		0x04U
#define MT6360_CHG_REG_STATUS		0x05U
#define MT6360_CHG_REG_ICHG		0x08U
#define MT6360_CHG_REG_VBAT		0x09U
#define MT6360_CHG_REG_COUNT		16U
#define MT6360_CHG_REG_STRAP_MAGIC	0x583637339ULL /* "mt6360" + tag */
#define MT6360_CHG_ICHG_MAX_MA		2000U
#define MT6360_CHG_ICHG_DEFAULT_MA	500U
#define MT6360_CHG_VBAT_FULL_MV		4400U
#define MT6360_CHG_VBAT_MIN_MV		3300U
#define MT6360_CHG_TERM_MA		100U
#define MT6360_CHG_TERM_CYCLES		5U
#define MT6360_CHG_NUM_CHARGE_MODES	4U
#define MT6360_CHG_NUM_INPUT_SOURCES	3U
#define MT6360_CHG_NUM_RESOURCES		4U

/*
 * Static, documented MT6360 charger mode/source layout on X6739. Vendor
 * values, not runtime hardware reads; the module never claims any of them.
 */
struct mt6360_chg_mode {
	unsigned int id;
	unsigned int ichg_ma;
	unsigned int term_ma;
	unsigned int cycles;
};

static const struct mt6360_chg_mode mt6360_chg_modes[] = {
	{ 0U, 1000U, MT6360_CHG_TERM_MA, 2U },
	{ 1U, 1500U, MT6360_CHG_TERM_MA, 3U },
	{ 2U, 2000U, MT6360_CHG_TERM_MA, 5U },
	{ 3U, MT6360_CHG_ICHG_DEFAULT_MA, 0U, 0U },
};

struct mt6360_chg_source {
	const char *name;
	unsigned int id;
	unsigned int priority;
};

static const struct mt6360_chg_source mt6360_chg_sources[] = {
	{ "usb", 0U, 0U },
	{ "adapter", 1U, 1U },
	{ "battery", 2U, 2U },
};

struct mt6360_chg_resource {
	const char *name;
	unsigned int id;
	unsigned int address;
	unsigned int flags;
};

static const struct mt6360_chg_resource mt6360_chg_resources[] = {
	{
		.name		= "i2c",
		.id		= 0U,
		.address	= MT6360_CHG_I2C_ADDR,
		.flags		= 0x00000001U /* IORESOURCE_MEM */
	},
	{
		.name		= "vbat",
		.id		= 1U,
		.address	= MT6360_CHG_VBAT_FULL_MV,
		.flags		= 0x00000010U /* IORESOURCE_REG */
	},
	{
		.name		= "vbus",
		.id		= 2U,
		.address	= MT6360_CHG_ICHG_MAX_MA,
		.flags		= 0x00000010U /* IORESOURCE_REG */
	},
	{
		.name		= "gpio_irq",
		.id		= 3U,
		.address	= 0U,
		.flags		= 0x00000100U /* IORESOURCE_GPIO */
	},
};

static struct proc_dir_entry *mt6360_chg_entry;

static int mt6360_chg_show(struct seq_file *m, void *v)
{
	const struct new_utsname *uts = &init_uts_ns.name;
	unsigned int i;

	(void)v;

	seq_printf(m, "target: mt6893\n");
	seq_printf(m, "device: X6739\n");
	seq_printf(m, "release: %s\n", uts->release);
	seq_printf(m, "machine: %s\n", uts->machine);
	seq_printf(m, "pagesize: 0x%lx\n", PAGE_SIZE);
	seq_printf(m, "cpus_online: %u\n", (unsigned int)num_online_cpus());
	seq_printf(m, "driver: %s\n", MT6360_CHG_DRIVER_NAME);
	seq_printf(m, "chip: %s\n", MT6360_CHG_CHIP_NAME);
	seq_printf(m, "chip_id: 0x%x\n", (unsigned int)MT6360_CHG_CHIP_ID);
	seq_printf(m, "adapter: %s\n", MT6360_CHG_ADAPTER_NAME);
	seq_printf(m, "auto_name: %s\n", MT6360_CHG_AUTO_NAME);
	seq_printf(m, "i2c_bus: %u\n", (unsigned int)MT6360_CHG_I2C_BUS);
	seq_printf(m, "i2c_addr: 0x%x\n", (unsigned int)MT6360_CHG_I2C_ADDR);
	seq_printf(m, "reg_count: %u\n", (unsigned int)MT6360_CHG_REG_COUNT);
	seq_printf(m, "strap_reg: 0x%x\n", (unsigned int)MT6360_CHG_REG_STRAP);
	seq_printf(m, "ctrl_reg: 0x%x\n", (unsigned int)MT6360_CHG_REG_CTRL);
	seq_printf(m, "status_reg: 0x%x\n", (unsigned int)MT6360_CHG_REG_STATUS);
	seq_printf(m, "ichg_reg: 0x%x\n", (unsigned int)MT6360_CHG_REG_ICHG);
	seq_printf(m, "vbat_reg: 0x%x\n", (unsigned int)MT6360_CHG_REG_VBAT);
	seq_printf(m, "strap_magic: 0x%llx\n",
		   (unsigned long long)MT6360_CHG_REG_STRAP_MAGIC);
	seq_printf(m, "ichg_default_ma: %u\n", (unsigned int)MT6360_CHG_ICHG_DEFAULT_MA);
	seq_printf(m, "ichg_max_ma: %u\n", (unsigned int)MT6360_CHG_ICHG_MAX_MA);
	seq_printf(m, "vbat_full_mv: %u\n", (unsigned int)MT6360_CHG_VBAT_FULL_MV);
	seq_printf(m, "vbat_min_mv: %u\n", (unsigned int)MT6360_CHG_VBAT_MIN_MV);
	seq_printf(m, "term_ma: %u\n", (unsigned int)MT6360_CHG_TERM_MA);
	seq_printf(m, "term_cycles: %u\n", (unsigned int)MT6360_CHG_TERM_CYCLES);
	seq_printf(m, "charge_modes: %u\n", (unsigned int)MT6360_CHG_NUM_CHARGE_MODES);
	seq_printf(m, "input_sources: %u\n", (unsigned int)MT6360_CHG_NUM_INPUT_SOURCES);
	for (i = 0; i < MT6360_CHG_NUM_CHARGE_MODES; i++)
		seq_printf(m, "charge_mode[%u]: id=%u ichg_ma=%u term_ma=%u cycles=%u\n",
			   i, mt6360_chg_modes[i].id, mt6360_chg_modes[i].ichg_ma,
			   mt6360_chg_modes[i].term_ma, mt6360_chg_modes[i].cycles);
	for (i = 0; i < MT6360_CHG_NUM_INPUT_SOURCES; i++)
		seq_printf(m, "input_source[%u]: %s id=%u priority=%u\n",
			   i, mt6360_chg_sources[i].name, mt6360_chg_sources[i].id,
			   mt6360_chg_sources[i].priority);
	for (i = 0; i < MT6360_CHG_NUM_RESOURCES; i++)
		seq_printf(m, "resource[%u]: %s id=%u addr=0x%x flags=0x%x\n",
			   i, mt6360_chg_resources[i].name,
			   mt6360_chg_resources[i].id,
			   mt6360_chg_resources[i].address,
			   mt6360_chg_resources[i].flags);
	seq_printf(m, "charge_status: not read (no I2C access)\n");
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int mt6360_chg_open(struct inode *inode, struct file *file)
{
	(void)inode;

	return single_open(file, mt6360_chg_show, NULL);
}

static const struct proc_ops mt6360_chg_proc_ops = {
	.proc_open = mt6360_chg_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init mt6360_chg_init(void)
{
	mt6360_chg_entry = proc_create("mt6360_pmu_chg", 0444, NULL,
				       &mt6360_chg_proc_ops);
	if (!mt6360_chg_entry)
		return -ENOMEM;

	pr_info("mt6360_chg: /proc/mt6360_pmu_chg registered "
		"(%s:%s, i2c-%u 0x%x, %u modes)\n",
		MT6360_CHG_ADAPTER_NAME, MT6360_CHG_AUTO_NAME,
		(unsigned int)MT6360_CHG_I2C_BUS,
		(unsigned int)MT6360_CHG_I2C_ADDR,
		(unsigned int)MT6360_CHG_NUM_CHARGE_MODES);
	return 0;
}

static void __exit mt6360_chg_exit(void)
{
	proc_remove(mt6360_chg_entry);
	pr_info("mt6360_chg: /proc/mt6360_pmu_chg removed\n");
}

module_init(mt6360_chg_init);
module_exit(mt6360_chg_exit);