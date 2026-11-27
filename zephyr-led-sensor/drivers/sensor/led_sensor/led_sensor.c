/*
 * Copyright (c) 2026
 * SPDX-License-Identifier: Apache-2.0
 *
 * LED "sensor" driver
 *
 * A toy sensor driver that exposes a single on-board LED through the
 * standard Zephyr sensor API:
 *
 *   sensor_sample_fetch()  -> turns the LED ON
 *   sensor_channel_get()   -> turns the LED OFF
 *
 * The value returned by sensor_channel_get() is the LED state right before
 * it was switched off (1 = was on, 0 = was off).
 */

#define DT_DRV_COMPAT custom_led_sensor

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(led_sensor, CONFIG_SENSOR_LOG_LEVEL);

/* Read-only, per-instance configuration (comes from Devicetree, lives in ROM) */
struct led_sensor_config {
	struct gpio_dt_spec led;
};

/* Mutable, per-instance runtime data (lives in RAM) */
struct led_sensor_data {
	bool led_on;
};

static bool led_sensor_chan_supported(enum sensor_channel chan)
{
	return chan == SENSOR_CHAN_ALL || chan == SENSOR_CHAN_LIGHT;
}

/* sensor_sample_fetch(): turn the LED on */
static int led_sensor_sample_fetch(const struct device *dev, enum sensor_channel chan)
{
	const struct led_sensor_config *cfg = dev->config;
	struct led_sensor_data *data = dev->data;
	int ret;

	if (!led_sensor_chan_supported(chan)) {
		return -ENOTSUP;
	}

	ret = gpio_pin_set_dt(&cfg->led, 1);
	if (ret < 0) {
		LOG_ERR("%s: failed to turn LED on (%d)", dev->name, ret);
		return ret;
	}

	data->led_on = true;
	LOG_DBG("%s: LED ON", dev->name);

	return 0;
}

/* sensor_channel_get(): turn the LED off and report its previous state */
static int led_sensor_channel_get(const struct device *dev, enum sensor_channel chan,
				  struct sensor_value *val)
{
	const struct led_sensor_config *cfg = dev->config;
	struct led_sensor_data *data = dev->data;
	int ret;

	if (!led_sensor_chan_supported(chan)) {
		return -ENOTSUP;
	}

	val->val1 = data->led_on ? 1 : 0;
	val->val2 = 0;

	ret = gpio_pin_set_dt(&cfg->led, 0);
	if (ret < 0) {
		LOG_ERR("%s: failed to turn LED off (%d)", dev->name, ret);
		return ret;
	}

	data->led_on = false;
	LOG_DBG("%s: LED OFF", dev->name);

	return 0;
}

static DEVICE_API(sensor, led_sensor_api) = {
	.sample_fetch = led_sensor_sample_fetch,
	.channel_get = led_sensor_channel_get,
};

/* Called once by the kernel at the init level given in the DEFINE macro */
static int led_sensor_init(const struct device *dev)
{
	const struct led_sensor_config *cfg = dev->config;
	struct led_sensor_data *data = dev->data;
	int ret;

	if (!gpio_is_ready_dt(&cfg->led)) {
		LOG_ERR("%s: GPIO controller %s not ready", dev->name, cfg->led.port->name);
		return -ENODEV;
	}

	ret = gpio_pin_configure_dt(&cfg->led, GPIO_OUTPUT_INACTIVE);
	if (ret < 0) {
		LOG_ERR("%s: failed to configure LED pin (%d)", dev->name, ret);
		return ret;
	}

	data->led_on = false;
	LOG_INF("%s: initialized (LED off)", dev->name);

	return 0;
}

/* One device instance per enabled "custom,led-sensor" node in Devicetree */
#define LED_SENSOR_DEFINE(inst)                                                                    \
	static struct led_sensor_data led_sensor_data_##inst;                                      \
                                                                                                   \
	static const struct led_sensor_config led_sensor_config_##inst = {                         \
		.led = GPIO_DT_SPEC_INST_GET(inst, led_gpios),                                     \
	};                                                                                         \
                                                                                                   \
	SENSOR_DEVICE_DT_INST_DEFINE(inst, led_sensor_init, NULL, &led_sensor_data_##inst,         \
				     &led_sensor_config_##inst, POST_KERNEL,                       \
				     CONFIG_SENSOR_INIT_PRIORITY, &led_sensor_api);

DT_INST_FOREACH_STATUS_OKAY(LED_SENSOR_DEFINE)
