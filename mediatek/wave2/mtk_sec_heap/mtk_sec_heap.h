/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _MTK_SEC_HEAP_H
#define _MTK_SEC_HEAP_H

struct mtk_sec_heap_provider {
	const char *name;
	int (*query)(void *context, unsigned int *capabilities);
	void *context;
};

int mtk_sec_heap_provider_register(const struct mtk_sec_heap_provider *provider);
int mtk_sec_heap_provider_unregister(const struct mtk_sec_heap_provider *provider);
int mtk_sec_heap_provider_query(const char *name, unsigned int *capabilities);

#endif
