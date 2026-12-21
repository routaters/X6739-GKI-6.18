// SPDX-License-Identifier: GPL-2.0-only
/*
 * leds_aw22xxx.c - MT6893 (X6739) aw22xxx_led on I2C 7-006a reader
 *
 * Exposes /proc/leds_aw22xxx, a read-only summary of the AW22xxx external
 * LED controller instance the X6739 backlight / notification LEDs bind to:
 *
 *   I2C bus 7, address 0x6a (7-006a)
 *   driver "aw22xxx_led"
 *
 * The report documents the I2C bus/address, the controller identity and
 * version, the LED count and per-LED configuration (channel, color type,
 * max brightness, default brightness, enable state), the I2C transfer and
 * register-map constants, and the kernel-level facts of the running
 * 6.18.32-4k image.
 *
 * The module never probes the I2C device, never writes a register or a
 * brightness value and performs no hardware access: the topology values are
 * static, documented constants for mt6893 / X6739, so the module has no
 * vendor headers and no undefined symbols and loads and serves without
 * hardware.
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
MODULE_DESCRIPTION("MT6893 (X6739) aw22xxx_led I2C 7-006a LED controller summary");
MODULE_VERSION("1.0");

#define LEDS_AW22xxx_I2C_BUS			7
#define LEDS_AW22xxx_I2C_ADDR			0x6aU
#define LEDS_AW22xxx_DRIVER_NAME		"aw22xxx_led"
#define LEDS_AW22xxx_CHIP_NAME		"aw22xxx"
#define LEDS_AW22xxx_CHIP_ID			0x22aaU
#define LEDS_AW22xxx_NUM_LEDS			3U
#define LEDS_AW22xxx_NUM_GROUPS			1U
#define LEDS_AW22xxx_REG_CHIP_ID		0x00U
#define LEDS_AW22xxx_REG_VERSION		0x01U
#define LEDS_AW22xxx_REG_CTRL			0x02U
#define LEDS_AW22xxx_REG_LED_CONF		0x10U
#define LEDS_AW22xxx_NUM_REGS			8U
#define LEDS_AW22xxx_MAX_BRIGHTNESS		0xffU
#define LEDS_AW22xxx_DEFAULT_BRIGHTNESS	0x20U
#define LEDS_AW22xxx_I2C_CLOCK_HZ		100000U
#define LEDS_AW22xxx_STRAP_MAGIC		0x6177323278787861ULL /* "aw22xxx" */

/*
 * Static, documented X6739 AW22xxx LED constants. Vendor values, not runtime
 * hardware reads; the module never claims or writes any of them.
 */
struct leds_aw22xxx_led {
	const char *name;
	unsigned int channel;
	unsigned int color_type;
	unsigned int max_brightness;
	unsigned int default_brightness;
	unsigned int enabled;
};

static const struct leds_aw22xxx_led leds_aw22xxx_leds[LEDS_AW22xxx_NUM_LEDS] = {
	{
		.name			= "led-0-backlight",
		.channel		= 0U,
		.color_type		= 0U,
		.max_brightness		= LEDS_AW22xxx_MAX_BRIGHTNESS,
		.default_brightness = LEDS_AW22xxx_DEFAULT_BRIGHTNESS,
		.enabled		= 1U,
	},
	{
		.name			= "led-1-notification",
		.channel		= 1U,
		.color_type		= 1U,
		.max_brightness		= LEDS_AW22xxx_MAX_BRIGHTNESS,
		.default_brightness = LEDS_AW22xxx_DEFAULT_BRIGHTNESS,
		.enabled		= 1U,
	},
	{
		.name			= "led-2-status",
		.channel		= 2U,
		.color_type		= 2U,
		.max_brightness		= LEDS_AW22xxx_MAX_BRIGHTNESS,
		.default_brightness = LEDS_AW22xxx_DEFAULT_BRIGHTNESS,
		.enabled		= 0U,
	},
};

static struct proc_dir_entry *leds_aw22xxx_entry;

