/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __MT_PLAT_MTK_DEVINFO_H
#define __MT_PLAT_MTK_DEVINFO_H

/*
 * Minimal MTK devinfo compatibility header for the android17-6.18 GKI port.
 *
 * The MTK BSP exposes device-specific info via mt_devinfo_get(...). On the
 * 6.18 GKI build the per-device info source is the uevent/devinfo
 * interface instead of the private MTK path, so we forward the two accessors
 * the DVFSRC opp table needs to this module's own implementation.
 */

#include <linux/types.h>

#define MTK_DEVINFO_MAX_INDEX 0x100

typedef struct mtk_devinfo_dev {
	int id;
	u32 value;
} mtk_devinfo_dev_t;

/*
 * mtk_devinfo_get - read one 32-bit device info word by index.
 * @index: Devinfo index (matches the MTK MT6893 devinfo table).
 *
 * Returns the raw word or 0 when the index is unknown.
 */
u32 mtk_devinfo_get(int index);

/*
 * get_devinfo_with_index - convenience alias used by the DVFSRC opp table.
 * @index: Devinfo index.
 *
 * Returns the raw devinfo word (PTPOD/others).
 */
u32 get_devinfo_with_index(int index);

#endif /* __MT_PLAT_MTK_DEVINFO_H */
