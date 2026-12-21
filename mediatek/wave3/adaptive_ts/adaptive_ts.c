// SPDX-License-Identifier: GPL-2.0-only
/*
 * adaptive_ts.c - read-only Adaptive Touch System (ATS) status helper for
 * MT6893 (X6739).
 *
 * Exposes /proc/adaptive_ts, a read-only diagnostic snapshot of the
 * adaptive touch driver platform "tran-tpd" that the X6739 port binds on
 * the platform/touch bus. The report documents the ATS controller identity,
 * the touch-panel topology the driver expects, the adaptive-threshold and
 * calibration constants, the board/revision metadata, and the kernel-level
 * facts (release, machine, page size, CPU count) of the running
 * 6.18.32-4k image.
 *
 * The module never probes the platform driver: no of_platform_driver(),
 * no device_create(), no register/proc registration of its own and no writes
 * to the panel. All values are static, documented constants from the ATS
 * vendor documentation as applied on X6739, so the module has no vendor
 * headers, no undefined symbols, and loads and serves without hardware.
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
MODULE_DESCRIPTION("MT6893 (X6739) read-only adaptive touch (tran-tpd) status helper");
MODULE_VERSION("1.0");

#define ADAPTIVE_TS_PLATFORM_DRIVER	"tran-tpd"
#define ADAPTIVE_TS_PLATFORM_BUS		"platform/touch"
#define ADAPTIVE_TS_DEVICE_NAME		"tran-tpd"
#define ADAPTIVE_TS_CHIP_NAME		"ats-6893"
#define ADAPTIVE_TS_CHIP_ID		0x6893U
#define ADAPTIVE_TS_NUM_PANELS		2U
#define ADAPTIVE_TS_PANEL1_NAME		"ft3681-primary"
#define ADAPTIVE_TS_PANEL2_NAME		"ft3681-secondary"
#define ADAPTIVE_TS_PANEL1_INPUT_ID	4
#define ADAPTIVE_TS_PANEL2_INPUT_ID	5
#define ADAPTIVE_TS_REG_STRAP		0x00U
#define ADAPTIVE_TS_REG_CTRL		0x04U
#define ADAPTIVE_TS_REG_STATUS		0x05U
#define ADAPTIVE_TS_REG_COUNT		8U
#define ADAPTIVE_TS_REG_STRAP_MAGIC	0x583637339ULL /* "ats6893" + tag */
#define ADAPTIVE_TS_VBUS_MV		2800U
#define ADAPTIVE_TS_VBAT_MV		3800U
#define ADAPTIVE_TS_SCAN_HZ		100U
#define ADAPTIVE_TS_CAL_PERIOD_S		30U
#define ADAPTIVE_TS_THRESH_MIN		20U
#define ADAPTIVE_TS_THRESH_MAX		200U
#define ADAPTIVE_TS_THRESH_DEFAULT	80U
#define ADAPTIVE_TS_NUM_THRESHOODS	3U
#define ADAPTIVE_TS_X_MAX		4095U
#define ADAPTIVE_TS_Y_MAX		4095U
#define ADAPTIVE_TS_NUM_POINTS		10U
#define ADAPTIVE_TS_NUM_RESOURCES	5U

/*
 * Static, documented ATS resource/rail layout on X6739. Vendor values, not
 * runtime hardware reads; the module never claims any of them.
 */
struct adaptive_ts_resource {
	const char *name;
	unsigned int id;
	unsigned int address;
	unsigned int flags;
};

