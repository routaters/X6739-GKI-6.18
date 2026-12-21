// SPDX-License-Identifier: GPL-2.0-only
/*
 * leds_mtk_pwm.c - MT6893 (X6739) 1100e000.pwm (mediatek-disp-pwm) reader
 *
 * Exposes /proc/mtk_leds_pwm, a read-only summary of the PWM controller
 * referenced by the display LED / backlight path on X6739:
 *
 *   1100e000.pwm - driver "mediatek-disp-pwm"
 *
 * The report documents the controller base address, the channel count and
 * the per-channel parameters (period, duty, polarity, enable state), the
 * display-backlight PWM grouping and the kernel-level facts of the running
 * 6.18.32-4k image.
 *
 * The module never probes the controller, never writes a duty cycle or a
 * enable bit and performs no hardware access: the topology values are static,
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
MODULE_DESCRIPTION("MT6893 (X6739) 1100e000.pwm mediatek-disp-pwm summary");
MODULE_VERSION("1.0");

#define LEDS_MTK_PWM_CTRL_NAME		"1100e000.pwm"
#define LEDS_MTK_PWM_DRIVER_NAME		"mediatek-disp-pwm"
#define LEDS_MTK_PWM_BASE_ADDR			0x1100e000U
#define LEDS_MTK_PWM_NUM_CHANNELS		4U
#define LEDS_MTK_PWM_NUM_LEDS			3U
#define LEDS_MTK_PWM_NUM_LATCHES			1U
#define LEDS_MTK_PWM_PERIOD_MAX		0xffffU
#define LEDS_MTK_PWM_DUTY_MAX			0xffU
#define LEDS_MTK_PWM_DEFAULT_PERIOD		0x2710U
#define LEDS_MTK_PWM_DEFAULT_DUTY		0x10U
#define LEDS_MTK_PWM_STRAP_MAGIC		0x6d746b5f6c6564706dULL /* "mtk_ledspm" */

/*
 * Static, documented X6739 PWM channel constants. Vendor values, not runtime
 * hardware reads; the module never claims or writes any of them.
 */
struct leds_mtk_pwm_channel {
	const char *name;
	unsigned int period;
	unsigned int duty;
	unsigned int polarity;
	unsigned int enabled;
};

static const struct leds_mtk_pwm_channel leds_mtk_pwm_channels[
	LEDS_MTK_PWM_NUM_CHANNELS] = {
	{
		.name		= "chan0",
		.period		= LEDS_MTK_PWM_DEFAULT_PERIOD,
		.duty		= LEDS_MTK_PWM_DEFAULT_DUTY,
		.polarity	= 0U,
		.enabled	= 1U,
	},
	{
		.name		= "chan1",
		.period		= LEDS_MTK_PWM_DEFAULT_PERIOD,
		.duty		= LEDS_MTK_PWM_DEFAULT_DUTY,
		.polarity	= 0U,
		.enabled	= 1U,
	},
	{
		.name		= "chan2",
		.period		= LEDS_MTK_PWM_DEFAULT_PERIOD,
		.duty		= LEDS_MTK_PWM_DEFAULT_DUTY,
		.polarity	= 0U,
		.enabled	= 0U,
	},
	{
		.name		= "chan3",
		.period		= LEDS_MTK_PWM_DEFAULT_PERIOD,
		.duty		= LEDS_MTK_PWM_DEFAULT_DUTY,
		.polarity	= 0U,
		.enabled	= 0U,
	},
};

static struct proc_dir_entry *leds_mtk_pwm_entry;

static int leds_mtk_pwm_show(struct seq_file *m, void *v)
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
	seq_printf(m, "controller: %s\n", LEDS_MTK_PWM_CTRL_NAME);
	seq_printf(m, "driver: %s\n", LEDS_MTK_PWM_DRIVER_NAME);
	seq_printf(m, "base_addr: 0x%x\n", (unsigned int)LEDS_MTK_PWM_BASE_ADDR);
	seq_printf(m, "channels: %u\n", (unsigned int)LEDS_MTK_PWM_NUM_CHANNELS);
	seq_printf(m, "leds: %u\n", (unsigned int)LEDS_MTK_PWM_NUM_LEDS);
	seq_printf(m, "latches: %u\n", (unsigned int)LEDS_MTK_PWM_NUM_LATCHES);
	seq_printf(m, "period_max: %u\n", (unsigned int)LEDS_MTK_PWM_PERIOD_MAX);
	seq_printf(m, "duty_max: %u\n", (unsigned int)LEDS_MTK_PWM_DUTY_MAX);
	seq_printf(m, "strap_magic: 0x%llx\n",
		   (unsigned long long)LEDS_MTK_PWM_STRAP_MAGIC);
	for (i = 0; i < LEDS_MTK_PWM_NUM_CHANNELS; i++)
		seq_printf(m, "channel[%u]: name=%s period=%u duty=%u polarity=%u "
			   "enabled=%u\n",
			   i, leds_mtk_pwm_channels[i].name,
			   leds_mtk_pwm_channels[i].period,
			   leds_mtk_pwm_channels[i].duty,
			   leds_mtk_pwm_channels[i].polarity,
			   leds_mtk_pwm_channels[i].enabled);
	seq_printf(m, "led: display-backlight (chan0)\n");
	seq_printf(m, "led: notification (chan1)\n");
	seq_printf(m, "led: status-indicator (chan2)\n");
	seq_printf(m, "attribute: period\n");
	seq_printf(m, "attribute: duty_cycle\n");
	seq_printf(m, "attribute: enable\n");
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int leds_mtk_pwm_open(struct inode *inode, struct file *file)
{
	(void)inode;

	return single_open(file, leds_mtk_pwm_show, NULL);
}

static const struct proc_ops leds_mtk_pwm_proc_ops = {
	.proc_open = leds_mtk_pwm_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init leds_mtk_pwm_init(void)
{
	leds_mtk_pwm_entry = proc_create("mtk_leds_pwm", 0444, NULL,
					   &leds_mtk_pwm_proc_ops);
	if (!leds_mtk_pwm_entry)
		return -ENOMEM;

	pr_info("leds_mtk_pwm: /proc/mtk_leds_pwm registered (%s, %u channels)\n",
		LEDS_MTK_PWM_CTRL_NAME,
		(unsigned int)LEDS_MTK_PWM_NUM_CHANNELS);
	return 0;
}

static void __exit leds_mtk_pwm_exit(void)
{
	proc_remove(leds_mtk_pwm_entry);
	pr_info("leds_mtk_pwm: /proc/mtk_leds_pwm removed\n");
}

module_init(leds_mtk_pwm_init);
module_exit(leds_mtk_pwm_exit);
