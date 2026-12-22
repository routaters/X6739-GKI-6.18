/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _MTK_CONNINFRA_H
#define _MTK_CONNINFRA_H

#include <linux/types.h>

enum mtk_conninfra_radio {
	MTK_CONNINFRA_WIFI,
	MTK_CONNINFRA_BLUETOOTH,
	MTK_CONNINFRA_GPS,
};

struct mtk_conninfra_provider {
	enum mtk_conninfra_radio radio;
	int (*get_status)(void *context, bool *enabled);
	void *context;
};

int mtk_conninfra_provider_register(const struct mtk_conninfra_provider *provider);
int mtk_conninfra_provider_unregister(const struct mtk_conninfra_provider *provider);
int mtk_conninfra_get_status(enum mtk_conninfra_radio radio, bool *enabled);

#endif
