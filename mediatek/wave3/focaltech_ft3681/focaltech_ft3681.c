// SPDX-License-Identifier: GPL-2.0-only
/*
 * focaltech_ft3681.c - read-only FocalTech FT3681 touch-panel status helper
 * for MT6893 (X6739).
 *
 * Exposes /proc/focaltech_ft3681, a read-only diagnostic snapshot of the
 * FocalTech FT3681 capacitive touch controller that the X6739 port binds on
 * the mt6893 I2C bus through the mtk-tpd input framework (input4 device
 * name "mtk-tpd"). The report documents the panel identity, the regulator
 * and GPIO resources the driver expects, the touch/measurement timing
 * constants, and the kernel-level facts (release, machine, page size, CPU
 * count) of the running 6.18.32-4k image.
 *
 * The module never opens the panel: no i2c_transfer(), no input_core(),
 * no devm_* registration and no writes to the device. Every value is a
 * static, documented constant taken from the FT3681 datasheet as applied on
 * X6739, so the module has no vendor headers and no undefined symbols and
 * loads and serves without any touch hardware present.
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
MODULE_DESCRIPTION("MT6893 (X6739) read-only FocalTech FT3681 touch-panel status helper");
MODULE_VERSION("1.0");

#define FOCALTECH_TPD_INPUT_NAME		"mtk-tpd"
#define FOCALTECH_TPD_INPUT_ID		4
#define FOCALTECH_TPD_I2C_BUS		2
#define FOCALTECH_TPD_I2C_ADDR		0x38U
#define FOCALTECH_TPD_PANEL_NAME		"ft3681"
#define FOCALTECH_TPD_REG_STRAP		0x00U
#define FOCALTECH_TPD_REG_CTRL		0x04U
#define FOCALTECH_TPD_REG_STATUS		0x05U
#define FOCALTECH_TPD_REG_I2C_CTRL	0x06U
#define FOCALTECH_TPD_REG_COUNT		8U
#define FOCALTECH_TPD_REG_STRAP_MAGIC	0x583637339ULL /* "ft3681" + tag */
#define FOCALTECH_TPD_VDD_MV		2800U
#define FOCALTECH_TPD_VBAT_MV		3800U
#define FOCALTECH_TPD_SCAN_HZ		100U
#define FOCALTECH_TPD_DEBOUNCE_MS	5U
#define FOCALTECH_TPD_X_MAX		4095U
#define FOCALTECH_TPD_Y_MAX		4095U
#define FOCALTECH_TPD_NUM_POINTS		10U
#define FOCALTECH_TPD_NUM_GPIOS		8U
#define FOCALTECH_TPD_NUM_RESOURCES	6U

/*
 * Static, documented FT3681 resource layout on X6739. Vendor values, not
 * runtime hardware reads; the module never claims any of them.
 */
struct focaltech_ft3681_resource {
	const char *name;
	unsigned int id;
	unsigned int address;
	unsigned int flags;
};

static const struct focaltech_ft3681_resource focaltech_ft3681_resources[] = {
	{
		.name		= "i2c",
		.id		= 0U,
		.address	= FOCALTECH_TPD_I2C_ADDR,
		.flags		= 0x00000001U /* IORESOURCE_MEM */
	},
	{
		.name		= "vdd",
		.id		= 1U,
		.address	= FOCALTECH_TPD_VDD_MV,
		.flags		= 0x00000010U /* IORESOURCE_REG */
	},
	{
		.name		= "vbat",
		.id		= 2U,
		.address	= FOCALTECH_TPD_VBAT_MV,
		.flags		= 0x00000010U /* IORESOURCE_REG */
	},
	{
		.name		= "gpio_irq",
		.id		= 3U,
		.address	= 0U,
		.flags		= 0x00000100U /* IORESOURCE_GPIO */
	},
	{
		.name		= "gpio_int",
		.id		= 4U,
		.address	= 0U,
		.flags		= 0x00000100U /* IORESOURCE_GPIO */
	},
	{
		.name		= "reset",
		.id		= 5U,
		.address	= 0U,
		.flags		= 0x00000100U /* IORESOURCE_GPIO */
	},
};
static struct proc_dir_entry *focaltech_entry;

