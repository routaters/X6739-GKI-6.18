// SPDX-License-Identifier: GPL-2.0
#include <linux/errno.h>
#include <linux/module.h>
#include <linux/string.h>

#define MTK_SOCINFO_NAME_LEN 32
#define MTK_SOCINFO_NAME "mt6893"
#define MTK_SOCINFO_ID 0x6893U

const char *mtk_socinfo_get_name(void);
u32 mtk_socinfo_get_id(void);
int mtk_socinfo_get_chip_id(u32 *chip_id);

const char *mtk_socinfo_get_name(void)
{
	return MTK_SOCINFO_NAME;
}
EXPORT_SYMBOL_GPL(mtk_socinfo_get_name);

u32 mtk_socinfo_get_id(void)
{
	return MTK_SOCINFO_ID;
}
EXPORT_SYMBOL_GPL(mtk_socinfo_get_id);

/* Chip ID is unavailable unless supplied by a verified platform source. */
int mtk_socinfo_get_chip_id(u32 *chip_id)
{
	if (!chip_id)
		return -EINVAL;
	return -ENODATA;
}
EXPORT_SYMBOL_GPL(mtk_socinfo_get_chip_id);

static int __init mtk_socinfo_init(void)
{
	pr_info("mtk-socinfo: static SoC identity registry initialized\n");
	return 0;
}

static void __exit mtk_socinfo_exit(void)
{
}

module_init(mtk_socinfo_init);
module_exit(mtk_socinfo_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MT6893 SoC identity query interface");
