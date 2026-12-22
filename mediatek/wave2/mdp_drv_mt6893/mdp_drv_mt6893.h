/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _MTK_MDP_DRV_MT6893_H
#define _MTK_MDP_DRV_MT6893_H

#include <linux/types.h>

/* A pipeline callback is supplied by the MDP implementation. */
struct mtk_mdp_mt6893_pipeline {
	const char *name;
	int (*configure)(void *context, const void *request,
			 unsigned int request_size);
	int (*run)(void *context, void *request);
	void *context;
};

int mtk_mdp_mt6893_pipeline_register(const struct mtk_mdp_mt6893_pipeline *pipeline);
int mtk_mdp_mt6893_pipeline_unregister(const struct mtk_mdp_mt6893_pipeline *pipeline);
int mtk_mdp_mt6893_pipeline_query(const char *name,
				  const struct mtk_mdp_mt6893_pipeline **pipeline);

#endif
