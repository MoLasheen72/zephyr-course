#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/sys/printk.h>

#include <custom/led_sensor.h>

#define LED_SENSOR_NODE DT_NODELABEL(led_sensor)
#define BLINK_COUNT     3
#define BLINK_PERIOD_MS 500

static const struct device *const led_dev = DEVICE_DT_GET(LED_SENSOR_NODE);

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
		printk("  [%d] sample_fetch -> LED %s\n", i, expect_on ? "ON" : "stays OFF");
		k_msleep(BLINK_PERIOD_MS);

		ret = sensor_channel_get(led_dev, SENSOR_CHAN_LIGHT, &val);
		if (ret < 0) {
			printk("FAIL: sensor_channel_get() = %d\n", ret);
			return -1;
		}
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

#ifdef CONFIG_SHELL
	printk("Shell ready: type 'sensorroot help'\n");
#endif
	return 0;
}
