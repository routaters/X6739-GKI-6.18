/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _ADAPTER_CLASS_H
#define _ADAPTER_CLASS_H
#include <linux/device.h>
#include <linux/notifier.h>

struct adapter_device {
	struct device dev;
	struct srcu_notifier_head evt_nh;
};
struct adapter_device *adapter_device_register(const char *name, struct device *parent, void *drvdata);
void adapter_device_unregister(struct adapter_device *adapter);
struct adapter_device *get_adapter_by_name(const char *name);
void *adapter_dev_get_drvdata(struct adapter_device *adapter);
int adapter_register_notifier(struct adapter_device *adapter, struct notifier_block *nb);
int adapter_unregister_notifier(struct adapter_device *adapter, struct notifier_block *nb);
#endif
