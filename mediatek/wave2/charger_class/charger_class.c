// SPDX-License-Identifier: GPL-2.0-only
#include <linux/errno.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/string.h>

#include "charger_class.h"

static struct class *charger_class;

static void charger_device_release(struct device *dev)
{
	struct charger_device *chg_dev = container_of(dev, struct charger_device, dev);

	cleanup_srcu_struct(&chg_dev->evt_nh.srcu);
	kfree(chg_dev);
}

static struct charger_device *to_charger_device(struct device *dev)
{
	return container_of(dev, struct charger_device, dev);
}

struct charger_device *charger_device_register(const char *name,
		struct device *parent, void *devdata,
		const struct charger_ops *ops,
		const struct charger_properties *props)
{
	struct charger_device *chg_dev;
	int ret;

	if (!name || !ops)
		return ERR_PTR(-EINVAL);
	if (!charger_class)
		return ERR_PTR(-ENODEV);

	chg_dev = kzalloc(sizeof(*chg_dev), GFP_KERNEL);
	if (!chg_dev)
		return ERR_PTR(-ENOMEM);

	chg_dev->ops = ops;
	chg_dev->driver_data = devdata;
	if (props)
		chg_dev->props = *props;
	mutex_init(&chg_dev->ops_lock);
	SRCU_INIT_NOTIFIER_HEAD(&chg_dev->evt_nh);
	chg_dev->dev.class = charger_class;
	chg_dev->dev.parent = parent;
	chg_dev->dev.release = charger_device_release;
	chg_dev->dev.init_name = name;
	ret = device_register(&chg_dev->dev);
	if (ret) {
		put_device(&chg_dev->dev);
		return ERR_PTR(ret);
	}

	return chg_dev;
}
EXPORT_SYMBOL_GPL(charger_device_register);

void charger_device_unregister(struct charger_device *chg_dev)
{
	if (chg_dev)
		device_unregister(&chg_dev->dev);
}
EXPORT_SYMBOL_GPL(charger_device_unregister);

struct charger_device *get_charger_by_name(const char *name)
{
	struct device *dev;

	if (!name || !charger_class)
		return NULL;
	dev = class_find_device_by_name(charger_class, name);
	if (!dev)
		return NULL;

	return to_charger_device(dev);
}
EXPORT_SYMBOL_GPL(get_charger_by_name);

void *charger_dev_get_drvdata(const struct charger_device *chg_dev)
{
	return chg_dev ? chg_dev->driver_data : NULL;
}
EXPORT_SYMBOL_GPL(charger_dev_get_drvdata);

int register_charger_device_notifier(struct charger_device *chg_dev,
		struct notifier_block *nb)
{
	if (!chg_dev || !nb)
		return -EINVAL;
	return srcu_notifier_chain_register(&chg_dev->evt_nh, nb);
}
EXPORT_SYMBOL_GPL(register_charger_device_notifier);

int unregister_charger_device_notifier(struct charger_device *chg_dev,
		struct notifier_block *nb)
{
	if (!chg_dev || !nb)
		return -EINVAL;
	return srcu_notifier_chain_unregister(&chg_dev->evt_nh, nb);
}
EXPORT_SYMBOL_GPL(unregister_charger_device_notifier);

int charger_dev_notify(struct charger_device *chg_dev, int event)
{
	if (!chg_dev)
		return -EINVAL;
	return srcu_notifier_call_chain(&chg_dev->evt_nh, event, chg_dev);
}
EXPORT_SYMBOL_GPL(charger_dev_notify);

int charger_dev_enable(struct charger_device *chg_dev, bool en)
{
	int ret;

	if (!chg_dev || !chg_dev->ops)
		return -EINVAL;
	if (!chg_dev->ops->enable)
		return -ENOTSUPP;
	mutex_lock(&chg_dev->ops_lock);
	ret = chg_dev->ops->enable(chg_dev, en);
	mutex_unlock(&chg_dev->ops_lock);
	return ret;
}
EXPORT_SYMBOL_GPL(charger_dev_enable);

