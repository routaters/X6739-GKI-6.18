// SPDX-License-Identifier: GPL-2.0-only
#include <linux/errno.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/string.h>
#include "leds_mtk.h"

struct mtk_led_entry {
	struct list_head node;
	struct mtk_led_device *led;
};

static DEFINE_MUTEX(mtk_led_lock);
static LIST_HEAD(mtk_led_devices);

int mtk_led_register(struct mtk_led_device *led)
{
	struct mtk_led_entry *entry, *iter;

	if (!led || !led->name || !led->set_brightness || !led->max_brightness ||
	    led->brightness > led->max_brightness)
		return -EINVAL;
	entry = kzalloc(sizeof(*entry), GFP_KERNEL);
	if (!entry)
		return -ENOMEM;
	entry->led = led;
	mutex_lock(&mtk_led_lock);
	list_for_each_entry(iter, &mtk_led_devices, node) {
		if (iter->led == led || !strcmp(iter->led->name, led->name)) {
			mutex_unlock(&mtk_led_lock);
			kfree(entry);
			return -EEXIST;
		}
	}
	list_add_tail(&entry->node, &mtk_led_devices);
	mutex_unlock(&mtk_led_lock);
	return 0;
}
EXPORT_SYMBOL_GPL(mtk_led_register);

int mtk_led_unregister(struct mtk_led_device *led)
{
	struct mtk_led_entry *entry;

	if (!led)
		return -EINVAL;
	mutex_lock(&mtk_led_lock);
	list_for_each_entry(entry, &mtk_led_devices, node) {
		if (entry->led == led) {
			list_del(&entry->node);
			mutex_unlock(&mtk_led_lock);
			kfree(entry);
			return 0;
		}
	}
	mutex_unlock(&mtk_led_lock);
	return -ENOENT;
}
EXPORT_SYMBOL_GPL(mtk_led_unregister);

int mtk_led_set_brightness(const char *name, unsigned int brightness)
{
	struct mtk_led_entry *entry;
	int ret = -ENODEV;

	if (!name)
		return -EINVAL;
	mutex_lock(&mtk_led_lock);
	list_for_each_entry(entry, &mtk_led_devices, node) {
		if (!strcmp(entry->led->name, name)) {
			if (brightness > entry->led->max_brightness)
				ret = -EINVAL;
			else {
				ret = entry->led->set_brightness(entry->led->context,
							 brightness);
				if (!ret)
					entry->led->brightness = brightness;
			}
			break;
		}
	}
	mutex_unlock(&mtk_led_lock);
	return ret;
}
EXPORT_SYMBOL_GPL(mtk_led_set_brightness);

static int __init leds_mtk_init(void)
{
	return 0;
}

static void __exit leds_mtk_exit(void)
{
	struct mtk_led_entry *entry, *next;

	mutex_lock(&mtk_led_lock);
	list_for_each_entry_safe(entry, next, &mtk_led_devices, node) {
		list_del(&entry->node);
		kfree(entry);
	}
	mutex_unlock(&mtk_led_lock);
}
module_init(leds_mtk_init);
module_exit(leds_mtk_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MediaTek LED class and brightness registry");
