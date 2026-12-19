/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __SOC_MEDIATEK_INFRACFG_H
#define __SOC_MEDIATEK_INFRACFG_H

#include <linux/types.h>
#include <linux/regmap.h>

void mtk_infracfg_set_axi_si1_way_en(struct regmap *infracfg, u32 mask);
void mtk_infracfg_clear_axi_si1_way_en(struct regmap *infracfg, u32 mask);
int mtk_infracfg_set_bus_protection(struct regmap *infracfg, u32 mask,
		bool reg_update);
int mtk_infracfg_clear_bus_protection(struct regmap *infracfg, u32 mask,
		bool reg_update);

#endif /* __SOC_MEDIATEK_INFRACFG_H */
