// SPDX-License-Identifier: GPL-2.0-only
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/mod_devicetable.h>
#include <linux/regmap.h>
#include <linux/slab.h>

struct focaltech_ft3681 {
	struct regmap *regmap;
	struct gpio_desc *reset_gpio;
};

static const struct regmap_config focaltech_ft3681_regmap_config = {
	.reg_bits = 8,
	.val_bits = 8,
	.max_register = 0xff,
};

static int focaltech_ft3681_probe(struct i2c_client *client)
{
	struct focaltech_ft3681 *touch;
	unsigned int chip_id;
	int ret;

	touch = devm_kzalloc(&client->dev, sizeof(*touch), GFP_KERNEL);
	if (!touch)
		return -ENOMEM;
	touch->regmap = devm_regmap_init_i2c(client,
					   &focaltech_ft3681_regmap_config);
	if (IS_ERR(touch->regmap))
		return dev_err_probe(&client->dev, PTR_ERR(touch->regmap),
				     "failed to initialize regmap\n");
	touch->reset_gpio = devm_gpiod_get_optional(&client->dev, "reset",
						    GPIOD_OUT_LOW);
	if (IS_ERR(touch->reset_gpio))
		return dev_err_probe(&client->dev, PTR_ERR(touch->reset_gpio),
				     "failed to get reset GPIO\n");
	if (touch->reset_gpio) {
		gpiod_set_value_cansleep(touch->reset_gpio, 1);
		usleep_range(1000, 1500);
		gpiod_set_value_cansleep(touch->reset_gpio, 0);
		usleep_range(5000, 6000);
	}
	ret = regmap_read(touch->regmap, 0x00, &chip_id);
	if (ret)
		return dev_err_probe(&client->dev, ret,
				     "failed to read chip ID register 0x00\n");
	dev_info(&client->dev, "FocalTech chip ID register 0x00 = 0x%02x\n",
		 chip_id);
	i2c_set_clientdata(client, touch);
	return 0;
}

static void focaltech_ft3681_remove(struct i2c_client *client)
{
	struct focaltech_ft3681 *touch = i2c_get_clientdata(client);

	if (touch->reset_gpio)
		gpiod_set_value_cansleep(touch->reset_gpio, 0);
}

static const struct of_device_id focaltech_ft3681_of_match[] = {
	{ .compatible = "focaltech,fts" },
	{}
};
MODULE_DEVICE_TABLE(of, focaltech_ft3681_of_match);

static const struct i2c_device_id focaltech_ft3681_i2c_ids[] = {
	{ "fts_ts", 0 },
	{}
};
MODULE_DEVICE_TABLE(i2c, focaltech_ft3681_i2c_ids);

static struct i2c_driver focaltech_ft3681_driver = {
	.driver = {
		.name = "fts_ts",
		.of_match_table = focaltech_ft3681_of_match,
	},
	.probe = focaltech_ft3681_probe,
	.remove = focaltech_ft3681_remove,
	.id_table = focaltech_ft3681_i2c_ids,
};
module_i2c_driver(focaltech_ft3681_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("MediaTek");
MODULE_DESCRIPTION("FocalTech FT3681 touch controller I2C driver");
