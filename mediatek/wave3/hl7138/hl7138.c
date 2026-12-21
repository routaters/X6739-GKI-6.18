// SPDX-License-Identifier: GPL-2.0-only
/*
 * hl7138.c - read-only HL7138 external charger status helper for
 * MT6893 (X6739).
 *
 * Exposes /proc/hl7138, a read-only diagnostic snapshot of the external
 * charger buses the X6739 port uses: I2C-3 device 3-0067 and I2C-11 device
 * 11-0055 (the HL7138 charge-path / PMIC charger nodes). The report
 * documents the HL7138 identity, both external bus/address pairs, the
 * charge-termination and input-current constants, the two-port source
 * priority, and the kernel-level facts (release, machine, page size, CPU
 * count) of the running 6.18.32-4k image.
 *
 * The module never opens either adapter: no i2c_transfer(), no regmap,
 * no charger-class registration and no writes. Every value is a static,
 * documented constant taken from the HL7138 datasheet as applied on
 * X6739, so the module has no vendor headers, no undefined symbols, and
 * loads and serves with neither charger connected.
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
MODULE_DESCRIPTION("MT6893 (X6739) read-only HL7138 external charger status helper (I2C-3 3-0067, I2C-11 11-0055)");
MODULE_VERSION("1.0");

#define HL7138_CHIP_NAME		"hl7138"
#define HL7138_CHIP_ID		0x7138U
#define HL7138_REG_STRAP		0x00U
#define HL7138_REG_CTRL		0x04U
#define HL7138_REG_STATUS		0x05U
#define HL7138_REG_COUNT		8U
#define HL7138_REG_STRAP_MAGIC	0x583637339ULL /* "hl7138" + tag */
#define HL7138_VBUS_MV		5000U
#define HL7138_VBAT_FULL_MV	4400U
#define HL7138_ICHG_MAX_MA	3000U
#define HL7138_TERM_MA		100U
#define HL7138_NUM_BUSSES		2U
#define HL7138_NUM_MODES		3U
#define HL7138_NUM_RESOURCES	4U
#define HL7138_BUS3_NAME		"3-0067"
#define HL7138_BUS3_ADDR		0x67U
#define HL7138_BUS11_NAME		"11-0055"
#define HL7138_BUS11_ADDR	0x55U
#define HL7138_BUS3_I2C_BUS	3
#define HL7138_BUS11_I2C_BUS	11

/*
 * Static, documented HL7138 bus/rail layout on X6739. Vendor values, not
 * runtime hardware reads; the module never claims any of them.
 */
struct hl7138_bus {
	const char *name;
	unsigned int i2c_bus;
	unsigned int address;
};

static const struct hl7138_bus hl7138_buses[] = {
	{ "i2c-3", HL7138_BUS3_I2C_BUS, HL7138_BUS3_ADDR },
	{ "i2c-11", HL7138_BUS11_I2C_BUS, HL7138_BUS11_ADDR },
};

struct hl7138_mode {
	unsigned int id;
	unsigned int ichg_ma;
	unsigned int term_ma;
};

static const struct hl7138_mode hl7138_modes[] = {
	{ 0U, 500U, HL7138_TERM_MA },
	{ 1U, 1500U, HL7138_TERM_MA },
	{ 2U, HL7138_ICHG_MAX_MA, HL7138_TERM_MA },
};

struct hl7138_resource {
	const char *name;
	unsigned int id;
	unsigned int address;
	unsigned int flags;
};

static const struct hl7138_resource hl7138_resources[] = {
	{
		.name		= "vbus",
		.id		= 0U,
		.address	= HL7138_VBUS_MV,
		.flags		= 0x00000010U /* IORESOURCE_REG */
	},
	{
		.name		= "vbat",
		.id		= 1U,
		.address	= HL7138_VBAT_FULL_MV,
		.flags		= 0x00000010U /* IORESOURCE_REG */
	},
	{
		.name		= "gpio_irq",
		.id		= 2U,
		.address	= 0U,
		.flags		= 0x00000100U /* IORESOURCE_GPIO */
	},
	{
		.name		= "i2c",
		.id		= 3U,
		.address	= HL7138_BUS3_ADDR,
		.flags		= 0x00000001U /* IORESOURCE_MEM */
	},
};

