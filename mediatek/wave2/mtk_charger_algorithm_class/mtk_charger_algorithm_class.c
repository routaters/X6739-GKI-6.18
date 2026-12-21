// SPDX-License-Identifier: GPL-2.0-only
#include <linux/errno.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/string.h>

#include "mtk_charger_algorithm_class.h"

static struct class *charger_algorithm_class;

static void chg_alg_release(struct device *dev)
{
	struct chg_alg_device *alg = container_of(dev, struct chg_alg_device, dev);

	cleanup_srcu_struct(&alg->evt_nh.srcu);
	kfree(alg);
}

struct chg_alg_device *chg_alg_device_register(const char *name,
		struct device *parent, void *data)
{
	struct chg_alg_device *alg;
	int ret;

	if (!name || !charger_algorithm_class)
		return ERR_PTR(!name ? -EINVAL : -ENODEV);
	alg = kzalloc(sizeof(*alg), GFP_KERNEL);
	if (!alg)
		return ERR_PTR(-ENOMEM);
	srcu_init_notifier_head(&alg->evt_nh);
	alg->dev.class = charger_algorithm_class;
	alg->dev.parent = parent;
	alg->dev.release = chg_alg_release;
	ret = dev_set_name(&alg->dev, "%s", name);
	if (ret) {
		put_device(&alg->dev);
		return ERR_PTR(ret);
	}
	dev_set_drvdata(&alg->dev, data);
	ret = device_register(&alg->dev);
	if (ret) {
		put_device(&alg->dev);
		return ERR_PTR(ret);
	}
	return alg;
}
EXPORT_SYMBOL_GPL(chg_alg_device_register);

void chg_alg_device_unregister(struct chg_alg_device *alg)
{
	if (alg)
		device_unregister(&alg->dev);
}
EXPORT_SYMBOL_GPL(chg_alg_device_unregister);

struct chg_alg_device *get_chg_alg_by_name(const char *name)
{
	struct device *dev;

	if (!name || !charger_algorithm_class)
		return NULL;
	dev = class_find_device_by_name(charger_algorithm_class, name);
	return dev ? container_of(dev, struct chg_alg_device, dev) : NULL;
}
EXPORT_SYMBOL_GPL(get_chg_alg_by_name);

int register_chg_alg_notifier(struct chg_alg_device *alg,
		struct notifier_block *nb)
{
	return (!alg || !nb) ? -EINVAL :
		srcu_notifier_chain_register(&alg->evt_nh, nb);
}
EXPORT_SYMBOL_GPL(register_chg_alg_notifier);

int unregister_chg_alg_notifier(struct chg_alg_device *alg,
		struct notifier_block *nb)
{
	return (!alg || !nb) ? -EINVAL :
		srcu_notifier_chain_unregister(&alg->evt_nh, nb);
}
EXPORT_SYMBOL_GPL(unregister_chg_alg_notifier);

static int __init chg_alg_class_init(void)
{
	charger_algorithm_class = class_create("charger_algorithm");
	if (IS_ERR(charger_algorithm_class)) {
		int ret = PTR_ERR(charger_algorithm_class);

		charger_algorithm_class = NULL;
		return ret;
	}
	return 0;
}

static void __exit chg_alg_class_exit(void)
{
	if (charger_algorithm_class)
		class_destroy(charger_algorithm_class);
}

module_init(chg_alg_class_init);
module_exit(chg_alg_class_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("MediaTek");
MODULE_DESCRIPTION("MediaTek charger algorithm device class");
