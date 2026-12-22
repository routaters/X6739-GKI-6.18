/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _MTK_SSPM_H
#define _MTK_SSPM_H

#include <linux/types.h>

struct mtk_sspm_endpoint {
	const char *name;
	int (*send)(void *context, const void *request, unsigned int request_size,
		    void *response, unsigned int *response_size);
	void *context;
};

int mtk_sspm_endpoint_register(const struct mtk_sspm_endpoint *endpoint);
int mtk_sspm_endpoint_unregister(const struct mtk_sspm_endpoint *endpoint);
int mtk_sspm_endpoint_query(const char *name, const struct mtk_sspm_endpoint **endpoint);

#endif
