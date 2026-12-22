/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _MTK_GZ_TRUSTY_MOD_H
#define _MTK_GZ_TRUSTY_MOD_H

struct mtk_gz_trusty_provider {
	const char *name;
	int (*invoke)(void *context, unsigned int command, const void *request,
		      unsigned int request_size, void *response,
		      unsigned int *response_size);
	void *context;
};

int mtk_gz_trusty_provider_register(const struct mtk_gz_trusty_provider *provider);
int mtk_gz_trusty_provider_unregister(const struct mtk_gz_trusty_provider *provider);
int mtk_gz_trusty_provider_query(const char *name,
				 const struct mtk_gz_trusty_provider **provider);

#endif
