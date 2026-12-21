// SPDX-License-Identifier: GPL-2.0-only
#include <linux/errno.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/notifier.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>

#include "charger_class.h"
#include "mtk_charger_algorithm_class.h"
#include "mtk_charger_framework.h"

static BLOCKING_NOTIFIER_HEAD(charger_event_chain);
static DEFINE_MUTEX(charger_framework_lock);
static unsigned long charger_event_count;

int mtk_charger_notify(unsigned long event, void *data)
{
	mutex_lock(&charger_framework_lock);
	charger_event_count++;
	mutex_unlock(&charger_framework_lock);
	return blocking_notifier_call_chain(&charger_event_chain, event, data);
}
EXPORT_SYMBOL_GPL(mtk_charger_notify);

int mtk_charger_register_notifier(struct notifier_block *nb)
{
	return nb ? blocking_notifier_chain_register(&charger_event_chain, nb) :
		-EINVAL;
}
EXPORT_SYMBOL_GPL(mtk_charger_register_notifier);

int mtk_charger_unregister_notifier(struct notifier_block *nb)
{
	return nb ? blocking_notifier_chain_unregister(&charger_event_chain, nb) :
		-EINVAL;
}
EXPORT_SYMBOL_GPL(mtk_charger_unregister_notifier);

static int charger_framework_show(struct seq_file *m, void *v)
{
	unsigned long count;

	mutex_lock(&charger_framework_lock);
	count = charger_event_count;
	mutex_unlock(&charger_framework_lock);
	seq_printf(m, "charger class: %s\ncharger algorithm class: %s\nevents: %lu\n",
		   "switching_charger", "charger_algorithm", count);
	return 0;
}

static int charger_framework_open(struct inode *inode, struct file *file)
{
	return single_open(file, charger_framework_show, NULL);
}

static const struct proc_ops charger_framework_proc_ops = {
	.proc_open = charger_framework_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init mtk_charger_framework_init(void)
{
	if (!proc_create("mtk_charger_framework", 0444, NULL,
			 &charger_framework_proc_ops))
		return -ENOMEM;
	return 0;
}

static void __exit mtk_charger_framework_exit(void)
{
	remove_proc_entry("mtk_charger_framework", NULL);
}

module_init(mtk_charger_framework_init);
module_exit(mtk_charger_framework_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("MediaTek");
MODULE_DESCRIPTION("MediaTek charging framework event coordinator");
