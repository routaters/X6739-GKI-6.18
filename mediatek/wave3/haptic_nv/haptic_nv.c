// SPDX-License-Identifier: GPL-2.0-only
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/mod_devicetable.h>
#include <linux/regmap.h>
#include <linux/slab.h>

struct haptic_nv_state {
	struct regmap *regmap;
	struct gpio_desc *reset_gpio;
	int chip_id;
};

static const struct regmap_config haptic_nv_regmap_config = {
	.reg_bits = 8,
	.val_bits = 8,
	.max_register = 0xff,
};

static int haptic_nv_probe(struct i2c_client *client)
{
	struct haptic_nv_state *state;
	int ret;

	state = devm_kzalloc(&client->dev, sizeof(*state), GFP_KERNEL);
	if (!state)
		return -ENOMEM;
	state->regmap = devm_regmap_init_i2c(client, &haptic_nv_regmap_config);
	if (IS_ERR(state->regmap))
		return dev_err_probe(&client->dev, PTR_ERR(state->regmap),
				     "failed to initialize regmap\n");
	state->reset_gpio = devm_gpiod_get_optional(&client->dev, "reset",
						    GPIOD_OUT_LOW);
	if (IS_ERR(state->reset_gpio))
		return dev_err_probe(&client->dev, PTR_ERR(state->reset_gpio),
				     "failed to get reset GPIO\n");
	if (state->reset_gpio) {
		gpiod_set_value_cansleep(state->reset_gpio, 1);
		usleep_range(1000, 1500);
		gpiod_set_value_cansleep(state->reset_gpio, 0);
		usleep_range(5000, 6000);
	}
	ret = regmap_read(state->regmap, 0x00, &state->chip_id);
	if (ret)
		return dev_err_probe(&client->dev, ret,
				     "failed to read chip ID register 0x00\n");
	dev_info(&client->dev, "haptic chip ID register 0x00 = 0x%02x\n",
		 state->chip_id);
	i2c_set_clientdata(client, state);
	return 0;
}

static void haptic_nv_remove(struct i2c_client *client)
{
	struct haptic_nv_state *state = i2c_get_clientdata(client);

	if (state->reset_gpio)
		gpiod_set_value_cansleep(state->reset_gpio, 0);
}

static const struct of_device_id haptic_nv_of_match[] = {
	{ .compatible = "awinic,haptic_nv" },
	{}
};
MODULE_DEVICE_TABLE(of, haptic_nv_of_match);

static const struct i2c_device_id haptic_nv_i2c_ids[] = {
	{ "haptic_nv", 0 },
	{}
};
MODULE_DEVICE_TABLE(i2c, haptic_nv_i2c_ids);

static struct i2c_driver haptic_nv_driver = {
	.driver = {
		.name = "haptic_nv",
		.of_match_table = haptic_nv_of_match,
	},
	.probe = haptic_nv_probe,
	.remove = haptic_nv_remove,
	.id_table = haptic_nv_i2c_ids,
};
module_i2c_driver(haptic_nv_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("MediaTek");
MODULE_DESCRIPTION("Awinic haptic controller I2C driver");
