// SPDX-License-Identifier: GPL-2.0-only
#include <linux/errno.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include "conninfra.h"

struct conninfra_entry {
	struct list_head node;
	const struct mtk_conninfra_provider *provider;
};

static DEFINE_MUTEX(conninfra_lock);
static LIST_HEAD(conninfra_providers);

int mtk_conninfra_provider_register(const struct mtk_conninfra_provider *provider)
{
	struct conninfra_entry *entry, *iter;

	if (!provider || provider->radio > MTK_CONNINFRA_GPS || !provider->get_status)
		return -EINVAL;
	entry = kzalloc(sizeof(*entry), GFP_KERNEL);
	if (!entry)
		return -ENOMEM;
	entry->provider = provider;
	mutex_lock(&conninfra_lock);
	list_for_each_entry(iter, &conninfra_providers, node) {
		if (iter->provider->radio == provider->radio) {
			mutex_unlock(&conninfra_lock);
			kfree(entry);
			return -EEXIST;
		}
	}
	list_add_tail(&entry->node, &conninfra_providers);
	mutex_unlock(&conninfra_lock);
	return 0;
}
EXPORT_SYMBOL_GPL(mtk_conninfra_provider_register);

int mtk_conninfra_provider_unregister(const struct mtk_conninfra_provider *provider)
{
	struct conninfra_entry *entry;

	if (!provider)
		return -EINVAL;
	mutex_lock(&conninfra_lock);
	list_for_each_entry(entry, &conninfra_providers, node) {
		if (entry->provider == provider) {
			list_del(&entry->node);
			mutex_unlock(&conninfra_lock);
			kfree(entry);
			return 0;
		}
	}
	mutex_unlock(&conninfra_lock);
	return -ENOENT;
}
EXPORT_SYMBOL_GPL(mtk_conninfra_provider_unregister);

int mtk_conninfra_get_status(enum mtk_conninfra_radio radio, bool *enabled)
{
	struct conninfra_entry *entry;
	int ret = -ENODEV;

	if (radio > MTK_CONNINFRA_GPS || !enabled)
		return -EINVAL;
	mutex_lock(&conninfra_lock);
	list_for_each_entry(entry, &conninfra_providers, node) {
		if (entry->provider->radio == radio) {
			ret = entry->provider->get_status(entry->provider->context, enabled);
			break;
		}
	}
	mutex_unlock(&conninfra_lock);
	return ret;
}
EXPORT_SYMBOL_GPL(mtk_conninfra_get_status);

static int __init conninfra_init(void)
{
	return 0;
}

static void __exit conninfra_exit(void)
{
	struct conninfra_entry *entry, *next;

	mutex_lock(&conninfra_lock);
	list_for_each_entry_safe(entry, next, &conninfra_providers, node) {
		list_del(&entry->node);
		kfree(entry);
	}
	mutex_unlock(&conninfra_lock);
}
module_init(conninfra_init);
module_exit(conninfra_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Connectivity radio status provider registry");
