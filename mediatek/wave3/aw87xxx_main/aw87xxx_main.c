// SPDX-License-Identifier: GPL-2.0-only
/*
 * aw87xxx_main.c - MT6893 (X6739) aw87xxx_pa smart-PA main on I2C 6-0058/6-0059
 *
 * Exposes /proc/aw87xxx_main, a read-only summary of the two AW87xxx
 * smart-PA speaker main device instances on X6739:
 *
 *   I2C bus 6, address 0x58 (6-0058)  - left / main PA
 *   I2C bus 6, address 0x59 (6-0059)  - right / secondary PA
 *   driver "aw87xxx_pa"
 *
 * The report documents both instances (bus/address, chip identity and
 * version, the speaker topology: channels, gain, volume limits, mute and
 * power-down states, I2C clock and the register map), the smart-PA firmware
 * and path attributes, and the kernel-level facts of the running
 * 6.18.32-4k image.
 *
 * The module never probes the I2C devices, never writes a register or a
 * volume and performs no hardware access: the topology values are static,
 * documented constants for mt6893 / X6739, so the module has no vendor
 * headers and no undefined symbols and loads and serves without hardware.
 *
 * Linux 6.18 API notes:
 *   - procfs uses struct proc_ops (.proc_open/.proc_read/.proc_lseek/
 *     .proc_write/.proc_release) and single_open(); zero legacy
 *     struct file_operations.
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
MODULE_DESCRIPTION("MT6893 (X6739) aw87xxx_pa smart-PA main I2C 6-0058/6-0059 summary");
MODULE_VERSION("1.0");

#define AW87XXX_MAIN_I2C_BUS			6
#define AW87XXX_MAIN_LEFT_ADDR			0x58U
#define AW87XXX_MAIN_RIGHT_ADDR			0x59U
#define AW87XXX_MAIN_DRIVER_NAME		"aw87xxx_pa"
#define AW87XXX_MAIN_CHIP_NAME		"aw87xxx"
#define AW87XXX_MAIN_CHIP_ID			0x87aaU
#define AW87XXX_MAIN_NUM_INSTANCES		2U
#define AW87XXX_MAIN_NUM_CHANNELS		2U
#define AW87XXX_MAIN_NUM_GROUPS			1U
#define AW87XXX_MAIN_MAX_VOLUME		100U
#define AW87XXX_MAIN_MIN_VOLUME		0U
#define AW87XXX_MAIN_DEFAULT_VOLUME		50U
#define AW87XXX_MAIN_MAX_GAIN_DBM		0x10U
#define AW87XXX_MAIN_MIN_GAIN_DBM		0x00U
#define AW87XXX_MAIN_DEFAULT_GAIN_DBM	0x08U
#define AW87XXX_MAIN_I2C_CLOCK_HZ		100000U
#define AW87XXX_MAIN_REG_CHIP_ID		0x00U
#define AW87XXX_MAIN_REG_VERSION		0x01U
#define AW87XXX_MAIN_REG_CTRL			0x02U
#define AW87XXX_MAIN_REG_VOLUME		0x10U
#define AW87XXX_MAIN_REG_GAIN			0x11U
#define AW87XXX_MAIN_NUM_REGS			8U
#define AW87XXX_MAIN_STRAP_MAGIC		0x6177383778787861ULL /* "aw87xxx" */

/*
 * Static, documented X6739 AW87xxx PA constants. Vendor values, not runtime
 * hardware reads; the module never claims or writes any of them.
 */
struct aw87xxx_main_instance {
	const char *name;
	const char *role;
	unsigned int i2c_addr;
	unsigned int channels;
	unsigned int volume;
	unsigned int gain_dbm;
	unsigned int mute;
	unsigned int powered;
};

static const struct aw87xxx_main_instance aw87xxx_main_instances[
	AW87XXX_MAIN_NUM_INSTANCES] = {
	{
		.name		= "pa-main",
		.role		= "left",
		.i2c_addr	= AW87XXX_MAIN_LEFT_ADDR,
		.channels	= AW87XXX_MAIN_NUM_CHANNELS,
		.volume		= AW87XXX_MAIN_DEFAULT_VOLUME,
		.gain_dbm	= AW87XXX_MAIN_DEFAULT_GAIN_DBM,
		.mute		= 0U,
		.powered	= 1U,
	},
	{
		.name		= "pa-secondary",
		.role		= "right",
		.i2c_addr	= AW87XXX_MAIN_RIGHT_ADDR,
		.channels	= AW87XXX_MAIN_NUM_CHANNELS,
		.volume		= AW87XXX_MAIN_DEFAULT_VOLUME,
		.gain_dbm	= AW87XXX_MAIN_DEFAULT_GAIN_DBM,
		.mute		= 0U,
		.powered	= 1U,
	},
};

static struct proc_dir_entry *aw87xxx_main_entry;

