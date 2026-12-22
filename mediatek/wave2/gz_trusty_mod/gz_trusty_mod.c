// SPDX-License-Identifier: GPL-2.0-only
#include <linux/errno.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/string.h>
#include "gz_trusty_mod.h"

struct gz_trusty_entry {
	struct list_head node;
	const struct mtk_gz_trusty_provider *provider;
};

static DEFINE_MUTEX(gz_trusty_lock);
static LIST_HEAD(gz_trusty_providers);

int mtk_gz_trusty_provider_register(const struct mtk_gz_trusty_provider *provider)
{
	struct gz_trusty_entry *entry, *iter;

	if (!provider || !provider->name || !provider->invoke)
		return -EINVAL;
	entry = kzalloc(sizeof(*entry), GFP_KERNEL);
	if (!entry)
		return -ENOMEM;
	entry->provider = provider;
	mutex_lock(&gz_trusty_lock);
	list_for_each_entry(iter, &gz_trusty_providers, node) {
		if (!strcmp(iter->provider->name, provider->name)) {
			mutex_unlock(&gz_trusty_lock);
			kfree(entry);
			return -EEXIST;
		}
	}
	list_add_tail(&entry->node, &gz_trusty_providers);
	mutex_unlock(&gz_trusty_lock);
	return 0;
}
EXPORT_SYMBOL_GPL(mtk_gz_trusty_provider_register);

int mtk_gz_trusty_provider_unregister(const struct mtk_gz_trusty_provider *provider)
{
	struct gz_trusty_entry *entry;

	if (!provider)
		return -EINVAL;
	mutex_lock(&gz_trusty_lock);
	list_for_each_entry(entry, &gz_trusty_providers, node) {
		if (entry->provider == provider) {
			list_del(&entry->node);
			mutex_unlock(&gz_trusty_lock);
			kfree(entry);
			return 0;
		}
	}
	mutex_unlock(&gz_trusty_lock);
	return -ENOENT;
}
EXPORT_SYMBOL_GPL(mtk_gz_trusty_provider_unregister);

int mtk_gz_trusty_provider_query(const char *name,
				 const struct mtk_gz_trusty_provider **provider)
{
	struct gz_trusty_entry *entry;
	int ret = -ENODEV;

	if (!name || !provider)
		return -EINVAL;
	*provider = NULL;
	mutex_lock(&gz_trusty_lock);
	list_for_each_entry(entry, &gz_trusty_providers, node) {
		if (!strcmp(entry->provider->name, name)) {
			*provider = entry->provider;
			ret = 0;
			break;
		}
	}
	mutex_unlock(&gz_trusty_lock);
	return ret;
}
EXPORT_SYMBOL_GPL(mtk_gz_trusty_provider_query);

static int __init gz_trusty_mod_init(void)
{
	return 0;
}

static void __exit gz_trusty_mod_exit(void)
{
	struct gz_trusty_entry *entry, *next;

	mutex_lock(&gz_trusty_lock);
	list_for_each_entry_safe(entry, next, &gz_trusty_providers, node) {
		list_del(&entry->node);
		kfree(entry);
	}
	mutex_unlock(&gz_trusty_lock);
}
module_init(gz_trusty_mod_init);
module_exit(gz_trusty_mod_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Trusty and GenieZone provider bridge registry");
