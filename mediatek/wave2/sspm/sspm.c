// SPDX-License-Identifier: GPL-2.0-only
#include <linux/errno.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/string.h>
#include "sspm.h"

struct sspm_entry {
	struct list_head node;
	const struct mtk_sspm_endpoint *endpoint;
};

static DEFINE_MUTEX(sspm_lock);
static LIST_HEAD(sspm_endpoints);

int mtk_sspm_endpoint_register(const struct mtk_sspm_endpoint *endpoint)
{
	struct sspm_entry *entry, *iter;

	if (!endpoint || !endpoint->name || !endpoint->send)
		return -EINVAL;
	entry = kzalloc(sizeof(*entry), GFP_KERNEL);
	if (!entry)
		return -ENOMEM;
	entry->endpoint = endpoint;
	mutex_lock(&sspm_lock);
	list_for_each_entry(iter, &sspm_endpoints, node) {
		if (!strcmp(iter->endpoint->name, endpoint->name)) {
			mutex_unlock(&sspm_lock);
			kfree(entry);
			return -EEXIST;
		}
	}
	list_add_tail(&entry->node, &sspm_endpoints);
	mutex_unlock(&sspm_lock);
	return 0;
}
EXPORT_SYMBOL_GPL(mtk_sspm_endpoint_register);

int mtk_sspm_endpoint_unregister(const struct mtk_sspm_endpoint *endpoint)
{
	struct sspm_entry *entry;

	if (!endpoint)
		return -EINVAL;
	mutex_lock(&sspm_lock);
	list_for_each_entry(entry, &sspm_endpoints, node) {
		if (entry->endpoint == endpoint) {
			list_del(&entry->node);
			mutex_unlock(&sspm_lock);
			kfree(entry);
			return 0;
		}
	}
	mutex_unlock(&sspm_lock);
	return -ENOENT;
}
EXPORT_SYMBOL_GPL(mtk_sspm_endpoint_unregister);

int mtk_sspm_endpoint_query(const char *name,
			    const struct mtk_sspm_endpoint **endpoint)
{
	struct sspm_entry *entry;
	int ret = -ENODEV;

	if (!name || !endpoint)
		return -EINVAL;
	*endpoint = NULL;
	mutex_lock(&sspm_lock);
	list_for_each_entry(entry, &sspm_endpoints, node) {
		if (!strcmp(entry->endpoint->name, name)) {
			*endpoint = entry->endpoint;
			ret = 0;
			break;
		}
	}
	mutex_unlock(&sspm_lock);
	return ret;
}
EXPORT_SYMBOL_GPL(mtk_sspm_endpoint_query);

static int __init sspm_init(void)
{
	return 0;
}

static void __exit sspm_exit(void)
{
	struct sspm_entry *entry, *next;

	mutex_lock(&sspm_lock);
	list_for_each_entry_safe(entry, next, &sspm_endpoints, node) {
		list_del(&entry->node);
		kfree(entry);
	}
	mutex_unlock(&sspm_lock);
}
module_init(sspm_init);
module_exit(sspm_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("SSPM mailbox and IPI endpoint registry");
