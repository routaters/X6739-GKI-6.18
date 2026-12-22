/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _MTK_CMDQ_SEC_DRV_H
#define _MTK_CMDQ_SEC_DRV_H

#include <linux/types.h>

/* Provider callbacks are implemented by a secure CMDQ integration. */
struct mtk_cmdq_sec_provider {
	const char *name;
	int (*open_session)(void *context, const void *request,
			    unsigned int request_size, void **session);
	int (*close_session)(void *context, void *session);
	void *context;
};

int mtk_cmdq_sec_provider_register(const struct mtk_cmdq_sec_provider *provider);
int mtk_cmdq_sec_provider_unregister(const struct mtk_cmdq_sec_provider *provider);
int mtk_cmdq_sec_provider_query(const char *name,
				const struct mtk_cmdq_sec_provider **provider);

#endif
