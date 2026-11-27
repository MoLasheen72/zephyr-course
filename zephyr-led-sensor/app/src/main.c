/*
 * Copyright (c) 2026
 * SPDX-License-Identifier: Apache-2.0
 *
 * Test application for the LED sensor driver.
 *
 * Blinks the LED using only the sensor API:
 *   sensor_sample_fetch() -> LED on
 *   sensor_channel_get()  -> LED off
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/sys/printk.h>

#ifdef CONFIG_GPIO_EMUL
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/gpio/gpio_emul.h>
#endif

#define LED_SENSOR_NODE DT_NODELABEL(led_sensor)
#define BLINK_COUNT     5
#define BLINK_PERIOD_MS 500

static const struct device *const led_dev = DEVICE_DT_GET(LED_SENSOR_NODE);

#ifdef CONFIG_GPIO_EMUL
/* On native_sim we can read the emulated pin back to prove the driver works */
static const struct gpio_dt_spec led_pin = GPIO_DT_SPEC_GET(LED_SENSOR_NODE, led_gpios);

static int pin_level(void)
{
	return gpio_emul_output_get(led_pin.port, led_pin.pin);
}
#define CHECK(expected, what)                                                                      \
	do {                                                                                       \
		if (pin_level() != (expected)) {                                                   \
			printk("FAIL: pin should be %d after %s\n", (expected), (what));           \
			return -1;                                                                 \
		}                                                                                  \
	} while (0)
#else
#define CHECK(expected, what) ((void)0)
#endif

int main(void)
{
	struct sensor_value val;
	int ret;

	printk("LED sensor driver test on %s\n", CONFIG_BOARD);

	if (!device_is_ready(led_dev)) {
		printk("FAIL: device %s is not ready\n", led_dev->name);
		return -1;
	}
	printk("Device %s is ready\n", led_dev->name);

	for (int i = 0; i < BLINK_COUNT; i++) {
		ret = sensor_sample_fetch(led_dev);
		if (ret < 0) {
			printk("FAIL: sensor_sample_fetch() = %d\n", ret);
			return -1;
		}
		CHECK(1, "sample_fetch");
		printk("[%d] sample_fetch -> LED ON\n", i);
		k_msleep(BLINK_PERIOD_MS);

		ret = sensor_channel_get(led_dev, SENSOR_CHAN_LIGHT, &val);
		if (ret < 0) {
			printk("FAIL: sensor_channel_get() = %d\n", ret);
			return -1;
		}
		CHECK(0, "channel_get");
		printk("[%d] channel_get  -> LED OFF (was %d)\n", i, val.val1);
		k_msleep(BLINK_PERIOD_MS);
	}

	/* Unsupported channel must be rejected */
	ret = sensor_channel_get(led_dev, SENSOR_CHAN_ACCEL_X, &val);
	if (ret != -ENOTSUP) {
		printk("FAIL: expected -ENOTSUP for unsupported channel, got %d\n", ret);
		return -1;
	}

	printk("PASS: LED sensor driver works\n");
	return 0;
}
