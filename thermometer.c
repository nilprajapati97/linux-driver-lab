// SPDX-License-Identifier: GPL-2.0-only
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/of.h>
#include "lab.h"

static ssize_t temperature_show(struct device *dev,
				struct device_attribute *attr, char *buf)
{
	struct i2c_client *client = to_i2c_client(dev);
	int raw = i2c_smbus_read_word_swapped(client, 0);

	if (raw < 0)
		return raw;
	if (raw & 1) /* Extended mode has a different layout. */
		return -EOPNOTSUPP;
	return sysfs_emit(buf, "%d\n", temperature_mc(raw >> 8, raw & 255));
}
static DEVICE_ATTR_RO(temperature);

static struct attribute *therm_attrs[] = { &dev_attr_temperature.attr, NULL };
static const struct attribute_group therm_group = { .attrs = therm_attrs };

static int thermometer_probe(struct i2c_client *client)
{
	if (!i2c_check_functionality(client->adapter, I2C_FUNC_SMBUS_READ_WORD_DATA))
		return -EOPNOTSUPP;
	return devm_device_add_group(&client->dev, &therm_group);
}
static const struct of_device_id therm_ids[] = {
	{ .compatible = "lab,tmp102-normal" }, {}
};
MODULE_DEVICE_TABLE(of, therm_ids);
static struct i2c_driver therm = {
	.driver = { .name = "lab-thermometer", .of_match_table = therm_ids },
	.probe = thermometer_probe,
};
module_i2c_driver(therm);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Read normal-mode TMP102 temperatures in millidegrees Celsius");
