#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/sys/printk.h>

#include <custom/led_sensor.h>

#ifdef CONFIG_GPIO_EMUL
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/gpio/gpio_emul.h>
#endif

#define LED_SENSOR_NODE DT_NODELABEL(led_sensor)
#define BLINK_COUNT     3
#define BLINK_PERIOD_MS 500

static const struct device *const led_dev = DEVICE_DT_GET(LED_SENSOR_NODE);

#ifdef CONFIG_GPIO_EMUL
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

static int blink(int count, bool expect_on)
{
	struct sensor_value val;
	int ret;

	for (int i = 0; i < count; i++) {
		ret = sensor_sample_fetch(led_dev);
		if (ret < 0) {
			printk("FAIL: sensor_sample_fetch() = %d\n", ret);
			return -1;
		}
		CHECK(expect_on ? 1 : 0, "sample_fetch");
		printk("  [%d] sample_fetch -> LED %s\n", i, expect_on ? "ON" : "stays OFF");
		k_msleep(BLINK_PERIOD_MS);

		ret = sensor_channel_get(led_dev, SENSOR_CHAN_LIGHT, &val);
		if (ret < 0) {
			printk("FAIL: sensor_channel_get() = %d\n", ret);
			return -1;
		}
		CHECK(0, "channel_get");
		if (val.val1 != (expect_on ? 1 : 0)) {
			printk("FAIL: channel_get reported %d\n", val.val1);
			return -1;
		}
		printk("  [%d] channel_get  -> LED OFF (was %d)\n", i, val.val1);
		k_msleep(BLINK_PERIOD_MS);
	}

	return 0;
}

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

	printk("Phase 1: enabled (default)\n");
	if (blink(BLINK_COUNT, true) < 0) {
		return -1;
	}

	printk("Phase 2: led_sensor_set_enabled(false)\n");
	ret = led_sensor_set_enabled(led_dev, false);
	if (ret < 0) {
		printk("FAIL: led_sensor_set_enabled(false) = %d\n", ret);
		return -1;
	}
	if (blink(BLINK_COUNT, false) < 0) {
		return -1;
	}

	printk("Phase 3: led_sensor_set_enabled(true)\n");
	ret = led_sensor_set_enabled(led_dev, true);
	if (ret < 0) {
		printk("FAIL: led_sensor_set_enabled(true) = %d\n", ret);
		return -1;
	}
	if (blink(BLINK_COUNT, true) < 0) {
		return -1;
	}

	ret = sensor_channel_get(led_dev, SENSOR_CHAN_ACCEL_X, &val);
	if (ret != -ENOTSUP) {
		printk("FAIL: expected -ENOTSUP for unsupported channel, got %d\n", ret);
		return -1;
	}

	printk("PASS: LED sensor driver works\n");
	return 0;
}
