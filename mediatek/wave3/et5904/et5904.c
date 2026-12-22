// SPDX-License-Identifier: GPL-2.0-only
#include <linux/errno.h>
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/mod_devicetable.h>
#include <linux/regmap.h>
#include <linux/slab.h>

#define ET5904_REG_CHIP_ID 0x00

static const struct regmap_config et5904_regmap_config = {
	.reg_bits = 8,
	.val_bits = 8,
	.max_register = 0xff,
};

struct et5904_chip {
	struct regmap *regmap;
};

static int et5904_probe(struct i2c_client *client)
{
	struct et5904_chip *chip;
	unsigned int chip_id;
	int ret;

	chip = devm_kzalloc(&client->dev, sizeof(*chip), GFP_KERNEL);
	if (!chip)
		return -ENOMEM;

	chip->regmap = devm_regmap_init_i2c(client, &et5904_regmap_config);
	if (IS_ERR(chip->regmap))
		return dev_err_probe(&client->dev, PTR_ERR(chip->regmap),
				     "failed to initialize regmap\n");

	ret = regmap_read(chip->regmap, ET5904_REG_CHIP_ID, &chip_id);
	if (ret)
		dev_dbg(&client->dev, "optional chip ID read unavailable: %d\n", ret);
	else
		dev_info(&client->dev, "chip ID: 0x%02x\n", chip_id);

	i2c_set_clientdata(client, chip);
	return 0;
}

static void et5904_remove(struct i2c_client *client)
{
}

static const struct of_device_id et5904_of_match[] = {
	{ .compatible = "etek,et5904" },
	{}
};
MODULE_DEVICE_TABLE(of, et5904_of_match);

static const struct i2c_device_id et5904_i2c_ids[] = {
	{ "et5904", 0 },
	{}
};
MODULE_DEVICE_TABLE(i2c, et5904_i2c_ids);

static struct i2c_driver et5904_driver = {
	.driver = {
		.name = "et5904",
		.of_match_table = et5904_of_match,
	},
	.probe = et5904_probe,
	.remove = et5904_remove,
	.id_table = et5904_i2c_ids,
};
module_i2c_driver(et5904_driver);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("ETEK ET5904 I2C driver");