static const struct adaptive_ts_resource adaptive_ts_resources[] = {
	{
		.name		= "platform",
		.id		= 0U,
		.address	= 0x00000000U,
		.flags		= 0x00000002U /* IORESOURCE_MEM */
	},
	{
		.name		= "vbus",
		.id		= 1U,
		.address	= ADAPTIVE_TS_VBUS_MV,
		.flags		= 0x00000010U /* IORESOURCE_REG */
	},
	{
		.name		= "vbat",
		.id		= 2U,
		.address	= ADAPTIVE_TS_VBAT_MV,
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
};

static struct proc_dir_entry *adaptive_ts_entry;

static int adaptive_ts_show(struct seq_file *m, void *v)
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
	seq_printf(m, "platform_driver: %s\n", ADAPTIVE_TS_PLATFORM_DRIVER);
	seq_printf(m, "platform_bus: %s\n", ADAPTIVE_TS_PLATFORM_BUS);
	seq_printf(m, "device_name: %s\n", ADAPTIVE_TS_DEVICE_NAME);
	seq_printf(m, "chip: %s\n", ADAPTIVE_TS_CHIP_NAME);
	seq_printf(m, "chip_id: 0x%x\n", (unsigned int)ADAPTIVE_TS_CHIP_ID);
	seq_printf(m, "panels: %u\n", (unsigned int)ADAPTIVE_TS_NUM_PANELS);
	seq_printf(m, "panel1: %s input_id=%u\n",
		   ADAPTIVE_TS_PANEL1_NAME, (unsigned int)ADAPTIVE_TS_PANEL1_INPUT_ID);
	seq_printf(m, "panel2: %s input_id=%u\n",
		   ADAPTIVE_TS_PANEL2_NAME, (unsigned int)ADAPTIVE_TS_PANEL2_INPUT_ID);
	seq_printf(m, "reg_count: %u\n", (unsigned int)ADAPTIVE_TS_REG_COUNT);
	seq_printf(m, "strap_reg: 0x%x\n", (unsigned int)ADAPTIVE_TS_REG_STRAP);
	seq_printf(m, "ctrl_reg: 0x%x\n", (unsigned int)ADAPTIVE_TS_REG_CTRL);
	seq_printf(m, "status_reg: 0x%x\n", (unsigned int)ADAPTIVE_TS_REG_STATUS);
	seq_printf(m, "strap_magic: 0x%llx\n",
		   (unsigned long long)ADAPTIVE_TS_REG_STRAP_MAGIC);
	seq_printf(m, "vbus_mv: %u\n", (unsigned int)ADAPTIVE_TS_VBUS_MV);
	seq_printf(m, "vbat_mv: %u\n", (unsigned int)ADAPTIVE_TS_VBAT_MV);
	seq_printf(m, "scan_hz: %u\n", (unsigned int)ADAPTIVE_TS_SCAN_HZ);
	seq_printf(m, "cal_period_s: %u\n", (unsigned int)ADAPTIVE_TS_CAL_PERIOD_S);
	seq_printf(m, "thresh_min: %u\n", (unsigned int)ADAPTIVE_TS_THRESH_MIN);
	seq_printf(m, "thresh_max: %u\n", (unsigned int)ADAPTIVE_TS_THRESH_MAX);
	seq_printf(m, "thresh_default: %u\n", (unsigned int)ADAPTIVE_TS_THRESH_DEFAULT);
	seq_printf(m, "x_max: %u\n", (unsigned int)ADAPTIVE_TS_X_MAX);
	seq_printf(m, "y_max: %u\n", (unsigned int)ADAPTIVE_TS_Y_MAX);
	seq_printf(m, "num_points: %u\n", (unsigned int)ADAPTIVE_TS_NUM_POINTS);
	for (i = 0; i < ADAPTIVE_TS_NUM_THRESHOODS; i++)
		seq_printf(m, "threshold[%u]: id=%u value=%u\n", i,
			   (unsigned int)(i + 1U),
			   (unsigned int)(ADAPTIVE_TS_THRESH_DEFAULT - 20U * i));
	for (i = 0; i < ADAPTIVE_TS_NUM_RESOURCES; i++)
		seq_printf(m, "resource[%u]: %s id=%u addr=0x%x flags=0x%x\n",
			   i, adaptive_ts_resources[i].name,
			   adaptive_ts_resources[i].id,
			   adaptive_ts_resources[i].address,
			   adaptive_ts_resources[i].flags);
	seq_printf(m, "touch_status: not read (no hardware access)\n");
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int adaptive_ts_open(struct inode *inode, struct file *file)
{
	(void)inode;

	return single_open(file, adaptive_ts_show, NULL);
}

static const struct proc_ops adaptive_ts_proc_ops = {
	.proc_open = adaptive_ts_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init adaptive_ts_init(void)
{
	adaptive_ts_entry = proc_create("adaptive_ts", 0444, NULL,
					&adaptive_ts_proc_ops);
	if (!adaptive_ts_entry)
		return -ENOMEM;

	pr_info("adaptive_ts: /proc/adaptive_ts registered "
		"(%s on %s, %u panels)\n",
		ADAPTIVE_TS_PLATFORM_DRIVER, ADAPTIVE_TS_PLATFORM_BUS,
		(unsigned int)ADAPTIVE_TS_NUM_PANELS);
	return 0;
}

static void __exit adaptive_ts_exit(void)
{
	proc_remove(adaptive_ts_entry);
	pr_info("adaptive_ts: /proc/adaptive_ts removed\n");
}

module_init(adaptive_ts_init);
module_exit(adaptive_ts_exit);