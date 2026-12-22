// SPDX-License-Identifier: GPL-2.0-only
#include <linux/device.h>
#include <linux/errno.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/srcu.h>
#include "adapter_class.h"

static struct class *adapter_class;

static void adapter_release(struct device *dev)
{
	struct adapter_device *adapter = container_of(dev, struct adapter_device, dev);

	cleanup_srcu_struct(&adapter->evt_nh.srcu);
	kfree(adapter);
}

struct adapter_device *adapter_device_register(const char *name, struct device *parent, void *drvdata)
{
	struct adapter_device *adapter;
	int ret;

	if (!adapter_class || !name)
		return ERR_PTR(-EINVAL);
	adapter = kzalloc(sizeof(*adapter), GFP_KERNEL);
	if (!adapter)
		return ERR_PTR(-ENOMEM);
	srcu_init_notifier_head(&adapter->evt_nh);
	device_initialize(&adapter->dev);
	adapter->dev.class = adapter_class;
	adapter->dev.parent = parent;
	adapter->dev.release = adapter_release;
	dev_set_drvdata(&adapter->dev, drvdata);
	ret = dev_set_name(&adapter->dev, "%s", name);
	if (!ret)
		ret = device_add(&adapter->dev);
	if (ret) {
		put_device(&adapter->dev);
		return ERR_PTR(ret);
	}
	return adapter;
}
EXPORT_SYMBOL_GPL(adapter_device_register);

void adapter_device_unregister(struct adapter_device *adapter)
{
	if (adapter)
		device_unregister(&adapter->dev);
}
EXPORT_SYMBOL_GPL(adapter_device_unregister);

struct adapter_device *get_adapter_by_name(const char *name)
{
	struct device *dev;

	if (!adapter_class || !name)
		return ERR_PTR(-EINVAL);
	dev = class_find_device_by_name(adapter_class, name);
	return dev ? container_of(dev, struct adapter_device, dev) : ERR_PTR(-ENODEV);
}
EXPORT_SYMBOL_GPL(get_adapter_by_name);

void *adapter_dev_get_drvdata(struct adapter_device *adapter)
{
	return adapter ? dev_get_drvdata(&adapter->dev) : NULL;
}
EXPORT_SYMBOL_GPL(adapter_dev_get_drvdata);

int adapter_register_notifier(struct adapter_device *adapter, struct notifier_block *nb)
{
	return adapter && nb ? srcu_notifier_chain_register(&adapter->evt_nh, nb) : -EINVAL;
}
EXPORT_SYMBOL_GPL(adapter_register_notifier);

int adapter_unregister_notifier(struct adapter_device *adapter, struct notifier_block *nb)
{
	return adapter && nb ? srcu_notifier_chain_unregister(&adapter->evt_nh, nb) : -EINVAL;
}
EXPORT_SYMBOL_GPL(adapter_unregister_notifier);

static int __init adapter_class_init(void)
{
	adapter_class = class_create("Charging_Adapter");
	return IS_ERR(adapter_class) ? PTR_ERR(adapter_class) : 0;
}
static void __exit adapter_class_exit(void)
{
	class_destroy(adapter_class);
}
module_init(adapter_class_init);
module_exit(adapter_class_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("MediaTek");
MODULE_DESCRIPTION("MediaTek charging adapter device class");
