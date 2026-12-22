// SPDX-License-Identifier: GPL-2.0-only
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/mod_devicetable.h>
#include <linux/regmap.h>
#include <linux/slab.h>

struct hl7138_device {
	struct regmap *regmap;
	struct gpio_desc *reset_gpio;
};

static const struct regmap_config hl7138_regmap_config = {
	.reg_bits = 8,
	.val_bits = 8,
	.max_register = 0xff,
};

static int hl7138_probe(struct i2c_client *client)
{
	struct hl7138_device *chip;
	unsigned int chip_id;
	int ret;

	chip = devm_kzalloc(&client->dev, sizeof(*chip), GFP_KERNEL);
	if (!chip)
		return -ENOMEM;
	chip->regmap = devm_regmap_init_i2c(client, &hl7138_regmap_config);
	if (IS_ERR(chip->regmap))
		return dev_err_probe(&client->dev, PTR_ERR(chip->regmap),
				     "failed to initialize regmap\n");
	chip->reset_gpio = devm_gpiod_get_optional(&client->dev, "reset",
						  GPIOD_OUT_LOW);
	if (IS_ERR(chip->reset_gpio))
		return dev_err_probe(&client->dev, PTR_ERR(chip->reset_gpio),
				     "failed to get reset GPIO\n");
	if (chip->reset_gpio) {
		gpiod_set_value_cansleep(chip->reset_gpio, 1);
		usleep_range(1000, 1500);
		gpiod_set_value_cansleep(chip->reset_gpio, 0);
		usleep_range(5000, 6000);
	}
	ret = regmap_read(chip->regmap, 0x00, &chip_id);
	if (ret)
		return dev_err_probe(&client->dev, ret,
				     "failed to read chip ID register 0x00\n");
	dev_info(&client->dev, "HL7138 chip ID register 0x00 = 0x%02x\n",
		 chip_id);
	i2c_set_clientdata(client, chip);
	return 0;
}

static void hl7138_remove(struct i2c_client *client)
{
	struct hl7138_device *chip = i2c_get_clientdata(client);

	if (chip->reset_gpio)
		gpiod_set_value_cansleep(chip->reset_gpio, 0);
}

static const struct of_device_id hl7138_of_match[] = {
	{ .compatible = "halo,hl7138" },
	{ .compatible = "hl7138" },
	{}
};
MODULE_DEVICE_TABLE(of, hl7138_of_match);

static const struct i2c_device_id hl7138_i2c_ids[] = {
	{ "hl7138", 0 },
	{}
};
MODULE_DEVICE_TABLE(i2c, hl7138_i2c_ids);

static struct i2c_driver hl7138_driver = {
	.driver = {
		.name = "hl7138",
		.of_match_table = hl7138_of_match,
	},
	.probe = hl7138_probe,
	.remove = hl7138_remove,
	.id_table = hl7138_i2c_ids,
};
module_i2c_driver(hl7138_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("MediaTek");
MODULE_DESCRIPTION("Halo HL7138 charger I2C driver");
