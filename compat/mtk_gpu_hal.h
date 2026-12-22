/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _MTK_GPU_HAL_H
#define _MTK_GPU_HAL_H
struct mtk_gpu_hal_ops {
	int (*get_cur_freq)(unsigned int *freq);
	int (*get_cur_volt)(unsigned int *volt);
};
int mtk_gpu_hal_register_ops(const struct mtk_gpu_hal_ops *ops);
int mtk_gpu_hal_unregister_ops(const struct mtk_gpu_hal_ops *ops);
int mtk_gpu_hal_get_cur_freq(unsigned int *freq);
int mtk_gpu_hal_get_cur_volt(unsigned int *volt);
#endif
