# L6 Task 1: LED "sensor" driver for Zephyr

An out-of-tree Zephyr **sensor driver** that controls a simple on-board LED,
connected to hardware through **Devicetree**.

| Sensor API call         | Effect                                            |
|-------------------------|---------------------------------------------------|
| `sensor_sample_fetch()` | Turns the LED **ON**                              |
| `sensor_channel_get()`  | Turns the LED **OFF**, returns previous state (1/0) in `val1` |

Supported channels: `SENSOR_CHAN_ALL` and `SENSOR_CHAN_LIGHT` (anything else returns `-ENOTSUP`).

## Layout

```
zephyr-led-sensor/
├── zephyr/module.yml                     # makes the repo a Zephyr module (cmake, kconfig, dts_root)
├── CMakeLists.txt  Kconfig               # module root → drivers/
├── drivers/
│   ├── CMakeLists.txt  Kconfig
│   └── sensor/
│       ├── CMakeLists.txt  Kconfig
│       └── led_sensor/
│           ├── led_sensor.c              # the driver
│           ├── CMakeLists.txt            # zephyr_library()
│           └── Kconfig                   # CONFIG_LED_SENSOR
├── dts/bindings/sensor/
│   └── custom,led-sensor.yaml            # Devicetree binding
└── app/                                  # test application
    ├── CMakeLists.txt  prj.conf
    ├── src/main.c
    └── boards/*.overlay                  # instantiates the device per board
```

## How the pieces connect

1. **Binding** (`custom,led-sensor.yaml`) declares the compatible and a required `led-gpios` property.
2. **Overlay** adds a node with `compatible = "custom,led-sensor"` and `led-gpios = <...>`.
3. **Kconfig**: `CONFIG_LED_SENSOR` defaults to `y` when `DT_HAS_CUSTOM_LED_SENSOR_ENABLED`
   (i.e. an enabled node exists), and selects `GPIO`.
4. **Driver**: `DT_DRV_COMPAT custom_led_sensor` + `DT_INST_FOREACH_STATUS_OKAY()` creates one
   device instance per node with `SENSOR_DEVICE_DT_INST_DEFINE()`:
   - `config` (ROM): `struct gpio_dt_spec` from `GPIO_DT_SPEC_INST_GET(inst, led_gpios)`
   - `data` (RAM): current LED state
   - init level: `POST_KERNEL`, priority `CONFIG_SENSOR_INIT_PRIORITY` (after the GPIO controller)
   - API: `DEVICE_API(sensor, ...)` with `.sample_fetch` and `.channel_get`
5. **App** gets the instance with `DEVICE_DT_GET(DT_NODELABEL(led_sensor))` and uses only the sensor API.

## Build & run

From a west workspace:

```sh
# Simulator (no hardware), verifies the pin level via the GPIO emulator
west build -p -b native_sim/native/64 app
west build -t run

# Blue Pill (STM32F103C8, on-board LED on PC13, active-low)
west build -p -b stm32_min_dev@blue/stm32f103x8 app
west flash            # ST-Link V2 on SWDIO/SWCLK/GND/3.3V (OpenOCD runner)

# Another board, e.g. NUCLEO-F401RE (LD2 on PA5)
west build -p -b nucleo_f401re app
west flash
```

### Blue Pill notes

- Overlay: `app/boards/stm32_min_dev_stm32f103x8.overlay` → `led-gpios = <&gpioc 13 GPIO_ACTIVE_LOW>`.
  The LED is wired to 3.3 V, so the pin must go **low** to light it. `GPIO_ACTIVE_LOW` handles that,
  so the driver still just calls `gpio_pin_set_dt(..., 1)` for "on".
- The board has two SoC variants, so the target must include the SoC: `stm32_min_dev@blue/stm32f103x8`
  (use `stm32f103x6` if your chip is a C6).
- Console (`printk`/logs) is on **USART1: PA9 = TX, PA10 = RX, 115200 baud**. Connect a USB-UART adapter
  (adapter RX → PA9, GND → GND) to see the output. The LED blinks 5 times either way.
- Flashing uses an ST-Link V2 (or J-Link with `west flash -r jlink`). The BOOT0 jumper stays at 0.

Expected output:

```
<inf> led_sensor: led-sensor: initialized (LED off)
LED sensor driver test on native_sim
Device led-sensor is ready
[0] sample_fetch -> LED ON
[0] channel_get  -> LED OFF (was 1)
...
PASS: LED sensor driver works
```

### Other boards

Add `app/boards/<board>.overlay` with a `led_sensor` node pointing at your board's LED pin:

```dts
/ {
	led_sensor: led-sensor {
		compatible = "custom,led-sensor";
		led-gpios = <&gpioX PIN GPIO_ACTIVE_HIGH>;
		status = "okay";
	};
};
```

> On recent Zephyr, boards with qualifiers need the full name, e.g.
> `native_sim_native_64.overlay` for `native_sim/native/64`.

> Building without a west workspace? Pass the module explicitly:
> `cmake -B build -S app -DBOARD=... -DZEPHYR_MODULES=$PWD`
