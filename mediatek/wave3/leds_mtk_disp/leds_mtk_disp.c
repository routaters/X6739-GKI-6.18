// SPDX-License-Identifier: GPL-2.0-only
#include <linux/err.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/platform_device.h>

struct mtk_leds_disp {
	struct device *dev;
};

static int mtk_leds_disp_probe(struct platform_device *pdev)
{
	struct mtk_leds_disp *disp;

	disp = devm_kzalloc(&pdev->dev, sizeof(*disp), GFP_KERNEL);
	if (!disp)
		return -ENOMEM;
	disp->dev = &pdev->dev;
	platform_set_drvdata(pdev, disp);
	dev_info(&pdev->dev, "display LED/backlight helper bound\n");
	return 0;
}

static void mtk_leds_disp_remove(struct platform_device *pdev)
{
	dev_dbg(&pdev->dev, "display LED/backlight helper removed\n");
}

static const struct of_device_id mtk_leds_disp_of_match[] = {
	{ .compatible = "mediatek,mt6893-leds-disp" },
	{ }
};
MODULE_DEVICE_TABLE(of, mtk_leds_disp_of_match);

static struct platform_driver mtk_leds_disp_driver = {
	.probe = mtk_leds_disp_probe,
	.remove = mtk_leds_disp_remove,
	.driver = {
		.name = "mtk_leds_disp",
		.of_match_table = mtk_leds_disp_of_match,
	},
};
module_platform_driver(mtk_leds_disp_driver);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MT6893 display LED/backlight platform helper");
