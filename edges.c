// SPDX-License-Identifier: GPL-2.0-only
#include <linux/gpio/consumer.h>
#include <linux/interrupt.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/slab.h>

static irqreturn_t count_edge(int irq, void *data)
{
	atomic64_inc((atomic64_t *)data);
	return IRQ_HANDLED;
}

static ssize_t events_show(struct device *dev, struct device_attribute *attr,
			   char *buf)
{
	atomic64_t *events = dev_get_drvdata(dev);

	return sysfs_emit(buf, "%lld\n", (long long)atomic64_read(events));
}
static DEVICE_ATTR_RO(events);
static struct attribute *edge_attrs[] = { &dev_attr_events.attr, NULL };
static const struct attribute_group edge_group = { .attrs = edge_attrs };

static int edges_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct gpio_desc *pin;
	atomic64_t *events;
	int irq, err;

	events = devm_kzalloc(dev, sizeof(*events), GFP_KERNEL);
	if (!events)
		return -ENOMEM;
	atomic64_set(events, 0);
	platform_set_drvdata(pdev, events);
	pin = devm_gpiod_get(dev, "event", GPIOD_IN);
	if (IS_ERR(pin))
		return dev_err_probe(dev, PTR_ERR(pin), "event GPIO unavailable\n");
	irq = gpiod_to_irq(pin);
	if (irq < 0)
		return irq;
	err = devm_request_irq(dev, irq, count_edge, IRQF_TRIGGER_RISING,
			       dev_name(dev), events);
	if (err)
		return err;
	return devm_device_add_group(dev, &edge_group);
}
static const struct of_device_id edge_ids[] = {
	{ .compatible = "lab,edge-counter" }, {}
};
MODULE_DEVICE_TABLE(of, edge_ids);
static struct platform_driver edges = {
	.driver = { .name = "lab-edges", .of_match_table = edge_ids },
	.probe = edges_probe,
};
module_platform_driver(edges);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Count rising GPIO interrupts per device");
