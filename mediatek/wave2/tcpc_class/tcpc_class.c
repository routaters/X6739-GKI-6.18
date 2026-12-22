// SPDX-License-Identifier: GPL-2.0-only
#include <linux/device.h>
#include <linux/errno.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/srcu.h>
#include "tcpc_class.h"

static struct class *tcpc_class;
static void tcpc_release(struct device *dev)
{
	struct tcpc_device *tcpc = container_of(dev, struct tcpc_device, dev);
	cleanup_srcu_struct(&tcpc->evt_nh.srcu);
	kfree(tcpc);
}
struct tcpc_device *tcpc_device_register(const char *name, struct device *parent, void *drvdata)
{
	struct tcpc_device *tcpc;
	int ret;
	if (!tcpc_class || !name) return ERR_PTR(-EINVAL);
	tcpc = kzalloc(sizeof(*tcpc), GFP_KERNEL);
	if (!tcpc) return ERR_PTR(-ENOMEM);
	srcu_init_notifier_head(&tcpc->evt_nh);
	device_initialize(&tcpc->dev);
	tcpc->dev.class = tcpc_class;
	tcpc->dev.parent = parent;
	tcpc->dev.release = tcpc_release;
	dev_set_drvdata(&tcpc->dev, drvdata);
	ret = dev_set_name(&tcpc->dev, "%s", name);
	if (!ret) ret = device_add(&tcpc->dev);
	if (ret) { put_device(&tcpc->dev); return ERR_PTR(ret); }
	return tcpc;
}
EXPORT_SYMBOL_GPL(tcpc_device_register);
void tcpc_device_unregister(struct tcpc_device *tcpc)
{ if (tcpc) device_unregister(&tcpc->dev); }
EXPORT_SYMBOL_GPL(tcpc_device_unregister);
struct tcpc_device *tcpc_dev_get_by_name(const char *name)
{
	struct device *dev;
	if (!tcpc_class || !name) return ERR_PTR(-EINVAL);
	dev = class_find_device_by_name(tcpc_class, name);
	return dev ? container_of(dev, struct tcpc_device, dev) : ERR_PTR(-ENODEV);
}
EXPORT_SYMBOL_GPL(tcpc_dev_get_by_name);
int register_tcp_dev_notifier(struct tcpc_device *tcpc, struct notifier_block *nb)
{ return tcpc && nb ? srcu_notifier_chain_register(&tcpc->evt_nh, nb) : -EINVAL; }
EXPORT_SYMBOL_GPL(register_tcp_dev_notifier);
int unregister_tcp_dev_notifier(struct tcpc_device *tcpc, struct notifier_block *nb)
{ return tcpc && nb ? srcu_notifier_chain_unregister(&tcpc->evt_nh, nb) : -EINVAL; }
EXPORT_SYMBOL_GPL(unregister_tcp_dev_notifier);
static int __init tcpc_class_init(void)
{ tcpc_class = class_create("tcpc"); return IS_ERR(tcpc_class) ? PTR_ERR(tcpc_class) : 0; }
static void __exit tcpc_class_exit(void) { class_destroy(tcpc_class); }
module_init(tcpc_class_init);
module_exit(tcpc_class_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("MediaTek");
MODULE_DESCRIPTION("MediaTek Type-C port controller device class");
