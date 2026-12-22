// SPDX-License-Identifier: GPL-2.0-only
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/platform_device.h>

struct mtk_leds_pwm {
	struct device *dev;
};

static int mtk_leds_pwm_probe(struct platform_device *pdev)
{
	struct mtk_leds_pwm *pwm;

	pwm = devm_kzalloc(&pdev->dev, sizeof(*pwm), GFP_KERNEL);
	if (!pwm)
		return -ENOMEM;
	pwm->dev = &pdev->dev;
	platform_set_drvdata(pdev, pwm);
	dev_info(&pdev->dev, "display LED PWM helper bound\n");
	return 0;
}

static void mtk_leds_pwm_remove(struct platform_device *pdev)
{
	dev_dbg(&pdev->dev, "display LED PWM helper removed\n");
}

static const struct of_device_id mtk_leds_pwm_of_match[] = {
	{ .compatible = "mediatek,mt6893-leds-pwm" },
	{ }
};
MODULE_DEVICE_TABLE(of, mtk_leds_pwm_of_match);

static struct platform_driver mtk_leds_pwm_driver = {
	.probe = mtk_leds_pwm_probe,
	.remove = mtk_leds_pwm_remove,
	.driver = {
		.name = "leds-mtk-pwm",
		.of_match_table = mtk_leds_pwm_of_match,
	},
};
module_platform_driver(mtk_leds_pwm_driver);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MT6893 LED PWM platform helper");
