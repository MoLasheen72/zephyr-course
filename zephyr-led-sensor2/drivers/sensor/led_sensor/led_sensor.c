
#define DT_DRV_COMPAT custom_led_sensor

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/logging/log.h>

#include <custom/led_sensor.h>

LOG_MODULE_REGISTER(led_sensor, CONFIG_SENSOR_LOG_LEVEL);

struct led_sensor_config {
	struct gpio_dt_spec led;
};

struct led_sensor_data {
	bool led_on;   
	bool enabled;  
};

static bool led_sensor_chan_supported(enum sensor_channel chan)
{
	return chan == SENSOR_CHAN_ALL || chan == SENSOR_CHAN_LIGHT;
}

static int led_sensor_sample_fetch(const struct device *dev, enum sensor_channel chan)
{
	const struct led_sensor_config *cfg = dev->config;
	struct led_sensor_data *data = dev->data;
	int ret;

	if (!led_sensor_chan_supported(chan)) {
		return -ENOTSUP;
	}

	if (!data->enabled) {
		LOG_DBG("%s: disabled, LED stays off", dev->name);
		return 0;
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


int led_sensor_set_enabled(const struct device *dev, bool enable)
{
	const struct led_sensor_config *cfg;
	struct led_sensor_data *data;
	int ret;

	if (dev == NULL || dev->api != &led_sensor_api) {
		return -EINVAL;
	}

	cfg = dev->config;
	data = dev->data;

	if (!enable && data->led_on) {
		ret = gpio_pin_set_dt(&cfg->led, 0);
		if (ret < 0) {
			return ret;
		}
		data->led_on = false;
	}

	data->enabled = enable;
	LOG_INF("%s: %s", dev->name, enable ? "enabled" : "disabled");

	return 0;
}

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
	data->enabled = true;
	LOG_INF("%s: initialized (LED off)", dev->name);

	return 0;
}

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
