/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _MTK_LEDS_MTK_H
#define _MTK_LEDS_MTK_H

#include <linux/types.h>

struct mtk_led_device {
	const char *name;
	unsigned int brightness;
	unsigned int max_brightness;
	int (*set_brightness)(void *context, unsigned int brightness);
	void *context;
};

int mtk_led_register(struct mtk_led_device *led);
int mtk_led_unregister(struct mtk_led_device *led);
int mtk_led_set_brightness(const char *name, unsigned int brightness);

#endif
