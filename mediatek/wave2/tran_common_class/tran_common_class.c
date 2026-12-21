// SPDX-License-Identifier: GPL-2.0-only
#include <linux/errno.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/string.h>

#include "tran_common_class.h"

static struct class *tran_common_class;

static void tran_common_release(struct device *dev)
{
	struct tran_common_device *tdev =
		container_of(dev, struct tran_common_device, dev);

	cleanup_srcu_struct(&tdev->evt_nh.srcu);
	kfree(tdev);
}

struct tran_common_device *tran_common_device_register(const char *name,
		struct device *parent, void *data)
{
	struct tran_common_device *tdev;
	int ret;

	if (!name || !tran_common_class)
		return ERR_PTR(!name ? -EINVAL : -ENODEV);
	tdev = kzalloc(sizeof(*tdev), GFP_KERNEL);
	if (!tdev)
		return ERR_PTR(-ENOMEM);
	srcu_init_notifier_head(&tdev->evt_nh);
	tdev->dev.class = tran_common_class;
	tdev->dev.parent = parent;
	tdev->dev.release = tran_common_release;
	ret = dev_set_name(&tdev->dev, "%s", name);
	if (ret) {
		put_device(&tdev->dev);
		return ERR_PTR(ret);
	}
	dev_set_drvdata(&tdev->dev, data);
	ret = device_register(&tdev->dev);
	if (ret) {
		put_device(&tdev->dev);
		return ERR_PTR(ret);
	}
	return tdev;
}
EXPORT_SYMBOL_GPL(tran_common_device_register);

void tran_common_device_unregister(struct tran_common_device *tdev)
{
	if (tdev)
		device_unregister(&tdev->dev);
}
EXPORT_SYMBOL_GPL(tran_common_device_unregister);

struct tran_common_device *get_tran_common_by_name(const char *name)
{
	struct device *dev;

	if (!name || !tran_common_class)
		return NULL;
	dev = class_find_device_by_name(tran_common_class, name);
	return dev ? container_of(dev, struct tran_common_device, dev) : NULL;
}
EXPORT_SYMBOL_GPL(get_tran_common_by_name);

int tran_common_register_notifier(struct tran_common_device *tdev,
		struct notifier_block *nb)
{
	return (!tdev || !nb) ? -EINVAL :
		srcu_notifier_chain_register(&tdev->evt_nh, nb);
}
EXPORT_SYMBOL_GPL(tran_common_register_notifier);

int tran_common_unregister_notifier(struct tran_common_device *tdev,
		struct notifier_block *nb)
{
	return (!tdev || !nb) ? -EINVAL :
		srcu_notifier_chain_unregister(&tdev->evt_nh, nb);
}
EXPORT_SYMBOL_GPL(tran_common_unregister_notifier);

static int __init tran_common_init(void)
{
	tran_common_class = class_create("tran_common");
	if (IS_ERR(tran_common_class)) {
		int ret = PTR_ERR(tran_common_class);

		tran_common_class = NULL;
		return ret;
	}
	return 0;
}

static void __exit tran_common_exit(void)
{
	if (tran_common_class)
		class_destroy(tran_common_class);
}

module_init(tran_common_init);
module_exit(tran_common_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Transsion");
MODULE_DESCRIPTION("Transsion common device class registry");
