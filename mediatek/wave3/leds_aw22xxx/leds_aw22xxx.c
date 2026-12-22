// SPDX-License-Identifier: GPL-2.0-only
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/mod_devicetable.h>
#include <linux/regmap.h>
#include <linux/slab.h>

struct aw22xxx_led {
	struct regmap *regmap;
	struct gpio_desc *reset_gpio;
};

static const struct regmap_config aw22xxx_regmap_config = {
	.reg_bits = 8,
	.val_bits = 8,
	.max_register = 0xff,
};

static int aw22xxx_led_probe(struct i2c_client *client)
{
	struct aw22xxx_led *led;
	unsigned int chip_id;
	int ret;

	led = devm_kzalloc(&client->dev, sizeof(*led), GFP_KERNEL);
	if (!led)
		return -ENOMEM;
	led->regmap = devm_regmap_init_i2c(client, &aw22xxx_regmap_config);
	if (IS_ERR(led->regmap))
		return dev_err_probe(&client->dev, PTR_ERR(led->regmap),
				     "failed to initialize regmap\n");
	led->reset_gpio = devm_gpiod_get_optional(&client->dev, "reset",
						 GPIOD_OUT_LOW);
	if (IS_ERR(led->reset_gpio))
		return dev_err_probe(&client->dev, PTR_ERR(led->reset_gpio),
				     "failed to get reset GPIO\n");
	if (led->reset_gpio) {
		gpiod_set_value_cansleep(led->reset_gpio, 1);
		usleep_range(1000, 1500);
		gpiod_set_value_cansleep(led->reset_gpio, 0);
		usleep_range(5000, 6000);
	}
	ret = regmap_read(led->regmap, 0x00, &chip_id);
	if (ret)
		return dev_err_probe(&client->dev, ret,
				     "failed to read chip ID register 0x00\n");
	dev_info(&client->dev, "AW22xxx chip ID register 0x00 = 0x%02x\n",
		 chip_id);
	i2c_set_clientdata(client, led);
	return 0;
}

static void aw22xxx_led_remove(struct i2c_client *client)
{
	struct aw22xxx_led *led = i2c_get_clientdata(client);

	if (led->reset_gpio)
		gpiod_set_value_cansleep(led->reset_gpio, 0);
}

static const struct of_device_id aw22xxx_led_of_match[] = {
	{ .compatible = "awinic,aw22xxx_led" },
	{}
};
MODULE_DEVICE_TABLE(of, aw22xxx_led_of_match);

static const struct i2c_device_id aw22xxx_led_i2c_ids[] = {
	{ "aw22xxx_led", 0 },
	{}
};
MODULE_DEVICE_TABLE(i2c, aw22xxx_led_i2c_ids);

static struct i2c_driver aw22xxx_led_driver = {
	.driver = {
		.name = "aw22xxx_led",
		.of_match_table = aw22xxx_led_of_match,
	},
	.probe = aw22xxx_led_probe,
	.remove = aw22xxx_led_remove,
	.id_table = aw22xxx_led_i2c_ids,
};
module_i2c_driver(aw22xxx_led_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("MediaTek");
MODULE_DESCRIPTION("Awinic AW22xxx LED controller I2C driver");
