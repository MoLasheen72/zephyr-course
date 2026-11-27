# LED "sensor" driver for Zephyr (Blue Pill)

Out-of-tree Zephyr sensor driver for the Blue Pill's on-board LED (PC13, active-low), connected through Devicetree.

| API | Effect |
|-----|--------|
| `sensor_sample_fetch()` | LED **on** |
| `sensor_channel_get()` | LED **off**, returns the previous state in `val1` |
| `led_sensor_set_enabled(dev, bool)` | driver API extension (`<custom/led_sensor.h>`): while disabled, fetch leaves the LED off |

## Shell commands (USART1: PA9 TX / PA10 RX, 115200 baud)

| Command | Calls |
|---------|-------|
| `sensorroot fetch` | `sensor_sample_fetch()`: LED on (if enabled) |
| `sensorroot read` | `sensor_channel_get()`: LED off, prints the value (1 = LED was on) |
| `sensorroot info` | device name and `device_is_ready()` |
| `sensorroot set <0\|1>` | `led_sensor_set_enabled()` (driver API extension). `SHELL_CMD_ARG(set, ..., 2, 0)` rejects a missing/extra argument; non-integers and values outside `[0, 1]` are rejected with `shell_error()` |

## Layout

```
zephyr-led-sensor2/
├── zephyr/module.yml
├── CMakeLists.txt  Kconfig
├── drivers/sensor/led_sensor/       led_sensor.c, Kconfig, CMakeLists.txt
├── include/custom/led_sensor.h      driver API extension
├── dts/bindings/                    custom,led-sensor.yaml, vendor-prefixes.txt
└── app/
    ├── CMakeLists.txt  prj.conf
    ├── src/main.c  src/shell_cmds.c
    └── boards/stm32_min_dev_stm32f103xb.overlay
```

## Build & flash (Zephyr 4.2)

```sh
west build -p -b stm32_min_dev@blue zephyr-led-sensor2/app -d build-led
west flash -d build-led
```

At boot the LED blinks 3 times, stays off ~3 s (driver disabled), blinks 3 more times, then the shell is ready.
