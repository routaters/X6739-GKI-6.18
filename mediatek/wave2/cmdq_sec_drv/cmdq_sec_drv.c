// SPDX-License-Identifier: GPL-2.0-only
#include <linux/errno.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/string.h>
#include "cmdq_sec_drv.h"

struct cmdq_sec_entry {
	struct list_head node;
	const struct mtk_cmdq_sec_provider *provider;
};

static DEFINE_MUTEX(cmdq_sec_lock);
static LIST_HEAD(cmdq_sec_providers);

int mtk_cmdq_sec_provider_register(const struct mtk_cmdq_sec_provider *provider)
{
	struct cmdq_sec_entry *entry, *iter;

	if (!provider || !provider->name || !provider->open_session ||
	    !provider->close_session)
		return -EINVAL;
	entry = kzalloc(sizeof(*entry), GFP_KERNEL);
	if (!entry)
		return -ENOMEM;
	entry->provider = provider;
	mutex_lock(&cmdq_sec_lock);
	list_for_each_entry(iter, &cmdq_sec_providers, node) {
		if (!strcmp(iter->provider->name, provider->name)) {
			mutex_unlock(&cmdq_sec_lock);
			kfree(entry);
			return -EEXIST;
		}
	}
	list_add_tail(&entry->node, &cmdq_sec_providers);
	mutex_unlock(&cmdq_sec_lock);
	return 0;
}
EXPORT_SYMBOL_GPL(mtk_cmdq_sec_provider_register);

int mtk_cmdq_sec_provider_unregister(const struct mtk_cmdq_sec_provider *provider)
{
	struct cmdq_sec_entry *entry;

	if (!provider)
		return -EINVAL;
	mutex_lock(&cmdq_sec_lock);
	list_for_each_entry(entry, &cmdq_sec_providers, node) {
		if (entry->provider == provider) {
			list_del(&entry->node);
			mutex_unlock(&cmdq_sec_lock);
			kfree(entry);
			return 0;
		}
	}
	mutex_unlock(&cmdq_sec_lock);
	return -ENOENT;
}
EXPORT_SYMBOL_GPL(mtk_cmdq_sec_provider_unregister);

int mtk_cmdq_sec_provider_query(const char *name,
				const struct mtk_cmdq_sec_provider **provider)
{
	struct cmdq_sec_entry *entry;
	int ret = -ENODEV;

	if (!name || !provider)
		return -EINVAL;
	*provider = NULL;
	mutex_lock(&cmdq_sec_lock);
	list_for_each_entry(entry, &cmdq_sec_providers, node) {
		if (!strcmp(entry->provider->name, name)) {
			*provider = entry->provider;
			ret = 0;
			break;
		}
	}
	mutex_unlock(&cmdq_sec_lock);
	return ret;
}
EXPORT_SYMBOL_GPL(mtk_cmdq_sec_provider_query);

static int __init cmdq_sec_drv_init(void)
{
	return 0;
}

static void __exit cmdq_sec_drv_exit(void)
{
	struct cmdq_sec_entry *entry, *next;

	mutex_lock(&cmdq_sec_lock);
	list_for_each_entry_safe(entry, next, &cmdq_sec_providers, node) {
		list_del(&entry->node);
		kfree(entry);
	}
	mutex_unlock(&cmdq_sec_lock);
}
module_init(cmdq_sec_drv_init);
module_exit(cmdq_sec_drv_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Secure CMDQ session provider registry interface");
