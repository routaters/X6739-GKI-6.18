/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _TRAN_COMMON_CLASS_H
#define _TRAN_COMMON_CLASS_H

#include <linux/device.h>
#include <linux/notifier.h>
#include <linux/srcu.h>

struct tran_common_device {
	struct device dev;
	struct srcu_notifier_head evt_nh;
};

struct tran_common_device *tran_common_device_register(const char *name,
		struct device *parent, void *data);
void tran_common_device_unregister(struct tran_common_device *tdev);
struct tran_common_device *get_tran_common_by_name(const char *name);
int tran_common_register_notifier(struct tran_common_device *tdev,
		struct notifier_block *nb);
int tran_common_unregister_notifier(struct tran_common_device *tdev,
		struct notifier_block *nb);

#endif /* _TRAN_COMMON_CLASS_H */
