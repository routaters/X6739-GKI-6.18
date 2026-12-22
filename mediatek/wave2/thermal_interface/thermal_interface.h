/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _MTK_THERMAL_INTERFACE_H
#define _MTK_THERMAL_INTERFACE_H

struct mtk_thermal_provider {
	const char *name;
	int (*get_temperature)(void *context, int *millicelsius);
	int (*get_power_limit)(void *context, unsigned int *milliwatts);
	void *context;
};

int mtk_thermal_provider_register(const struct mtk_thermal_provider *provider);
int mtk_thermal_provider_unregister(const struct mtk_thermal_provider *provider);
int mtk_thermal_get_temperature(const char *name, int *millicelsius);
int mtk_thermal_get_power_limit(const char *name, unsigned int *milliwatts);

#endif
