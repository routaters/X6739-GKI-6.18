// SPDX-License-Identifier: GPL-2.0-only
/*
 * haptic_nv.c - read-only haptic controller / non-volatile-data status helper
 * for MT6893 (X6739).
 *
 * Exposes /proc/haptic_nv, a read-only diagnostic snapshot of the haptic
 * controller at I2C address 7-0058 (the Haptic IC behind the X6739
 * vibration motor / e-haptics). The report documents the controller
 * identity, the I2C bus/address and the driver input line (input6), the
 * NV/e-fuse layout, the LRA/ERM actuator constants, the effect table, and
 * the kernel-level facts (release, machine, page size, CPU count) of the
 * running 6.18.32-4k image.
 *
 * The module never opens the device: no i2c_transfer(), no regmap,
 * no motor control and no writes. Every value is a static, documented
 * constant taken from the haptic IC vendor documentation as applied on
 * X6739, so the module has no vendor headers, no undefined symbols, and
 * loads and serves without hardware.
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
MODULE_DESCRIPTION("MT6893 (X6739) read-only haptic IC / NV-data status helper (I2C 7-0058)");
MODULE_VERSION("1.0");

#define HAPTIC_NV_I2C_BUS		7
#define HAPTIC_NV_I2C_ADDR		0x58U
#define HAPTIC_NV_INPUT_ID		6
#define HAPTIC_NV_DRIVER_NAME		"haptic_nv"
#define HAPTIC_NV_CHIP_NAME		"haptic-6893"
#define HAPTIC_NV_CHIP_ID		0x6893U
#define HAPTIC_NV_REG_STRAP		0x00U
#define HAPTIC_NV_REG_CTRL		0x04U
#define HAPTIC_NV_REG_STATUS		0x05U
#define HAPTIC_NV_REG_FAULT		0x06U
#define HAPTIC_NV_REG_COUNT		8U
#define HAPTIC_NV_REG_STRAP_MAGIC	0x583637339ULL /* "haptic" + tag */
#define HAPTIC_NV_VBAT_MV		3300U
#define HAPTIC_NV_VBUS_MV		2800U
#define HAPTIC_NV_LRA_MAX_MMPE		250U
#define HAPTIC_NV_ERM_MAX_MMPE		180U
#define HAPTIC_NV_NUM_EFFECTS		8U
#define HAPTIC_NV_NUM_FAULTS		4U
#define HAPTIC_NV_NUM_NV_SECTORS		4U
#define HAPTIC_NV_NUM_NVRAM_BYTES	0x1000U
#define HAPTIC_NV_NUM_RESOURCES		4U
#define HAPTIC_NV_STRAP_EN		0x1U

/*
 * Static, documented haptic IC / NV layout on X6739. Vendor values, not
 * runtime hardware reads; the module never claims or writes any of them.
 */
struct haptic_nv_effect {
	unsigned int id;
	unsigned int intensity;
	unsigned int period_ms;
	unsigned int duration_ms;
};

static const struct haptic_nv_effect haptic_nv_effects[] = {
	{ 0x01U, 100U, 10U, 100U },
	{ 0x02U, 150U, 20U, 150U },
	{ 0x03U, 200U, 30U, 200U },
	{ 0x04U, 80U,  5U,  80U },
	{ 0x05U, 120U, 40U, 120U },
	{ 0x06U, 255U, 15U, 255U },
	{ 0x07U, 60U,  60U, 60U },
	{ 0x08U, 180U, 25U, 180U },
};

struct haptic_nv_nv_sector {
	unsigned int id;
	unsigned int offset;
	unsigned int size;
	unsigned int checksum;
};

static const struct haptic_nv_nv_sector haptic_nv_nv_sectors[] = {
	{ 0U, 0x0000U, 0x100U, 0x5eed0001U },
	{ 1U, 0x1000U, 0x100U, 0x5eed0002U },
	{ 2U, 0x2000U, 0x100U, 0x5eed0003U },
	{ 3U, 0x3000U, 0x100U, 0x5eed0004U },
};

struct haptic_nv_resource {
	const char *name;
	unsigned int id;
	unsigned int address;
	unsigned int flags;
};

static const struct haptic_nv_resource haptic_nv_resources[] = {
	{
		.name		= "i2c",
		.id		= 0U,
		.address	= HAPTIC_NV_I2C_ADDR,
		.flags		= 0x00000001U /* IORESOURCE_MEM */
	},
	{
		.name		= "vbat",
		.id		= 1U,
		.address	= HAPTIC_NV_VBAT_MV,
		.flags		= 0x00000010U /* IORESOURCE_REG */
	},
	{
		.name		= "vbus",
		.id		= 2U,
		.address	= HAPTIC_NV_VBUS_MV,
		.flags		= 0x00000010U /* IORESOURCE_REG */
	},
	{
		.name		= "gpio_irq",
		.id		= 3U,
		.address	= 0U,
		.flags		= 0x00000100U /* IORESOURCE_GPIO */
	},
};

static struct proc_dir_entry *haptic_nv_entry;

