/* SPDX-License-Identifier: GPL-2.0 */
#include <linux/kernel.h>
#include <linux/printk.h>
#include <linux/regmap.h>
#include <linux/soc/mediatek/infracfg.h>
#include <linux/soc/mediatek/scpsys-ext.h>

static int apply_one(struct regmap *map, const struct bus_prot *bp, bool set)
{
	int ret;
	u32 mask = bp->mask;

	if (!map || !mask)
		return 0;

	if (set)
		ret = mtk_infracfg_set_bus_protection(map, mask, false);
	else
		ret = mtk_infracfg_clear_bus_protection(map, mask, false);

	return ret;
}

/*
 * mtk_scpsys_ext_set_bus_protection() - see scpsys-ext.h
 */
int mtk_scpsys_ext_set_bus_protection(const struct bus_prot *bp_table,
		struct regmap *infracfg, struct regmap *smi_common,
		struct regmap *infracfg_nao)
{
	const struct bus_prot *bp;

	for (bp = bp_table; bp < bp_table + MAX_STEPS; bp++) {
		struct regmap *maps[] = { infracfg, smi_common, infracfg_nao };
		struct regmap *map;
		int i, ret;

		if (!bp->mask)
			break;

		for (i = 0; i < (int)ARRAY_SIZE(maps); i++) {
			map = maps[i];
			if (!map)
				continue;
			ret = apply_one(map, bp, true);
			if (ret)
				return ret;
		}
	}

	return 0;
}

/*
 * mtk_scpsys_ext_clear_bus_protection() - see scpsys-ext.h
 */
int mtk_scpsys_ext_clear_bus_protection(const struct bus_prot *bp_table,
		struct regmap *infracfg, struct regmap *smi_common,
		struct regmap *infracfg_nao)
{
	const struct bus_prot *bp;

	for (bp = bp_table; bp < bp_table + MAX_STEPS; bp++) {
		struct regmap *maps[] = { infracfg, smi_common, infracfg_nao };
		struct regmap *map;
		int i, ret;

		if (!bp->mask)
			break;

		for (i = 0; i < (int)ARRAY_SIZE(maps); i++) {
			map = maps[i];
			if (!map)
				continue;
			ret = apply_one(map, bp, false);
			if (ret)
				return ret;
		}
	}

	return 0;
}