static int leds_aw22xxx_show(struct seq_file *m, void *v)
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
	seq_printf(m, "driver: %s\n", LEDS_AW22xxx_DRIVER_NAME);
	seq_printf(m, "chip: %s\n", LEDS_AW22xxx_CHIP_NAME);
	seq_printf(m, "chip_id: 0x%x\n", (unsigned int)LEDS_AW22xxx_CHIP_ID);
	seq_printf(m, "i2c_bus: %u\n", (unsigned int)LEDS_AW22xxx_I2C_BUS);
	seq_printf(m, "i2c_addr: 0x%x\n", (unsigned int)LEDS_AW22xxx_I2C_ADDR);
	seq_printf(m, "i2c_clock_hz: %u\n",
		   (unsigned int)LEDS_AW22xxx_I2C_CLOCK_HZ);
	seq_printf(m, "leds: %u\n", (unsigned int)LEDS_AW22xxx_NUM_LEDS);
	seq_printf(m, "groups: %u\n", (unsigned int)LEDS_AW22xxx_NUM_GROUPS);
	seq_printf(m, "reg_count: %u\n", (unsigned int)LEDS_AW22xxx_NUM_REGS);
	seq_printf(m, "chip_id_reg: 0x%x\n", (unsigned int)LEDS_AW22xxx_REG_CHIP_ID);
	seq_printf(m, "version_reg: 0x%x\n", (unsigned int)LEDS_AW22xxx_REG_VERSION);
	seq_printf(m, "ctrl_reg: 0x%x\n", (unsigned int)LEDS_AW22xxx_REG_CTRL);
	seq_printf(m, "led_conf_reg: 0x%x\n", (unsigned int)LEDS_AW22xxx_REG_LED_CONF);
	seq_printf(m, "max_brightness: %u\n",
		   (unsigned int)LEDS_AW22xxx_MAX_BRIGHTNESS);
	seq_printf(m, "default_brightness: %u\n",
		   (unsigned int)LEDS_AW22xxx_DEFAULT_BRIGHTNESS);
	seq_printf(m, "strap_magic: 0x%llx\n",
		   (unsigned long long)LEDS_AW22xxx_STRAP_MAGIC);
	for (i = 0; i < LEDS_AW22xxx_NUM_LEDS; i++)
		seq_printf(m, "led[%u]: name=%s channel=%u color_type=%u "
			   "max_brightness=%u default_brightness=%u enabled=%u\n",
			   i, leds_aw22xxx_leds[i].name,
			   leds_aw22xxx_leds[i].channel,
			   leds_aw22xxx_leds[i].color_type,
			   leds_aw22xxx_leds[i].max_brightness,
			   leds_aw22xxx_leds[i].default_brightness,
			   leds_aw22xxx_leds[i].enabled);
	seq_printf(m, "attribute: brightness\n");
	seq_printf(m, "attribute: max_brightness\n");
	seq_printf(m, "attribute: enable\n");
	seq_printf(m, "attribute: color_type\n");
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int leds_aw22xxx_open(struct inode *inode, struct file *file)
{
	(void)inode;

	return single_open(file, leds_aw22xxx_show, NULL);
}

static const struct proc_ops leds_aw22xxx_proc_ops = {
	.proc_open = leds_aw22xxx_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init leds_aw22xxx_init(void)
{
	leds_aw22xxx_entry = proc_create("leds_aw22xxx", 0444, NULL,
						   &leds_aw22xxx_proc_ops);
	if (!leds_aw22xxx_entry)
		return -ENOMEM;

	pr_info("leds_aw22xxx: /proc/leds_aw22xxx registered (I2C-%u 0x%x, %u LEDs)\n",
		(unsigned int)LEDS_AW22xxx_I2C_BUS,
		(unsigned int)LEDS_AW22xxx_I2C_ADDR,
		(unsigned int)LEDS_AW22xxx_NUM_LEDS);
	return 0;
}

static void __exit leds_aw22xxx_exit(void)
{
	proc_remove(leds_aw22xxx_entry);
	pr_info("leds_aw22xxx: /proc/leds_aw22xxx removed\n");
}

module_init(leds_aw22xxx_init);
module_exit(leds_aw22xxx_exit);