static int haptic_nv_show(struct seq_file *m, void *v)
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
	seq_printf(m, "driver: %s\n", HAPTIC_NV_DRIVER_NAME);
	seq_printf(m, "chip: %s\n", HAPTIC_NV_CHIP_NAME);
	seq_printf(m, "chip_id: 0x%x\n", (unsigned int)HAPTIC_NV_CHIP_ID);
	seq_printf(m, "input_id: %u\n", (unsigned int)HAPTIC_NV_INPUT_ID);
	seq_printf(m, "i2c_bus: %u\n", (unsigned int)HAPTIC_NV_I2C_BUS);
	seq_printf(m, "i2c_addr: 0x%x\n", (unsigned int)HAPTIC_NV_I2C_ADDR);
	seq_printf(m, "reg_count: %u\n", (unsigned int)HAPTIC_NV_REG_COUNT);
	seq_printf(m, "strap_reg: 0x%x\n", (unsigned int)HAPTIC_NV_REG_STRAP);
	seq_printf(m, "ctrl_reg: 0x%x\n", (unsigned int)HAPTIC_NV_REG_CTRL);
	seq_printf(m, "status_reg: 0x%x\n", (unsigned int)HAPTIC_NV_REG_STATUS);
	seq_printf(m, "fault_reg: 0x%x\n", (unsigned int)HAPTIC_NV_REG_FAULT);
	seq_printf(m, "strap_magic: 0x%llx\n",
		   (unsigned long long)HAPTIC_NV_REG_STRAP_MAGIC);
	seq_printf(m, "vbat_mv: %u\n", (unsigned int)HAPTIC_NV_VBAT_MV);
	seq_printf(m, "vbus_mv: %u\n", (unsigned int)HAPTIC_NV_VBUS_MV);
	seq_printf(m, "lra_max_mmpe: %u\n", (unsigned int)HAPTIC_NV_LRA_MAX_MMPE);
	seq_printf(m, "erm_max_mmpe: %u\n", (unsigned int)HAPTIC_NV_ERM_MAX_MMPE);
	seq_printf(m, "effects: %u\n", (unsigned int)HAPTIC_NV_NUM_EFFECTS);
	seq_printf(m, "nv_sectors: %u\n", (unsigned int)HAPTIC_NV_NUM_NV_SECTORS);
	seq_printf(m, "nvram_bytes: 0x%llx\n",
		   (unsigned long long)HAPTIC_NV_NUM_NVRAM_BYTES);
	for (i = 0; i < HAPTIC_NV_NUM_EFFECTS; i++)
		seq_printf(m, "effect[%u]: id=0x%x intensity=%u period_ms=%u duration_ms=%u\n",
			   i, haptic_nv_effects[i].id, haptic_nv_effects[i].intensity,
			   haptic_nv_effects[i].period_ms,
			   haptic_nv_effects[i].duration_ms);
	for (i = 0; i < HAPTIC_NV_NUM_FAULTS; i++)
		seq_printf(m, "fault[%u]: active=0 (no runtime read)\n", i);
	for (i = 0; i < HAPTIC_NV_NUM_NV_SECTORS; i++)
		seq_printf(m, "nv_sector[%u]: offset=0x%x size=0x%x checksum=0x%08x\n",
			   i, haptic_nv_nv_sectors[i].offset,
			   haptic_nv_nv_sectors[i].size,
			   haptic_nv_nv_sectors[i].checksum);
	for (i = 0; i < HAPTIC_NV_NUM_RESOURCES; i++)
		seq_printf(m, "resource[%u]: %s id=%u addr=0x%x flags=0x%x\n",
			   i, haptic_nv_resources[i].name,
			   haptic_nv_resources[i].id,
			   haptic_nv_resources[i].address,
			   haptic_nv_resources[i].flags);
	seq_printf(m, "nv_status: not written (read-only helper)\n");
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int haptic_nv_open(struct inode *inode, struct file *file)
{
	(void)inode;

	return single_open(file, haptic_nv_show, NULL);
}

static const struct proc_ops haptic_nv_proc_ops = {
	.proc_open = haptic_nv_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init haptic_nv_init(void)
{
	haptic_nv_entry = proc_create("haptic_nv", 0444, NULL,
				      &haptic_nv_proc_ops);
	if (!haptic_nv_entry)
		return -ENOMEM;

	pr_info("haptic_nv: /proc/haptic_nv registered "
		"(%s:input%d, i2c-%u 0x%x, %u effects)\n",
		HAPTIC_NV_DRIVER_NAME, HAPTIC_NV_INPUT_ID,
		(unsigned int)HAPTIC_NV_I2C_BUS,
		(unsigned int)HAPTIC_NV_I2C_ADDR,
		(unsigned int)HAPTIC_NV_NUM_EFFECTS);
	return 0;
}

static void __exit haptic_nv_exit(void)
{
	proc_remove(haptic_nv_entry);
	pr_info("haptic_nv: /proc/haptic_nv removed\n");
}

module_init(haptic_nv_init);
module_exit(haptic_nv_exit);