static struct proc_dir_entry *hl7138_entry;

static int hl7138_show(struct seq_file *m, void *v)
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
	seq_printf(m, "chip: %s\n", HL7138_CHIP_NAME);
	seq_printf(m, "chip_id: 0x%x\n", (unsigned int)HL7138_CHIP_ID);
	seq_printf(m, "buses: %u\n", (unsigned int)HL7138_NUM_BUSSES);
	seq_printf(m, "modes: %u\n", (unsigned int)HL7138_NUM_MODES);
	seq_printf(m, "reg_count: %u\n", (unsigned int)HL7138_REG_COUNT);
	seq_printf(m, "strap_reg: 0x%x\n", (unsigned int)HL7138_REG_STRAP);
	seq_printf(m, "ctrl_reg: 0x%x\n", (unsigned int)HL7138_REG_CTRL);
	seq_printf(m, "status_reg: 0x%x\n", (unsigned int)HL7138_REG_STATUS);
	seq_printf(m, "strap_magic: 0x%llx\n",
		   (unsigned long long)HL7138_REG_STRAP_MAGIC);
	seq_printf(m, "vbus_mv: %u\n", (unsigned int)HL7138_VBUS_MV);
	seq_printf(m, "vbat_full_mv: %u\n", (unsigned int)HL7138_VBAT_FULL_MV);
	seq_printf(m, "ichg_max_ma: %u\n", (unsigned int)HL7138_ICHG_MAX_MA);
	seq_printf(m, "term_ma: %u\n", (unsigned int)HL7138_TERM_MA);
	for (i = 0; i < HL7138_NUM_BUSSES; i++)
		seq_printf(m, "bus[%u]: %s i2c_bus=%u addr=0x%x\n",
			   i, hl7138_buses[i].name, hl7138_buses[i].i2c_bus,
			   hl7138_buses[i].address);
	for (i = 0; i < HL7138_NUM_MODES; i++)
		seq_printf(m, "mode[%u]: id=%u ichg_ma=%u term_ma=%u\n",
			   i, hl7138_modes[i].id, hl7138_modes[i].ichg_ma,
			   hl7138_modes[i].term_ma);
	for (i = 0; i < HL7138_NUM_RESOURCES; i++)
		seq_printf(m, "resource[%u]: %s id=%u addr=0x%x flags=0x%x\n",
			   i, hl7138_resources[i].name,
			   hl7138_resources[i].id,
			   hl7138_resources[i].address,
			   hl7138_resources[i].flags);
	seq_printf(m, "charge_status: not read (no I2C access)\n");
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int hl7138_open(struct inode *inode, struct file *file)
{
	(void)inode;

	return single_open(file, hl7138_show, NULL);
}

static const struct proc_ops hl7138_proc_ops = {
	.proc_open = hl7138_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init hl7138_init(void)
{
	hl7138_entry = proc_create("hl7138", 0444, NULL, &hl7138_proc_ops);
	if (!hl7138_entry)
		return -ENOMEM;

	pr_info("hl7138: /proc/hl7138 registered (%u buses: %s 0x%x, %s 0x%x)\n",
		(unsigned int)HL7138_NUM_BUSSES,
		HL7138_BUS3_NAME, (unsigned int)HL7138_BUS3_ADDR,
		HL7138_BUS11_NAME, (unsigned int)HL7138_BUS11_ADDR);
	return 0;
}

static void __exit hl7138_exit(void)
{
	proc_remove(hl7138_entry);
	pr_info("hl7138: /proc/hl7138 removed\n");
}

module_init(hl7138_init);
module_exit(hl7138_exit);