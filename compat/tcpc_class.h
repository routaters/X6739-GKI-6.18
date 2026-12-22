/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _TCPC_CLASS_H
#define _TCPC_CLASS_H
#include <linux/device.h>
#include <linux/notifier.h>
struct tcpc_device { struct device dev; struct srcu_notifier_head evt_nh; };
struct tcpc_device *tcpc_device_register(const char *name, struct device *parent, void *drvdata);
void tcpc_device_unregister(struct tcpc_device *tcpc);
struct tcpc_device *tcpc_dev_get_by_name(const char *name);
int register_tcp_dev_notifier(struct tcpc_device *tcpc, struct notifier_block *nb);
int unregister_tcp_dev_notifier(struct tcpc_device *tcpc, struct notifier_block *nb);
#endif
