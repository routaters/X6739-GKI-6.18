// SPDX-License-Identifier: GPL-2.0-only
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/i2c.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/mod_devicetable.h>
#include <linux/regmap.h>
#include <linux/slab.h>

struct aw87xxx_main_state {
	struct i2c_client *client;
	struct regmap *regmap;
	struct gpio_desc *reset_gpio;
	struct list_head node;
	int chip_id;
};

static DEFINE_MUTEX(aw87xxx_devices_lock);
static LIST_HEAD(aw87xxx_devices);

static const struct regmap_config aw87xxx_regmap_config = {
	.reg_bits = 8,
	.val_bits = 8,
	.max_register = 0x7f,
};

static int aw87xxx_probe(struct i2c_client *client)
{
	struct aw87xxx_main_state *state;
	int ret;

	state = devm_kzalloc(&client->dev, sizeof(*state), GFP_KERNEL);
	if (!state)
		return -ENOMEM;
	state->client = client;
	state->regmap = devm_regmap_init_i2c(client, &aw87xxx_regmap_config);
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
	dev_info(&client->dev, "AW87xxx chip ID register 0x00 = 0x%02x\n",
		 state->chip_id);

	INIT_LIST_HEAD(&state->node);
	mutex_lock(&aw87xxx_devices_lock);
	list_add_tail(&state->node, &aw87xxx_devices);
	mutex_unlock(&aw87xxx_devices_lock);
	i2c_set_clientdata(client, state);
	return 0;
}

static void aw87xxx_remove(struct i2c_client *client)
{
	struct aw87xxx_main_state *state = i2c_get_clientdata(client);

	if (state->reset_gpio)
		gpiod_set_value_cansleep(state->reset_gpio, 0);
	mutex_lock(&aw87xxx_devices_lock);
	list_del(&state->node);
	mutex_unlock(&aw87xxx_devices_lock);
}

static const struct of_device_id aw87xxx_of_match[] = {
	{ .compatible = "awinic,aw87xxx_pa" },
	{}
};
MODULE_DEVICE_TABLE(of, aw87xxx_of_match);

static const struct i2c_device_id aw87xxx_i2c_ids[] = {
	{ "aw87xxx_pa", 0 },
	{}
};
MODULE_DEVICE_TABLE(i2c, aw87xxx_i2c_ids);

static struct i2c_driver aw87xxx_driver = {
	.driver = {
		.name = "aw87xxx_pa",
		.of_match_table = aw87xxx_of_match,
	},
	.probe = aw87xxx_probe,
	.remove = aw87xxx_remove,
	.id_table = aw87xxx_i2c_ids,
};
module_i2c_driver(aw87xxx_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("MediaTek");
MODULE_DESCRIPTION("Awinic AW87xxx smart PA I2C driver");
