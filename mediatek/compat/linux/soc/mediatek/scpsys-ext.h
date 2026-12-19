/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __SOC_MEDIATEK_SCPSYS_EXT_H
#define __SOC_MEDIATEK_SCPSYS_EXT_H

#include <linux/regmap.h>
#include <linux/bitops.h>
#include <linux/array_size.h>
#include <linux/soc/mediatek/scpsys.h>

/*
 * mtk_scpsys_ext_set_bus_protection - enable bus protection for a step
 *
 * @bp_table: The multiple-step bus protection table.
 * @infracfg: The infracfg regmap (PROTECTEN_SET / PROTECTEN_CLR).
 * @smi_common: The SMI common regmap, when the domain uses a Smi bus.
 * @infracfg_nao: The infracfg NAO regmap, when the domain uses NAO.
 *
 * Iterates @bp_table and enables each entry's mask through the supplied
 * regmaps, mirroring the inline scpsys_bus_protect_enable() of the 6.6
 * MTK driver for MT6893.
 */
int mtk_scpsys_ext_set_bus_protection(const struct bus_prot *bp_table,
		struct regmap *infracfg, struct regmap *smi_common,
		struct regmap *infracfg_nao);

/*
 * mtk_scpsys_ext_clear_bus_protection - disable bus protection for a step
 *
 * @bp_table: The multiple-step bus protection table.
 * @infracfg: The infracfg regmap (PROTECTEN_CLR).
 * @smi_common: The SMI common regmap, when the domain uses a Smi bus.
 * @infracfg_nao: The infracfg NAO regmap, when the domain uses NAO.
 *
 * Disables each entry enabled by mtk_scpsys_ext_set_bus_protection().
 */
int mtk_scpsys_ext_clear_bus_protection(const struct bus_prot *bp_table,
		struct regmap *infracfg, struct regmap *smi_common,
		struct regmap *infracfg_nao);

#endif /* __SOC_MEDIATEK_SCPSYS_EXT_H */
