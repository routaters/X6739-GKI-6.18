/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _MTK_CHARGER_ALGORITHM_CLASS_H
#define _MTK_CHARGER_ALGORITHM_CLASS_H

#include <linux/device.h>
#include <linux/notifier.h>
#include <linux/srcu.h>

struct chg_alg_device {
	struct device dev;
	struct srcu_notifier_head evt_nh;
};

struct chg_alg_device *chg_alg_device_register(const char *name,
		struct device *parent, void *data);
void chg_alg_device_unregister(struct chg_alg_device *alg);
struct chg_alg_device *get_chg_alg_by_name(const char *name);
int register_chg_alg_notifier(struct chg_alg_device *alg,
		struct notifier_block *nb);
int unregister_chg_alg_notifier(struct chg_alg_device *alg,
		struct notifier_block *nb);

#endif /* _MTK_CHARGER_ALGORITHM_CLASS_H */
