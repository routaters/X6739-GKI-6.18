// SPDX-License-Identifier: GPL-2.0-only
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/spinlock.h>
#include <linux/timekeeping.h>
#include <linux/vmalloc.h>

#include "transsion_tranlog.h"

#define TRANLOG_BUFFER_SIZE SZ_16K
#define TRANLOG_LINE_SIZE 192
#define TRANLOG_LINES (TRANLOG_BUFFER_SIZE / TRANLOG_LINE_SIZE)

static char *tranlog_buffer;
static unsigned int tranlog_head;
static unsigned int tranlog_count;
static DEFINE_SPINLOCK(tranlog_lock);

int tranlog_write(const char *tag, const char *fmt, ...)
{
	va_list args;
	unsigned long flags;
	unsigned int slot;
	char line[TRANLOG_LINE_SIZE];
	int len;

	if (!tag || !fmt)
		return -EINVAL;
	va_start(args, fmt);
	len = vscnprintf(line, sizeof(line), fmt, args);
	va_end(args);

	spin_lock_irqsave(&tranlog_lock, flags);
	slot = tranlog_head;
	scnprintf(tranlog_buffer + slot * TRANLOG_LINE_SIZE,
		  TRANLOG_LINE_SIZE, "[%llu] %s: %s\n",
		  ktime_get_real_seconds(), tag, line);
	tranlog_head = (tranlog_head + 1) % TRANLOG_LINES;
	if (tranlog_count < TRANLOG_LINES)
		tranlog_count++;
	spin_unlock_irqrestore(&tranlog_lock, flags);
	return len;
}
EXPORT_SYMBOL_GPL(tranlog_write);

static int tranlog_show(struct seq_file *m, void *v)
{
	unsigned long flags;
	unsigned int i;
	unsigned int first;
	unsigned int count;
	char *snapshot;

	snapshot = kmalloc(TRANLOG_BUFFER_SIZE, GFP_KERNEL);
	if (!snapshot)
		return -ENOMEM;

	spin_lock_irqsave(&tranlog_lock, flags);
	count = tranlog_count;
	first = (tranlog_head + TRANLOG_LINES - count) % TRANLOG_LINES;
	for (i = 0; i < count; i++)
		memcpy(snapshot + i * TRANLOG_LINE_SIZE,
		       tranlog_buffer +
		       ((first + i) % TRANLOG_LINES) * TRANLOG_LINE_SIZE,
		       TRANLOG_LINE_SIZE);
	spin_unlock_irqrestore(&tranlog_lock, flags);
	for (i = 0; i < count; i++)
		seq_puts(m, snapshot + i * TRANLOG_LINE_SIZE);
	kfree(snapshot);
	return 0;
}

static int tranlog_open(struct inode *inode, struct file *file)
{
	return single_open(file, tranlog_show, NULL);
}

static const struct proc_ops tranlog_proc_ops = {
	.proc_open = tranlog_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init transsion_tranlog_init(void)
{
	tranlog_buffer = vzalloc(TRANLOG_BUFFER_SIZE);
	if (!tranlog_buffer)
		return -ENOMEM;
	if (!proc_create("tranlog", 0444, NULL, &tranlog_proc_ops)) {
		vfree(tranlog_buffer);
		tranlog_buffer = NULL;
		return -ENOMEM;
	}
	return 0;
}

static void __exit transsion_tranlog_exit(void)
{
	remove_proc_entry("tranlog", NULL);
	vfree(tranlog_buffer);
}

module_init(transsion_tranlog_init);
module_exit(transsion_tranlog_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Transsion");
MODULE_DESCRIPTION("Transsion ring-buffer diagnostic logger");