int charger_dev_is_enabled(struct charger_device *chg_dev, bool *en)
{
	int ret;

	if (!chg_dev || !en || !chg_dev->ops)
		return -EINVAL;
	if (!chg_dev->ops->is_enabled)
		return -ENOTSUPP;
	mutex_lock(&chg_dev->ops_lock);
	ret = chg_dev->ops->is_enabled(chg_dev, en);
	mutex_unlock(&chg_dev->ops_lock);
	return ret;
}
EXPORT_SYMBOL_GPL(charger_dev_is_enabled);

int charger_dev_set_charging_current(struct charger_device *chg_dev, u32 uA)
{
	int ret;

	if (!chg_dev || !chg_dev->ops)
		return -EINVAL;
	if (!chg_dev->ops->set_charging_current)
		return -ENOTSUPP;
	mutex_lock(&chg_dev->ops_lock);
	ret = chg_dev->ops->set_charging_current(chg_dev, uA);
	mutex_unlock(&chg_dev->ops_lock);
	return ret;
}
EXPORT_SYMBOL_GPL(charger_dev_set_charging_current);

int charger_dev_get_charging_current(struct charger_device *chg_dev, u32 *uA)
{
	int ret;

	if (!chg_dev || !uA || !chg_dev->ops)
		return -EINVAL;
	if (!chg_dev->ops->get_charging_current)
		return -ENOTSUPP;
	mutex_lock(&chg_dev->ops_lock);
	ret = chg_dev->ops->get_charging_current(chg_dev, uA);
	mutex_unlock(&chg_dev->ops_lock);
	return ret;
}
EXPORT_SYMBOL_GPL(charger_dev_get_charging_current);

int charger_dev_set_input_current(struct charger_device *chg_dev, u32 uA)
{
	int ret;

	if (!chg_dev || !chg_dev->ops)
		return -EINVAL;
	if (!chg_dev->ops->set_input_current)
		return -ENOTSUPP;
	mutex_lock(&chg_dev->ops_lock);
	ret = chg_dev->ops->set_input_current(chg_dev, uA);
	mutex_unlock(&chg_dev->ops_lock);
	return ret;
}
EXPORT_SYMBOL_GPL(charger_dev_set_input_current);

int charger_dev_get_input_current(struct charger_device *chg_dev, u32 *uA)
{
	int ret;

	if (!chg_dev || !uA || !chg_dev->ops)
		return -EINVAL;
	if (!chg_dev->ops->get_input_current)
		return -ENOTSUPP;
	mutex_lock(&chg_dev->ops_lock);
	ret = chg_dev->ops->get_input_current(chg_dev, uA);
	mutex_unlock(&chg_dev->ops_lock);
	return ret;
}
EXPORT_SYMBOL_GPL(charger_dev_get_input_current);

int charger_dev_kick_wdt(struct charger_device *chg_dev)
{
	int ret;

	if (!chg_dev || !chg_dev->ops)
		return -EINVAL;
	if (!chg_dev->ops->kick_wdt)
		return -ENOTSUPP;
	mutex_lock(&chg_dev->ops_lock);
	ret = chg_dev->ops->kick_wdt(chg_dev);
	mutex_unlock(&chg_dev->ops_lock);
	return ret;
}
EXPORT_SYMBOL_GPL(charger_dev_kick_wdt);

int charger_dev_enable_otg(struct charger_device *chg_dev, bool en)
{
	int ret;

	if (!chg_dev || !chg_dev->ops)
		return -EINVAL;
	if (!chg_dev->ops->enable_otg)
		return -ENOTSUPP;
	mutex_lock(&chg_dev->ops_lock);
	ret = chg_dev->ops->enable_otg(chg_dev, en);
	mutex_unlock(&chg_dev->ops_lock);
	return ret;
}
EXPORT_SYMBOL_GPL(charger_dev_enable_otg);

static int __init charger_class_init(void)
{
	charger_class = class_create("switching_charger");
	if (IS_ERR(charger_class)) {
		int ret = PTR_ERR(charger_class);

		charger_class = NULL;
		return ret;
	}
	return 0;
}

static void __exit charger_class_exit(void)
{
	if (charger_class)
		class_destroy(charger_class);
}

module_init(charger_class_init);
module_exit(charger_class_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("MediaTek");
MODULE_DESCRIPTION("MediaTek charger device class registry");
