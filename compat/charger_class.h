/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _CHARGER_CLASS_H
#define _CHARGER_CLASS_H

#include <linux/atomic.h>
#include <linux/device.h>
#include <linux/mutex.h>
#include <linux/notifier.h>
#include <linux/srcu.h>
#include <linux/types.h>

struct charger_device;

struct charger_properties {
	const char *alias_name;
};

struct charger_ops {
	int (*enable)(struct charger_device *chg_dev, bool en);
	int (*is_enabled)(struct charger_device *chg_dev, bool *en);
	int (*set_charging_current)(struct charger_device *chg_dev, u32 uA);
	int (*get_charging_current)(struct charger_device *chg_dev, u32 *uA);
	int (*set_input_current)(struct charger_device *chg_dev, u32 uA);
	int (*get_input_current)(struct charger_device *chg_dev, u32 *uA);
	int (*set_constant_voltage)(struct charger_device *chg_dev, u32 uV);
	int (*get_constant_voltage)(struct charger_device *chg_dev, u32 *uV);
	int (*kick_wdt)(struct charger_device *chg_dev);
	int (*enable_otg)(struct charger_device *chg_dev, bool en);
	int (*dump_registers)(struct charger_device *chg_dev);
};

struct charger_device {
	struct device dev;
	struct charger_properties props;
	const struct charger_ops *ops;
	struct mutex ops_lock;
	struct srcu_notifier_head evt_nh;
	void *driver_data;
	atomic_t is_suspend;
};

struct charger_device *charger_device_register(const char *name,
		struct device *parent, void *devdata,
		const struct charger_ops *ops,
		const struct charger_properties *props);
void charger_device_unregister(struct charger_device *chg_dev);
struct charger_device *get_charger_by_name(const char *name);
void *charger_dev_get_drvdata(const struct charger_device *chg_dev);
int register_charger_device_notifier(struct charger_device *chg_dev,
		struct notifier_block *nb);
int unregister_charger_device_notifier(struct charger_device *chg_dev,
		struct notifier_block *nb);
int charger_dev_notify(struct charger_device *chg_dev, int event);
int charger_dev_enable(struct charger_device *chg_dev, bool en);
int charger_dev_is_enabled(struct charger_device *chg_dev, bool *en);
int charger_dev_set_charging_current(struct charger_device *chg_dev, u32 uA);
int charger_dev_get_charging_current(struct charger_device *chg_dev, u32 *uA);
int charger_dev_set_input_current(struct charger_device *chg_dev, u32 uA);
int charger_dev_get_input_current(struct charger_device *chg_dev, u32 *uA);
int charger_dev_kick_wdt(struct charger_device *chg_dev);
int charger_dev_enable_otg(struct charger_device *chg_dev, bool en);

#endif /* _CHARGER_CLASS_H */
