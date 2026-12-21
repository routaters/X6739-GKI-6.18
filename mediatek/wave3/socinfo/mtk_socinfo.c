// SPDX-License-Identifier: GPL-2.0-only
/*
 * mtk_socinfo.c - MT6893 / X6739 SoC metadata helper
 *
 * Exposes /proc/mtk_socinfo: a static, read-only description of the SoC
 * family and device variant this kernel image targets, including the boot
 * platform identifier, page size and kernel release/version strings.
 *
 * Linux 6.18 API notes:
 *   - procfs uses struct proc_ops and single_open(); no legacy
 *     struct file_operations.
 *   - No hardware access and no device-tree dependency, so the module loads
 *     and serves on any kernel configuration without special hardware.
 *
 * Build: out-of-tree module for android17-6.18 (6.18.32-4k), aarch64.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/string.h>
#include <linux/utsname.h>

MODULE_LICENSE("GPL-2.0-only");
MODULE_DESCRIPTION("MT6893 (X6739) SoC metadata /proc helper");
MODULE_VERSION("1.0");

#define SOCINFO_BUF_LEN 512

static struct proc_dir_entry *socinfo_entry;

static int socinfo_show(struct seq_file *m, void *v)
{
	const struct new_utsname *uts;
	char buf[SOCINFO_BUF_LEN];

	(void)v;

	uts = &init_uts_ns.name;
	scnprintf(buf, sizeof(buf),
			"soc: mt6893\n"
			"device: X6739\n"
			"family: MT6893\n"
			"platform: mt6893-x6739\n"
			"page_size: 4096\n"
			"release: %s\n"
			"version: %s\n"
			"machine: %s\n",
			uts->release, uts->version, uts->machine);

	seq_printf(m, "%s", buf);

	return 0;
}

static int socinfo_open(struct inode *inode, struct file *file)
{
	return single_open(file, socinfo_show, NULL);
}

static const struct proc_ops socinfo_proc_ops = {
	.proc_open = socinfo_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init socinfo_init(void)
{
	socinfo_entry = proc_create("mtk_socinfo", 0444, NULL,
				   &socinfo_proc_ops);
	if (!socinfo_entry)
		return -ENOMEM;

	pr_info("mtk_socinfo: /proc/mtk_socinfo registered\n");
	return 0;
}

static void __exit socinfo_exit(void)
{
	proc_remove(socinfo_entry);
	pr_info("mtk_socinfo: /proc/mtk_socinfo removed\n");
}

module_init(socinfo_init);
module_exit(socinfo_exit);