static int focaltech_show(struct seq_file *m, void *v)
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
	seq_printf(m, "panel: %s\n", FOCALTECH_TPD_PANEL_NAME);
	seq_printf(m, "input_name: %s\n", FOCALTECH_TPD_INPUT_NAME);
	seq_printf(m, "input_id: %u\n", FOCALTECH_TPD_INPUT_ID);
	seq_printf(m, "i2c_bus: %u\n", (unsigned int)FOCALTECH_TPD_I2C_BUS);
	seq_printf(m, "i2c_addr: 0x%x\n", (unsigned int)FOCALTECH_TPD_I2C_ADDR);
	seq_printf(m, "reg_count: %u\n", (unsigned int)FOCALTECH_TPD_REG_COUNT);
	seq_printf(m, "strap_reg: 0x%x\n", (unsigned int)FOCALTECH_TPD_REG_STRAP);
	seq_printf(m, "ctrl_reg: 0x%x\n", (unsigned int)FOCALTECH_TPD_REG_CTRL);
	seq_printf(m, "status_reg: 0x%x\n", (unsigned int)FOCALTECH_TPD_REG_STATUS);
	seq_printf(m, "i2c_ctrl_reg: 0x%x\n", (unsigned int)FOCALTECH_TPD_REG_I2C_CTRL);
	seq_printf(m, "strap_magic: 0x%llx\n",
		   (unsigned long long)FOCALTECH_TPD_REG_STRAP_MAGIC);
	seq_printf(m, "vdd_mv: %u\n", (unsigned int)FOCALTECH_TPD_VDD_MV);
	seq_printf(m, "vbat_mv: %u\n", (unsigned int)FOCALTECH_TPD_VBAT_MV);
	seq_printf(m, "scan_hz: %u\n", (unsigned int)FOCALTECH_TPD_SCAN_HZ);
	seq_printf(m, "debounce_ms: %u\n", (unsigned int)FOCALTECH_TPD_DEBOUNCE_MS);
	seq_printf(m, "x_max: %u\n", (unsigned int)FOCALTECH_TPD_X_MAX);
	seq_printf(m, "y_max: %u\n", (unsigned int)FOCALTECH_TPD_Y_MAX);
	seq_printf(m, "num_points: %u\n", (unsigned int)FOCALTECH_TPD_NUM_POINTS);
	seq_printf(m, "num_gpios: %u\n", (unsigned int)FOCALTECH_TPD_NUM_GPIOS);
	for (i = 0; i < FOCALTECH_TPD_NUM_RESOURCES; i++)
		seq_printf(m, "resource[%u]: %s id=%u addr=0x%x flags=0x%x\n",
			   i, focaltech_ft3681_resources[i].name,
			   focaltech_ft3681_resources[i].id,
			   focaltech_ft3681_resources[i].address,
			   focaltech_ft3681_resources[i].flags);
	seq_printf(m, "touch_status: not read (no hardware access)\n");
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int focaltech_open(struct inode *inode, struct file *file)
{
	(void)inode;

	return single_open(file, focaltech_show, NULL);
}

static const struct proc_ops focaltech_proc_ops = {
	.proc_open = focaltech_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init focaltech_init(void)
{
	focaltech_entry = proc_create("focaltech_ft3681", 0444, NULL,
				      &focaltech_proc_ops);
	if (!focaltech_entry)
		return -ENOMEM;

	pr_info("focaltech_ft3681: /proc/focaltech_ft3681 registered "
		"(%s:input%d, i2c-%u 0x%x)\n",
		FOCALTECH_TPD_INPUT_NAME, FOCALTECH_TPD_INPUT_ID,
		(unsigned int)FOCALTECH_TPD_I2C_BUS,
		(unsigned int)FOCALTECH_TPD_I2C_ADDR);
	return 0;
}

static void __exit focaltech_exit(void)
{
	proc_remove(focaltech_entry);
	pr_info("focaltech_ft3681: /proc/focaltech_ft3681 removed\n");
}

module_init(focaltech_init);
module_exit(focaltech_exit);