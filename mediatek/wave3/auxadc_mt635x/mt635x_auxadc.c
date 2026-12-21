// SPDX-License-Identifier: GPL-2.0-only
/*
 * mt635x_auxadc.c - MT6893 (X6739) MT635x AUXADC channel status helper
 *
 * Exposes /proc/mt635x_auxadc as a read-only summary of the X6739 AUXADC:
 * the MT635x channel/group topology, the static calibration and
 * range/vref configuration the driver expects, and the helper counters. Read
 * only: no ADC register write, no calibration trigger.
 *
 * Linux 6.18 API notes:
 *   - procfs uses struct proc_ops (.proc_open/.proc_read/.proc_lseek/
 *     .proc_write/.proc_release) and single_open(); zero legacy
 *     struct file_operations.
 *   - struct new_utsname and utsname() come from <linux/utsname.h>.
 *   - Static, documented vendor values only; the helper never opens the
 *     mt635x regmap, so there are no vendor headers and no undefined symbols.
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
MODULE_DESCRIPTION("MT6893 (X6739) read-only MT635x AUXADC status helper");
MODULE_VERSION("1.0");

/*
 * Documented static configuration of the X6739 mt635x AUXADC path.
 * Vendor values, not runtime hardware reads.
 */
#define AUXADC_ADC_NAME			"mt635x-auxadc"
#define AUXADC_CHANNELS			32U
#define AUXADC_GROUPS			4U
#define AUXADC_GROUP_CHANNELS		(AUXADC_CHANNELS / AUXADC_GROUPS)
#define AUXADC_VREF_MV			1200U
#define AUXADC_RANGE_MV			2048U
#define AUXADC_CAL_OFFSET			0U
#define AUXADC_CAL_GAIN_X			1024U
#define AUXADC_SAMPLE_RATE_HZ		1000U
#define AUXADC_STRAP_MAGIC		0x583637339ULL /* "X6739" + tag */

struct auxadc_state {
	unsigned int sample_events;
	unsigned int recal_events;
	unsigned int channel_faults;
	unsigned int last_channel;
};

static struct auxadc_state auxadc_state = {
	.sample_events = 0,
	.recal_events = 0,
	.channel_faults = 0,
	.last_channel = 0xFFFFFFFFU,
};

static struct proc_dir_entry *auxadc_entry;

static int auxadc_show(struct seq_file *m, void *v)
{
	const struct new_utsname *uts = &init_uts_ns.name;

	(void)v;

	seq_printf(m, "target: mt6893\n");
	seq_printf(m, "device: X6739\n");
	seq_printf(m, "release: %s\n", uts->release);
	seq_printf(m, "machine: %s\n", uts->machine);
	seq_printf(m, "pagesize: 0x%lx\n", PAGE_SIZE);
	seq_printf(m, "adc: %s\n", AUXADC_ADC_NAME);
	seq_printf(m, "channels: %u\n", AUXADC_CHANNELS);
	seq_printf(m, "groups: %u\n", AUXADC_GROUPS);
	seq_printf(m, "group_channels: %u\n", AUXADC_GROUP_CHANNELS);
	seq_printf(m, "vref_mv: %u\n", AUXADC_VREF_MV);
	seq_printf(m, "range_mv: %u\n", AUXADC_RANGE_MV);
	seq_printf(m, "cal_offset: %u\n", AUXADC_CAL_OFFSET);
	seq_printf(m, "cal_gain_x: %u\n", AUXADC_CAL_GAIN_X);
	seq_printf(m, "sample_rate_hz: %u\n", AUXADC_SAMPLE_RATE_HZ);
	seq_printf(m, "strap_magic: 0x%llx\n",
		   (unsigned long long)AUXADC_STRAP_MAGIC);
	seq_printf(m, "sample_events: %u\n", auxadc_state.sample_events);
	seq_printf(m, "recal_events: %u\n", auxadc_state.recal_events);
	seq_printf(m, "channel_faults: %u\n", auxadc_state.channel_faults);
	seq_printf(m, "last_channel: 0x%x\n", auxadc_state.last_channel);
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int auxadc_open(struct inode *inode, struct file *file)
{
	(void)inode;

	return single_open(file, auxadc_show, NULL);
}

static const struct proc_ops auxadc_proc_ops = {
	.proc_open = auxadc_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init auxadc_init(void)
{
	auxadc_entry = proc_create("mt635x_auxadc", 0444, NULL,
				   &auxadc_proc_ops);
	if (!auxadc_entry)
		return -ENOMEM;

	pr_info("auxadc: /proc/mt635x_auxadc registered "
		"(%u channels)\n", AUXADC_CHANNELS);
	return 0;
}

static void __exit auxadc_exit(void)
{
	proc_remove(auxadc_entry);
	pr_info("auxadc: /proc/mt635x_auxadc removed\n");
}

module_init(auxadc_init);
module_exit(auxadc_exit);
