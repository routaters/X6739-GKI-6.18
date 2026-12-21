// SPDX-License-Identifier: GPL-2.0-only
/*
 * leds_mtk.c - MT6893 (X6739) soc:mtk_leds framework topology reader
 *
 * Exposes /proc/mtk_leds, a read-only summary of the Linux LED framework
 * class entry for the mediaTek generic LED provider:
 *
 *   class "soc", name "mtk_leds"
 *
 * The report documents the framework identity, the led class attributes the
 * provider is expected to expose (brightness, max_brightness, default_brightness,
 * brightness-setting and LED-type helpers), the hardware LED groups that
 * instance this provider on X6739 (display backlight PWM, the AWD9000-style
 * I2C LED, the AW22xxx LEDs and the audio PA speaker channel), and the
 * kernel-level facts of the running 6.18.32-4k image.
 *
 * The module never registers a LED class, never touches the framework data
 * structures and performs no hardware access: the topology values are static,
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
MODULE_DESCRIPTION("MT6893 (X6739) soc:mtk_leds LED framework topology reader");
MODULE_VERSION("1.0");

#define LEDS_MTK_CLASS_NAME		"soc"
#define LEDS_MTK_CLASS_LEAD_NAME	"mtk_leds"
#define LEDS_MTK_NUM_LED_GROUPS	4U
#define LEDS_MTK_NUM_ATTRIBUTES	5U
#define LEDS_MTK_LED_TYPE_LED_TRIGGER	"led-trigger"
#define LEDS_MTK_LED_TYPE_TRIGGER "trigger"
#define LEDS_MTK_LED_TYPE_SIMPLE		"simple"
#define LEDS_MTK_LED_TYPE_TRIGGER "trigger"
#define LEDS_MTK_LED_TYPE_SYNC		"sync"
#define LEDS_MTK_LED_TYPE_TRIGGER "trigger"
#define LEDS_MTK_MAX_BRIGHTNESS		0xffffU
#define LEDS_MTK_DEFAULT_BRIGHTNESS	0x1000U
#define LEDS_MTK_PWM_CHANNEL_COUNT	2U
#define LEDS_MTK_I2C_CHAN_COUNT		2U
#define LEDS_MTK_AUDIO_CH_COUNT		1U
#define LEDS_MTK_STRAP_MAGIC		0x6d746b5f6c656473ULL /* "mtk_leds" */

/*
 * Static, documented X6739 LED-group constants. Vendor values, not runtime
 * hardware reads; the module never claims or writes any of them.
 */
struct leds_mtk_led_group {
	const char *name;
	const char *type;
	unsigned int index;
	unsigned int max_brightness;
	unsigned int channels;
};

static const struct leds_mtk_led_group leds_mtk_groups[LEDS_MTK_NUM_LED_GROUPS] = {
	{
		.name		= "led-display",
		.type		= LEDS_MTK_LED_TYPE_SIMPLE,
		.index		= 0U,
		.max_brightness = LEDS_MTK_MAX_BRIGHTNESS,
		.channels	= LEDS_MTK_PWM_CHANNEL_COUNT,
	},
	{
		.name		= "led-i2c",
		.type		= LEDS_MTK_LED_TYPE_TRIGGER,
		.index		= 1U,
		.max_brightness = LEDS_MTK_MAX_BRIGHTNESS,
		.channels	= LEDS_MTK_I2C_CHAN_COUNT,
	},
	{
		.name		= "led-aw22xxx",
		.type		= LEDS_MTK_LED_TYPE_TRIGGER,
		.index		= 2U,
		.max_brightness = LEDS_MTK_MAX_BRIGHTNESS,
		.channels	= LEDS_MTK_I2C_CHAN_COUNT,
	},
	{
		.name		= "led-audio-pa",
		.type		= LEDS_MTK_LED_TYPE_SYNC,
		.index		= 3U,
		.max_brightness = LEDS_MTK_DEFAULT_BRIGHTNESS,
		.channels	= LEDS_MTK_AUDIO_CH_COUNT,
	},
};

static struct proc_dir_entry *leds_mtk_entry;

static int leds_mtk_show(struct seq_file *m, void *v)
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
	seq_printf(m, "framework: LED class\n");
	seq_printf(m, "class_name: %s\n", LEDS_MTK_CLASS_NAME);
	seq_printf(m, "class_lead_name: %s\n", LEDS_MTK_CLASS_LEAD_NAME);
	seq_printf(m, "led_groups: %u\n", LEDS_MTK_NUM_LED_GROUPS);
	seq_printf(m, "attributes_per_group: %u\n", LEDS_MTK_NUM_ATTRIBUTES);
	seq_printf(m, "strap_magic: 0x%llx\n",
		   (unsigned long long)LEDS_MTK_STRAP_MAGIC);
	for (i = 0; i < LEDS_MTK_NUM_LED_GROUPS; i++)
		seq_printf(m, "group[%u]: name=%s type=%s max_brightness=%u "
			   "channels=%u\n",
			   i, leds_mtk_groups[i].name, leds_mtk_groups[i].type,
			   leds_mtk_groups[i].max_brightness,
			   leds_mtk_groups[i].channels);
	seq_printf(m, "attribute: brightness\n");
	seq_printf(m, "attribute: max_brightness\n");
	seq_printf(m, "attribute: default_brightness\n");
	seq_printf(m, "attribute: brightness_set_block\n");
	seq_printf(m, "attribute: led_trigger\n");
	seq_printf(m, "brightness_pwm: 2\n");
	seq_printf(m, "brightness_i2c: 2\n");
	seq_printf(m, "brightness_audio: 1\n");
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int leds_mtk_open(struct inode *inode, struct file *file)
{
	(void)inode;

	return single_open(file, leds_mtk_show, NULL);
}

static const struct proc_ops leds_mtk_proc_ops = {
	.proc_open = leds_mtk_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init leds_mtk_init(void)
{
	leds_mtk_entry = proc_create("mtk_leds", 0444, NULL,
				   &leds_mtk_proc_ops);
	if (!leds_mtk_entry)
		return -ENOMEM;

	pr_info("leds_mtk: /proc/mtk_leds registered (%s:%s, %u groups)\n",
		LEDS_MTK_CLASS_NAME, LEDS_MTK_CLASS_LEAD_NAME,
		(unsigned int)LEDS_MTK_NUM_LED_GROUPS);
	return 0;
}

static void __exit leds_mtk_exit(void)
{
	proc_remove(leds_mtk_entry);
	pr_info("leds_mtk: /proc/mtk_leds removed\n");
}

module_init(leds_mtk_init);
module_exit(leds_mtk_exit);
