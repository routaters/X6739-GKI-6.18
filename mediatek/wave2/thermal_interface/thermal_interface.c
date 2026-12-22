// SPDX-License-Identifier: GPL-2.0-only
#include <linux/errno.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/srcu.h>
#include <linux/slab.h>
#include <linux/string.h>
#include "thermal_interface.h"

struct thermal_entry {
	struct list_head node;
	const struct mtk_thermal_provider *provider;
};

static DEFINE_MUTEX(thermal_lock);
static LIST_HEAD(thermal_providers);
static struct srcu_struct thermal_srcu;

int mtk_thermal_provider_register(const struct mtk_thermal_provider *provider)
{
	struct thermal_entry *entry, *iter;

	if (!provider || !provider->name ||
	    (!provider->get_temperature && !provider->get_power_limit))
		return -EINVAL;
	entry = kzalloc(sizeof(*entry), GFP_KERNEL);
	if (!entry)
		return -ENOMEM;
	entry->provider = provider;
	mutex_lock(&thermal_lock);
	list_for_each_entry(iter, &thermal_providers, node) {
		if (!strcmp(iter->provider->name, provider->name)) {
			mutex_unlock(&thermal_lock);
			kfree(entry);
			return -EEXIST;
		}
	}
	list_add_tail(&entry->node, &thermal_providers);
	mutex_unlock(&thermal_lock);
	return 0;
}
EXPORT_SYMBOL_GPL(mtk_thermal_provider_register);

int mtk_thermal_provider_unregister(const struct mtk_thermal_provider *provider)
{
	struct thermal_entry *entry;

	if (!provider)
		return -EINVAL;
	mutex_lock(&thermal_lock);
	list_for_each_entry(entry, &thermal_providers, node) {
		if (entry->provider == provider) {
			list_del(&entry->node);
			mutex_unlock(&thermal_lock);
			synchronize_srcu(&thermal_srcu);
			kfree(entry);
			return 0;
		}
	}
	mutex_unlock(&thermal_lock);
	return -ENOENT;
}
EXPORT_SYMBOL_GPL(mtk_thermal_provider_unregister);

static int thermal_query(const char *name, bool temperature, void *value)
{
	struct thermal_entry *entry;
	const struct mtk_thermal_provider *provider = NULL;
	int idx, ret = -ENODEV;

	if (!name || !value)
		return -EINVAL;
	idx = srcu_read_lock(&thermal_srcu);
	mutex_lock(&thermal_lock);
	list_for_each_entry(entry, &thermal_providers, node) {
		if (!strcmp(entry->provider->name, name)) {
			provider = entry->provider;
			break;
		}
	}
	mutex_unlock(&thermal_lock);
	if (provider && temperature && provider->get_temperature)
		ret = provider->get_temperature(provider->context, value);
	else if (provider && !temperature && provider->get_power_limit)
		ret = provider->get_power_limit(provider->context, value);
	srcu_read_unlock(&thermal_srcu, idx);
	return ret;
}

int mtk_thermal_get_temperature(const char *name, int *millicelsius)
{
	return thermal_query(name, true, millicelsius);
}
EXPORT_SYMBOL_GPL(mtk_thermal_get_temperature);

int mtk_thermal_get_power_limit(const char *name, unsigned int *milliwatts)
{
	return thermal_query(name, false, milliwatts);
}
EXPORT_SYMBOL_GPL(mtk_thermal_get_power_limit);

static int __init thermal_interface_init(void)
{
	return init_srcu_struct(&thermal_srcu);
}

static void __exit thermal_interface_exit(void)
{
	struct thermal_entry *entry, *next;

	synchronize_srcu(&thermal_srcu);
	mutex_lock(&thermal_lock);
	list_for_each_entry_safe(entry, next, &thermal_providers, node) {
		list_del(&entry->node);
		kfree(entry);
	}
	mutex_unlock(&thermal_lock);
	cleanup_srcu_struct(&thermal_srcu);
}
module_init(thermal_interface_init);
module_exit(thermal_interface_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Thermal provider query and registration interface");
