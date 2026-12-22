// SPDX-License-Identifier: GPL-2.0-only
#include <linux/errno.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/string.h>
#include "mtk_sec_heap.h"

struct sec_heap_entry {
	struct list_head node;
	const struct mtk_sec_heap_provider *provider;
};

static DEFINE_MUTEX(sec_heap_lock);
static LIST_HEAD(sec_heap_providers);

int mtk_sec_heap_provider_register(const struct mtk_sec_heap_provider *provider)
{
	struct sec_heap_entry *entry, *iter;

	if (!provider || !provider->name || !provider->query)
		return -EINVAL;
	entry = kzalloc(sizeof(*entry), GFP_KERNEL);
	if (!entry)
		return -ENOMEM;
	entry->provider = provider;
	mutex_lock(&sec_heap_lock);
	list_for_each_entry(iter, &sec_heap_providers, node) {
		if (!strcmp(iter->provider->name, provider->name)) {
			mutex_unlock(&sec_heap_lock);
			kfree(entry);
			return -EEXIST;
		}
	}
	list_add_tail(&entry->node, &sec_heap_providers);
	mutex_unlock(&sec_heap_lock);
	return 0;
}
EXPORT_SYMBOL_GPL(mtk_sec_heap_provider_register);

int mtk_sec_heap_provider_unregister(const struct mtk_sec_heap_provider *provider)
{
	struct sec_heap_entry *entry;

	if (!provider)
		return -EINVAL;
	mutex_lock(&sec_heap_lock);
	list_for_each_entry(entry, &sec_heap_providers, node) {
		if (entry->provider == provider) {
			list_del(&entry->node);
			mutex_unlock(&sec_heap_lock);
			kfree(entry);
			return 0;
		}
	}
	mutex_unlock(&sec_heap_lock);
	return -ENOENT;
}
EXPORT_SYMBOL_GPL(mtk_sec_heap_provider_unregister);

int mtk_sec_heap_provider_query(const char *name, unsigned int *capabilities)
{
	struct sec_heap_entry *entry;
	int ret = -ENODEV;

	if (!name || !capabilities)
		return -EINVAL;
	mutex_lock(&sec_heap_lock);
	list_for_each_entry(entry, &sec_heap_providers, node) {
		if (!strcmp(entry->provider->name, name)) {
			ret = entry->provider->query(entry->provider->context, capabilities);
			break;
		}
	}
	mutex_unlock(&sec_heap_lock);
	return ret;
}
EXPORT_SYMBOL_GPL(mtk_sec_heap_provider_query);

static int __init mtk_sec_heap_init(void)
{
	return 0;
}

static void __exit mtk_sec_heap_exit(void)
{
	struct sec_heap_entry *entry, *next;

	mutex_lock(&sec_heap_lock);
	list_for_each_entry_safe(entry, next, &sec_heap_providers, node) {
		list_del(&entry->node);
		kfree(entry);
	}
	mutex_unlock(&sec_heap_lock);
}
module_init(mtk_sec_heap_init);
module_exit(mtk_sec_heap_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Secure heap provider registry; no DMA allocation");
