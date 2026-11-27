#include <errno.h>
#include <stdlib.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/shell/shell.h>

#include <custom/led_sensor.h>

#define LED_SENSOR_SET_MIN 0
#define LED_SENSOR_SET_MAX 1

static const struct device *const led_dev = DEVICE_DT_GET(DT_NODELABEL(led_sensor));

static int check_device(const struct shell *sh)
{
	if (!device_is_ready(led_dev)) {
		shell_error(sh, "device %s is not ready", led_dev->name);
		return -ENODEV;
	}

	return 0;
}

static int cmd_fetch(const struct shell *sh, size_t argc, char **argv)
{
	int ret;

	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	ret = check_device(sh);
	if (ret < 0) {
		return ret;
	}

	ret = sensor_sample_fetch(led_dev);
	if (ret < 0) {
		shell_error(sh, "sensor_sample_fetch() failed (%d)", ret);
		return ret;
	}

	shell_print(sh, "sample fetched (LED on unless disabled)");
	return 0;
}

static int cmd_read(const struct shell *sh, size_t argc, char **argv)
{
	struct sensor_value val;
	int ret;

	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	ret = check_device(sh);
	if (ret < 0) {
		return ret;
	}

	ret = sensor_channel_get(led_dev, SENSOR_CHAN_LIGHT, &val);
	if (ret < 0) {
		shell_error(sh, "sensor_channel_get() failed (%d)", ret);
		return ret;
	}

	shell_print(sh, "value: %d.%06d (LED was %s, now off)", val.val1, val.val2,
		    val.val1 ? "on" : "off");
	return 0;
}

static int cmd_info(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	shell_print(sh, "name:  %s", led_dev->name);
	shell_print(sh, "ready: %s", device_is_ready(led_dev) ? "yes" : "no");
	return 0;
}

static int cmd_set(const struct shell *sh, size_t argc, char **argv)
{
	char *end;
	long value;
	int ret;

	if (argc != 2) {
		shell_error(sh, "missing value. Usage: sensorroot set <%d|%d>", LED_SENSOR_SET_MIN,
			    LED_SENSOR_SET_MAX);
		return -EINVAL;
	}

	errno = 0;
	value = strtol(argv[1], &end, 10);
	if (errno != 0 || end == argv[1] || *end != '\0') {
		shell_error(sh, "invalid value '%s': must be an integer", argv[1]);
		return -EINVAL;
	}

	if (value < LED_SENSOR_SET_MIN || value > LED_SENSOR_SET_MAX) {
		shell_error(sh, "value %ld out of range [%d, %d]", value, LED_SENSOR_SET_MIN,
			    LED_SENSOR_SET_MAX);
		return -EINVAL;
	}

	ret = check_device(sh);
	if (ret < 0) {
		return ret;
	}

	ret = led_sensor_set_enabled(led_dev, value == 1);
	if (ret < 0) {
		shell_error(sh, "led_sensor_set_enabled() failed (%d)", ret);
		return ret;
	}

	shell_print(sh, "%s %s", led_dev->name, value ? "enabled" : "disabled");
	return 0;
}

SHELL_STATIC_SUBCMD_SET_CREATE(sub_sensorroot,
	SHELL_CMD_ARG(fetch, NULL, "sensor_sample_fetch(): turn the LED on", cmd_fetch, 1, 0),
	SHELL_CMD_ARG(read, NULL, "sensor_channel_get(): turn the LED off, print the value",
		      cmd_read, 1, 0),
	SHELL_CMD_ARG(info, NULL, "Print device name and ready state", cmd_info, 1, 0),

	SHELL_CMD_ARG(set, NULL,
		      "Enable/disable the LED sensor (driver API extension).\n"
		      "Usage: sensorroot set <0|1>",
		      cmd_set, 2, 0),
	SHELL_SUBCMD_SET_END
);

SHELL_CMD_REGISTER(sensorroot, &sub_sensorroot, "LED sensor driver commands", NULL);
