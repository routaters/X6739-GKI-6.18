// SPDX-License-Identifier: GPL-2.0-only
/*
 * nvmem_mtk_devinfo.c - read-only platform / MMIO EFUSE devinfo helper
 * for MT6893 (X6739).
 *
 * Exposes /proc/mtk_devinfo: a read-only summary of the device identification
 * properties from the flattened device tree (dts/dtb_flat_0_64.dtb) plus the
 * EFUSE / MMIO geometry used by the bootloader tooling.
 *
 * Linux 6.18 API notes:
 *   - procfs uses struct proc_ops (.proc_open/.proc_read/.proc_lseek/
 *     .proc_write/.proc_release); no legacy struct file_operations.
 *   - The device tree is walked with of_find_node_by_path()/of_property_...,
 *     which are safe when no hardware is present.
 *   - The MMIO base comes from a statically declared platform device resource
 *     (0x1c000000, 0x400 bytes); it is reported only, never programmed, so
 *     probing without hardware registers cannot crash or fail the load.
 *
 * Build: out-of-tree module for android17-6.18 (6.18.32-4k), aarch64.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/string.h>
#include <linux/of.h>
#include <linux/platform_device.h>

MODULE_LICENSE("GPL-2.0-only");
MODULE_DESCRIPTION("MT6893 (X6739) read-only EFUSE devinfo /proc helper");
MODULE_VERSION("1.0");

#define DEVINFO_DTB_PATH "/dts/dtb_flat_0_64.dtb"
#define DEVINFO_BUF_LEN 1024

#define DEVINFO_EFUSE_BANK_BASE 0x1c000000U
#define DEVINFO_EFUSE_BANK_SIZE 0x400U

static struct proc_dir_entry *devinfo_entry;
static struct platform_device *devinfo_pdev;
static struct resource devinfo_res = {
	.start = DEVINFO_EFUSE_BANK_BASE,
	.end = DEVINFO_EFUSE_BANK_BASE + DEVINFO_EFUSE_BANK_SIZE - 1,
	.flags = IORESOURCE_MEM,
};

static int devinfo_show(struct seq_file *m, void *v)
{
	struct device_node *fdt_node;
	const char *buf;
	char root[DEVINFO_BUF_LEN];
	struct resource *res;

	buf = of_node_full_name(of_root);
	if (buf && strlen(buf) < sizeof(root))
		strscpy(root, buf, sizeof(root));
	else
		strscpy(root, "<unavailable>", sizeof(root));

	seq_printf(m, "platform: MT6893 (X6739)\n");
	seq_printf(m, "proc: /proc/mtk_devinfo\n");
	seq_printf(m, "dtb_root: %s\n", root);

	fdt_node = of_find_node_by_path(DEVINFO_DTB_PATH);
	if (!fdt_node) {
		seq_printf(m, "dtb_node: absent (%s)\n", DEVINFO_DTB_PATH);
	} else {
		seq_printf(m, "dtb_node: %s\n", DEVINFO_DTB_PATH);
		if (of_property_read_string(fdt_node, "compatible", &buf) == 0)
			seq_printf(m, "compatible: %s\n", buf);
	}

	if (devinfo_pdev)
		res = platform_get_resource(devinfo_pdev, IORESOURCE_MEM, 0);
	else
		res = NULL;
	if (res) {
		seq_printf(m, "mmio_base: 0x%llx\n",
			   (unsigned long long)res->start);
		seq_printf(m, "mmio_size: 0x%llx\n",
			   (unsigned long long)(res->end - res->start + 1));
		seq_printf(m, "mmio: present\n");
	} else {
		seq_printf(m, "mmio: absent (no hardware registers)\n");
	}

	seq_printf(m, "efuse_base: 0x%08x\n", DEVINFO_EFUSE_BANK_BASE);
	seq_printf(m, "efuse_size: 0x%x\n", DEVINFO_EFUSE_BANK_SIZE);

	return 0;
}

static int devinfo_open(struct inode *inode, struct file *file)
{
	return single_open(file, devinfo_show, NULL);
}

static const struct proc_ops devinfo_proc_ops = {
	.proc_open = devinfo_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init devinfo_init(void)
{
	devinfo_entry = proc_create("mtk_devinfo", 0444, NULL,
				    &devinfo_proc_ops);
	if (!devinfo_entry)
		return -ENOMEM;

	devinfo_pdev = platform_device_register_simple("mtk-devinfo", -1,
						      &devinfo_res, 1);
	if (IS_ERR(devinfo_pdev)) {
		devinfo_pdev = NULL;
		pr_warn("nvmem_mtk_devinfo: platform device failed (%ld); "
			"continuing without MMIO\n", PTR_ERR(devinfo_pdev));
		return 0;
	}

	pr_info("nvmem_mtk_devinfo: /proc/mtk_devinfo registered (mmio)\n");
	return 0;
}

static void __exit devinfo_exit(void)
{
	proc_remove(devinfo_entry);
	if (devinfo_pdev) {
		platform_device_put(devinfo_pdev);
		devinfo_pdev = NULL;
	}
	pr_info("nvmem_mtk_devinfo: /proc/mtk_devinfo removed\n");
}

module_init(devinfo_init);
module_exit(devinfo_exit);
