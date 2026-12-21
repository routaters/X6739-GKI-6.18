// SPDX-License-Identifier: GPL-2.0-only
#include <linux/errno.h>
#include <linux/module.h>
#include <linux/notifier.h>
#include <linux/string.h>

#include "mtk_disp_notify.h"

static BLOCKING_NOTIFIER_HEAD(disp_notifier_list);
static BLOCKING_NOTIFIER_HEAD(disp_sub_notifier_list);

int mtk_disp_notifier_register(const char *source, struct notifier_block *nb)
{
	if (!nb)
		return -EINVAL;

	pr_info("mtk_disp_notify: register display notifier from %s\n",
		source ? source : "(null)");
	return blocking_notifier_chain_register(&disp_notifier_list, nb);
}
EXPORT_SYMBOL_GPL(mtk_disp_notifier_register);

int mtk_disp_notifier_unregister(struct notifier_block *nb)
{
	if (!nb)
		return -EINVAL;

	pr_info("mtk_disp_notify: unregister display notifier\n");
	return blocking_notifier_chain_unregister(&disp_notifier_list, nb);
}
EXPORT_SYMBOL_GPL(mtk_disp_notifier_unregister);

int mtk_disp_notifier_call_chain(unsigned long val, void *v)
{
	return blocking_notifier_call_chain(&disp_notifier_list, val, v);
}
EXPORT_SYMBOL_GPL(mtk_disp_notifier_call_chain);

int mtk_disp_sub_notifier_register(const char *source,
				   struct notifier_block *nb)
{
	if (!nb)
		return -EINVAL;

	pr_info("mtk_disp_notify: register sub-display notifier from %s\n",
		source ? source : "(null)");
	return blocking_notifier_chain_register(&disp_sub_notifier_list, nb);
}
EXPORT_SYMBOL_GPL(mtk_disp_sub_notifier_register);

int mtk_disp_sub_notifier_unregister(struct notifier_block *nb)
{
	if (!nb)
		return -EINVAL;

	pr_info("mtk_disp_notify: unregister sub-display notifier\n");
	return blocking_notifier_chain_unregister(&disp_sub_notifier_list, nb);
}
EXPORT_SYMBOL_GPL(mtk_disp_sub_notifier_unregister);

int mtk_disp_sub_notifier_call_chain(unsigned long val, void *v)
{
	return blocking_notifier_call_chain(&disp_sub_notifier_list, val, v);
}
EXPORT_SYMBOL_GPL(mtk_disp_sub_notifier_call_chain);

static int __init mtk_disp_notify_init(void)
{
	return 0;
}

static void __exit mtk_disp_notify_exit(void)
{
}

module_init(mtk_disp_notify_init);
module_exit(mtk_disp_notify_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("MediaTek");
MODULE_DESCRIPTION("MediaTek display notifier chain driver");