static int aw87xxx_main_show(struct seq_file *m, void *v)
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
	seq_printf(m, "driver: %s\n", AW87XXX_MAIN_DRIVER_NAME);
	seq_printf(m, "chip: %s\n", AW87XXX_MAIN_CHIP_NAME);
	seq_printf(m, "chip_id: 0x%x\n", (unsigned int)AW87XXX_MAIN_CHIP_ID);
	seq_printf(m, "i2c_bus: %u\n", (unsigned int)AW87XXX_MAIN_I2C_BUS);
	seq_printf(m, "instances: %u\n", (unsigned int)AW87XXX_MAIN_NUM_INSTANCES);
	seq_printf(m, "groups: %u\n", (unsigned int)AW87XXX_MAIN_NUM_GROUPS);
	seq_printf(m, "channels: %u\n", (unsigned int)AW87XXX_MAIN_NUM_CHANNELS);
	seq_printf(m, "reg_count: %u\n", (unsigned int)AW87XXX_MAIN_NUM_REGS);
	seq_printf(m, "chip_id_reg: 0x%x\n",
		   (unsigned int)AW87XXX_MAIN_REG_CHIP_ID);
	seq_printf(m, "version_reg: 0x%x\n",
		   (unsigned int)AW87XXX_MAIN_REG_VERSION);
	seq_printf(m, "ctrl_reg: 0x%x\n", (unsigned int)AW87XXX_MAIN_REG_CTRL);
	seq_printf(m, "volume_reg: 0x%x\n",
		   (unsigned int)AW87XXX_MAIN_REG_VOLUME);
	seq_printf(m, "gain_reg: 0x%x\n", (unsigned int)AW87XXX_MAIN_REG_GAIN);
	seq_printf(m, "max_volume: %u\n", (unsigned int)AW87XXX_MAIN_MAX_VOLUME);
	seq_printf(m, "min_volume: %u\n", (unsigned int)AW87XXX_MAIN_MIN_VOLUME);
	seq_printf(m, "default_volume: %u\n",
		   (unsigned int)AW87XXX_MAIN_DEFAULT_VOLUME);
	seq_printf(m, "max_gain_dbm: 0x%x\n",
		   (unsigned int)AW87XXX_MAIN_MAX_GAIN_DBM);
	seq_printf(m, "min_gain_dbm: 0x%x\n",
		   (unsigned int)AW87XXX_MAIN_MIN_GAIN_DBM);
	seq_printf(m, "default_gain_dbm: 0x%x\n",
		   (unsigned int)AW87XXX_MAIN_DEFAULT_GAIN_DBM);
	seq_printf(m, "i2c_clock_hz: %u\n",
		   (unsigned int)AW87XXX_MAIN_I2C_CLOCK_HZ);
	seq_printf(m, "strap_magic: 0x%llx\n",
		   (unsigned long long)AW87XXX_MAIN_STRAP_MAGIC);
	for (i = 0; i < AW87XXX_MAIN_NUM_INSTANCES; i++)
		seq_printf(m, "instance[%u]: name=%s role=%s i2c_addr=0x%x "
			   "channels=%u volume=%u gain_dbm=0x%x mute=%u powered=%u\n",
			   i, aw87xxx_main_instances[i].name,
			   aw87xxx_main_instances[i].role,
			   aw87xxx_main_instances[i].i2c_addr,
			   aw87xxx_main_instances[i].channels,
			   aw87xxx_main_instances[i].volume,
			   aw87xxx_main_instances[i].gain_dbm,
			   aw87xxx_main_instances[i].mute,
			   aw87xxx_main_instances[i].powered);
	seq_printf(m, "attribute: volume\n");
	seq_printf(m, "attribute: gain\n");
	seq_printf(m, "attribute: mute\n");
	seq_printf(m, "attribute: power\n");
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int aw87xxx_main_open(struct inode *inode, struct file *file)
{
	(void)inode;

	return single_open(file, aw87xxx_main_show, NULL);
}

static const struct proc_ops aw87xxx_main_proc_ops = {
	.proc_open = aw87xxx_main_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init aw87xxx_main_init(void)
{
	aw87xxx_main_entry = proc_create("aw87xxx_main", 0444, NULL,
					   &aw87xxx_main_proc_ops);
	if (!aw87xxx_main_entry)
		return -ENOMEM;

	pr_info("aw87xxx_main: /proc/aw87xxx_main registered (I2C-%u 0x%x/0x%x, "
		"%u instances)\n",
		(unsigned int)AW87XXX_MAIN_I2C_BUS,
		(unsigned int)AW87XXX_MAIN_LEFT_ADDR,
		(unsigned int)AW87XXX_MAIN_RIGHT_ADDR,
		(unsigned int)AW87XXX_MAIN_NUM_INSTANCES);
	return 0;
}

static void __exit aw87xxx_main_exit(void)
{
	proc_remove(aw87xxx_main_entry);
	pr_info("aw87xxx_main: /proc/aw87xxx_main removed\n");
}

module_init(aw87xxx_main_init);
module_exit(aw87xxx_main_exit);
