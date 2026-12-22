// SPDX-License-Identifier: GPL-2.0-only
#include <linux/fs.h>
#include <linux/module.h>
#include <linux/notifier.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/slab.h>
#include <linux/spinlock.h>
#include <linux/string.h>
#include <linux/uaccess.h>

#include "ccci_util_lib.h"

#define CCCI_LOG_LINES 64
#define CCCI_LOG_LEN 128
#define CCCI_MD_MAX 16

struct ccci_log_entry {
	int md_id;
	char text[CCCI_LOG_LEN];
};

static struct ccci_log_entry log_ring[CCCI_LOG_LINES];
static unsigned int log_head;
static DEFINE_SPINLOCK(log_lock);
static int md_states[CCCI_MD_MAX];
static BLOCKING_NOTIFIER_HEAD(ccci_util_notifier_chain);

int ccci_util_fo_get_md_enable(int md_id)
{
	return md_id >= 0 && md_id < CCCI_MD_MAX;
}
EXPORT_SYMBOL_GPL(ccci_util_fo_get_md_enable);

int ccci_util_get_md_state(int md_id)
{
	unsigned long flags;
	int state;

	if (md_id < 0 || md_id >= CCCI_MD_MAX)
		return -EINVAL;
	spin_lock_irqsave(&log_lock, flags);
	state = md_states[md_id];
	spin_unlock_irqrestore(&log_lock, flags);
	return state;
}
EXPORT_SYMBOL_GPL(ccci_util_get_md_state);

int ccci_util_set_md_state(int md_id, int state)
{
	unsigned long flags;

	if (md_id < 0 || md_id >= CCCI_MD_MAX)
		return -EINVAL;
	spin_lock_irqsave(&log_lock, flags);
	md_states[md_id] = state;
	spin_unlock_irqrestore(&log_lock, flags);
	return 0;
}
EXPORT_SYMBOL_GPL(ccci_util_set_md_state);

void ccci_util_log_msg(int md_id, const char *fmt, ...)
{
	va_list args;
	unsigned long flags;
	struct ccci_log_entry *entry;

	spin_lock_irqsave(&log_lock, flags);
	entry = &log_ring[log_head++ % CCCI_LOG_LINES];
	entry->md_id = md_id;
	va_start(args, fmt);
	vscnprintf(entry->text, sizeof(entry->text), fmt, args);
	va_end(args);
	spin_unlock_irqrestore(&log_lock, flags);
}
EXPORT_SYMBOL_GPL(ccci_util_log_msg);

static int ccci_util_log_show(struct seq_file *m, void *v)
{
	struct ccci_log_entry *snapshot;
	unsigned long flags;
	unsigned int i, count;
	const size_t buf_size = sizeof(*snapshot) * CCCI_LOG_LINES;

	snapshot = kzalloc(buf_size, GFP_KERNEL);
	if (!snapshot)
		return -ENOMEM;

	spin_lock_irqsave(&log_lock, flags);
	count = min(log_head, (unsigned int)CCCI_LOG_LINES);
	for (i = 0; i < count; i++)
		snapshot[i] = log_ring[(log_head - count + i) % CCCI_LOG_LINES];
	spin_unlock_irqrestore(&log_lock, flags);
	for (i = 0; i < count; i++)
		seq_printf(m, "md%d: %s\n", snapshot[i].md_id, snapshot[i].text);
	kfree(snapshot);
	return 0;
}

static int ccci_util_log_open(struct inode *inode, struct file *file)
{
	return single_open(file, ccci_util_log_show, NULL);
}

static const struct proc_ops ccci_util_proc_ops = {
	.proc_open = ccci_util_log_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

int ccci_util_register_notifier(struct notifier_block *nb)
{
	return nb ? blocking_notifier_chain_register(&ccci_util_notifier_chain, nb) : -EINVAL;
}
EXPORT_SYMBOL_GPL(ccci_util_register_notifier);

int ccci_util_unregister_notifier(struct notifier_block *nb)
{
	return nb ? blocking_notifier_chain_unregister(&ccci_util_notifier_chain, nb) : -EINVAL;
}
EXPORT_SYMBOL_GPL(ccci_util_unregister_notifier);

static struct proc_dir_entry *ccci_util_proc_entry;

static int __init ccci_util_lib_init(void)
{
	ccci_util_proc_entry = proc_create("ccci_util_lib", 0444, NULL,
					   &ccci_util_proc_ops);
	return ccci_util_proc_entry ? 0 : -ENOMEM;
}

static void __exit ccci_util_lib_exit(void)
{
	proc_remove(ccci_util_proc_entry);
}

module_init(ccci_util_lib_init);
module_exit(ccci_util_lib_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("MediaTek");
MODULE_DESCRIPTION("MediaTek CCCI utility helper library");
