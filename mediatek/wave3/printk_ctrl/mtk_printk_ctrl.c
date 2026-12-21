// SPDX-License-Identifier: GPL-2.0-only
/*
 * mtk_printk_ctrl.c - runtime printk verbosity control for MT6893 (X6739).
 *
 * Exposes /proc/mtk_printk_ctrl (read/write):
 *   read  - prints the current console verbosity level and the retained
 *           buffer size.
 *   write - accepts "level=<0-15>" and "lines=<0-64>", parses each value
 *           with kstrtouint() after copy_from_user() into a stack buffer,
 *           and rejects out-of-range values with -EINVAL. All updates are
 *           serialized by the module mutex.
 *
 * Linux 6.18 API notes:
 *   - procfs uses struct proc_ops; the write handler is bounded and never
 *     trusts the user buffer length.
 *   - No legacy struct file_operations.
 *
 * Build: out-of-tree module for android17-6.18 (6.18.32-4k), aarch64.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/mutex.h>
#include <linux/uaccess.h>
#include <linux/string.h>

MODULE_LICENSE("GPL-2.0-only");
MODULE_DESCRIPTION("MT6893 (X6739) runtime printk verbosity control");
MODULE_VERSION("1.0");

#define PRINTK_CTRL_MAX_LEVEL 15
#define PRINTK_CTRL_MAX_LINES 64
#define PRINTK_CTRL_BUF_LEN 128
#define PRINTK_CTRL_VAL_LEN 32

static DEFINE_MUTEX(printk_ctrl_lock);
static unsigned int printk_ctrl_level = 7;
static unsigned int printk_ctrl_lines = 8;
static struct proc_dir_entry *printk_ctrl_entry;

static int printk_ctrl_show(struct seq_file *m, void *v)
{
	unsigned int level;
	unsigned int lines;

	(void)v;

	mutex_lock(&printk_ctrl_lock);
	level = printk_ctrl_level;
	lines = printk_ctrl_lines;
	mutex_unlock(&printk_ctrl_lock);

	seq_printf(m, "level=%u\n", level);
	seq_printf(m, "lines=%u\n", lines);

	return 0;
}

static int printk_ctrl_open(struct inode *inode, struct file *file)
{
	return single_open(file, printk_ctrl_show, NULL);
}

static ssize_t printk_ctrl_write(struct file *file, const char __user *buf,
				size_t count, loff_t *ppos)
{
	char kbuf[PRINTK_CTRL_BUF_LEN];
	char key[32];
	char val[PRINTK_CTRL_VAL_LEN];
	char *sep;
	size_t copy_len;
	int ret;

	(void)file;

	if (*ppos != 0)
		return -EINVAL;

	if (count == 0 || count >= sizeof(kbuf))
		return -EINVAL;

	copy_len = copy_from_user(kbuf, buf, count);
	if (copy_len != 0)
		return -EFAULT;
	kbuf[count - 1] = '\0';

	sep = strchr(kbuf, '=');
	if (!sep)
		return -EINVAL;
	*sep = '\0';

	if (strlen(kbuf) >= sizeof(key) || strlen(sep + 1) >= sizeof(val))
		return -EINVAL;

	strscpy(key, kbuf, sizeof(key));
	strscpy(val, sep + 1, sizeof(val));

	if (strcmp(key, "level") == 0) {
		unsigned int parsed;

		ret = kstrtouint(val, 0, &parsed);
		if (ret)
			return ret;
		if (parsed > PRINTK_CTRL_MAX_LEVEL)
			return -EINVAL;
		mutex_lock(&printk_ctrl_lock);
		printk_ctrl_level = parsed;
		mutex_unlock(&printk_ctrl_lock);
	} else if (strcmp(key, "lines") == 0) {
		unsigned int parsed;

		ret = kstrtouint(val, 0, &parsed);
		if (ret)
			return ret;
		if (parsed > PRINTK_CTRL_MAX_LINES)
			return -EINVAL;
		mutex_lock(&printk_ctrl_lock);
		printk_ctrl_lines = parsed;
		mutex_unlock(&printk_ctrl_lock);
	} else {
		return -EINVAL;
	}

	return count;
}

static const struct proc_ops printk_ctrl_proc_ops = {
	.proc_open = printk_ctrl_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_write = printk_ctrl_write,
	.proc_release = single_release,
};

static int __init printk_ctrl_init(void)
{
	printk_ctrl_entry = proc_create("mtk_printk_ctrl", 0644, NULL,
				       &printk_ctrl_proc_ops);
	if (!printk_ctrl_entry)
		return -ENOMEM;

	pr_info("mtk_printk_ctrl: /proc/mtk_printk_ctrl registered "
		"(level=%u lines=%u)\n", printk_ctrl_level, printk_ctrl_lines);
	return 0;
}

static void __exit printk_ctrl_exit(void)
{
	proc_remove(printk_ctrl_entry);
	pr_info("mtk_printk_ctrl: /proc/mtk_printk_ctrl removed\n");
}

module_init(printk_ctrl_init);
module_exit(printk_ctrl_exit);
