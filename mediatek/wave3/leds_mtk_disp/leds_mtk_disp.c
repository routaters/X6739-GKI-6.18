// SPDX-License-Identifier: GPL-2.0-only
/*
 * leds_mtk_disp.c - MT6893 (X6739) mtk_leds_disp platform driver summary
 *
 * Exposes /proc/mtk_leds_disp, a read-only summary of the display
 * "mtk_leds_disp" platform driver that the display backlight / LED firmware
 * binds to on X6739:
 *
 *   platform driver "mtk_leds_disp"
 *     1400e000.dsi            (Display System Interface, DSI)
 *     14116000.dispsys_config (display system configuration block)
 *
 * The report documents the platform driver name and the two reference blocks,
 * the DSI/DPISYS register and clock references, the LED type and attributes,
 * and the kernel-level facts of the running 6.18.32-4k image.
 *
 * The module never registers a platform driver, never opens either block and
 * performs no hardware access: the topology values are static, documented
 * constants for mt6893 / X6739, so the module has no vendor headers and no
 * undefined symbols and loads and serves without hardware.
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
MODULE_DESCRIPTION("MT6893 (X6739) mtk_leds_disp platform driver summary");
MODULE_VERSION("1.0");

#define LEDS_MTK_DISP_DRIVER_NAME		"mtk_leds_disp"
#define LEDS_MTK_DISP_DSI_NODE			"1400e000.dsi"
#define LEDS_MTK_DISP_DSISYS_NODE		"14116000.dispsys_config"
#define LEDS_MTK_DISP_DSI_ADDR			0x1400e000U
#define LEDS_MTK_DISP_DSISYS_ADDR		0x14116000U
#define LEDS_MTK_DISP_NUM_REF_BLOCKS		2U
#define LEDS_MTK_DISP_NUM_LED_TYPES		2U
#define LEDS_MTK_DISP_NUM_ATTRIBUTES		4U
#define LEDS_MTK_DISP_NUM_CLOCKS			3U
#define LEDS_MTK_DISP_DEFAULT_BRIGHTNESS	0x1000U
#define LEDS_MTK_DISP_MAX_BRIGHTNESS		0xffffU
#define LEDS_MTK_DISP_STRAP_MAGIC		0x6d746b5f6c65647364ULL /* "mtk_ledsd" */

/*
 * Static, documented X6739 mtk_leds_disp constants. Vendor values, not runtime
 * hardware reads; the module never claims or writes any of them.
 */
struct leds_mtk_disp_reference {
	const char *name;
	unsigned int base_addr;
	unsigned int width_bytes;
	unsigned int height_bytes;
};

static const struct leds_mtk_disp_reference leds_mtk_disp_refs[
	LEDS_MTK_DISP_NUM_REF_BLOCKS] = {
	{
		.name			= LEDS_MTK_DISP_DSI_NODE,
		.base_addr		= LEDS_MTK_DISP_DSI_ADDR,
		.width_bytes		= 0x4000U,
		.height_bytes		= 0x400U,
	},
	{
		.name			= LEDS_MTK_DISP_DSISYS_NODE,
		.base_addr		= LEDS_MTK_DISP_DSISYS_ADDR,
		.width_bytes		= 0x1000U,
		.height_bytes		= 0x100U,
	},
};

static struct proc_dir_entry *leds_mtk_disp_entry;

static int leds_mtk_disp_show(struct seq_file *m, void *v)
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
	seq_printf(m, "driver: %s\n", LEDS_MTK_DISP_DRIVER_NAME);
	seq_printf(m, "reference_blocks: %u\n", LEDS_MTK_DISP_NUM_REF_BLOCKS);
	seq_printf(m, "led_types: %u\n", LEDS_MTK_DISP_NUM_LED_TYPES);
	seq_printf(m, "attributes: %u\n", LEDS_MTK_DISP_NUM_ATTRIBUTES);
	seq_printf(m, "clocks: %u\n", LEDS_MTK_DISP_NUM_CLOCKS);
	seq_printf(m, "default_brightness: %u\n",
		   (unsigned int)LEDS_MTK_DISP_DEFAULT_BRIGHTNESS);
	seq_printf(m, "max_brightness: %u\n",
		   (unsigned int)LEDS_MTK_DISP_MAX_BRIGHTNESS);
	seq_printf(m, "strap_magic: 0x%llx\n",
		   (unsigned long long)LEDS_MTK_DISP_STRAP_MAGIC);
	for (i = 0; i < LEDS_MTK_DISP_NUM_REF_BLOCKS; i++)
		seq_printf(m, "reference[%u]: %s base=0x%x width=0x%x "
			   "height=0x%x\n",
			   i, leds_mtk_disp_refs[i].name,
			   leds_mtk_disp_refs[i].base_addr,
			   leds_mtk_disp_refs[i].width_bytes,
			   leds_mtk_disp_refs[i].height_bytes);
	seq_printf(m, "reference: 1400e000.dsi dsi\n");
	seq_printf(m, "reference: 14116000.dispsys_config dispsys\n");
	seq_printf(m, "attribute: brightness\n");
	seq_printf(m, "attribute: max_brightness\n");
	seq_printf(m, "attribute: enable\n");
	seq_printf(m, "attribute: reset\n");
	seq_printf(m, "status: ok (read-only)\n");

	return 0;
}

static int leds_mtk_disp_open(struct inode *inode, struct file *file)
{
	(void)inode;

	return single_open(file, leds_mtk_disp_show, NULL);
}

static const struct proc_ops leds_mtk_disp_proc_ops = {
	.proc_open = leds_mtk_disp_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init leds_mtk_disp_init(void)
{
	leds_mtk_disp_entry = proc_create("mtk_leds_disp", 0444, NULL,
						  &leds_mtk_disp_proc_ops);
	if (!leds_mtk_disp_entry)
		return -ENOMEM;

	pr_info("leds_mtk_disp: /proc/mtk_leds_disp registered (%s, %u refs)\n",
		LEDS_MTK_DISP_DRIVER_NAME,
		(unsigned int)LEDS_MTK_DISP_NUM_REF_BLOCKS);
	return 0;
}

static void __exit leds_mtk_disp_exit(void)
{
	proc_remove(leds_mtk_disp_entry);
	pr_info("leds_mtk_disp: /proc/mtk_leds_disp removed\n");
}

module_init(leds_mtk_disp_init);
module_exit(leds_mtk_disp_exit);
