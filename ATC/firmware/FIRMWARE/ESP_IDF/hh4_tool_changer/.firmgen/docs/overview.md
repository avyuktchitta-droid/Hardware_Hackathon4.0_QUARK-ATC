<!-- FirmGen source overview v1 -->
# hh4 tool changer

Source-based overview for the generated esp32 firmware. This page records the current source structure and statically identified interfaces. Building the firmware or generating this report does not establish runtime correctness.

Target: `esp32c6`.

Application entry source: `main/entry.c`.

## Modules and runtime entry points

- `app` — app (application, 2 source/header files).
- `bsp` — bsp (board, 3 source/header files).
- `components/firmgen_telemetry` — components/firmgen_telemetry (module, 2 source/header files).
- `components/firmgen_telemetry/include` — components/firmgen_telemetry/include (module, 2 source/header files).
- `configs` — configs (configuration, 1 source/header files).
- `interfaces` — interfaces (module, 1 source/header files).
- `main` — main (entrypoint, 1 source/header files).
- `osal` — osal (abstraction, 1 source/header files).
- `platforms/esp32` — platforms/esp32 (platform, 2 source/header files).
- `services` — services (module, 2 source/header files).
- `utils/helpers` — utils/helpers (utility, 2 source/header files).
- `utils/logger` — utils/logger (utility, 2 source/header files).
- Runtime entry `monitor_task` — fg_proto in `components/firmgen_telemetry/firmgen_proto_monitor.c:588`.
- Runtime entry `telemetry_task` — fg_telemetry in `components/firmgen_telemetry/firmgen_telemetry.c:411`.

## Pins and interfaces found in source

- `GPIO18` — MAG1 GPIO (GPIO 18, APP_MAG1_GPIO) (gpio_input) at `firmware/configs/app_config.h:8`.
- `GPIO19` — MAG2 GPIO (GPIO 19, APP_MAG2_GPIO) (gpio_input) at `firmware/configs/app_config.h:9`.
- `GPIO20` — MAG3 GPIO (GPIO 20, APP_MAG3_GPIO) (gpio_input) at `firmware/configs/app_config.h:10`.
- `GPIO21` — MAG4 GPIO (GPIO 21, APP_MAG4_GPIO) (gpio_input) at `firmware/configs/app_config.h:11`.
- `GPIO22` — GPIO Output (GPIO 22) (gpio_output) at `firmware/platforms/esp32/machine_port.c:103`.
- `GPIO23` — DIR GPIO (GPIO 23, APP_DIR_GPIO) (sensor_input) at `firmware/configs/app_config.h:13`.
- `GPIO7` — ENABLE GPIO (GPIO 7, APP_ENABLE_GPIO) (gpio_output) at `firmware/configs/app_config.h:14`.
- `GPIO6` — GPIO Output (GPIO 6) (gpio_output) at `firmware/platforms/esp32/machine_port.c:282`.
- `GPIO3` — ID MSB GPIO (GPIO 3, APP_ID_MSB_GPIO) (gpio_input) at `firmware/configs/app_config.h:16`.
- `GPIO2` — ID MID GPIO (GPIO 2, APP_ID_MID_GPIO) (gpio_input) at `firmware/configs/app_config.h:17`.
- `GPIO1` — ID LSB GPIO (GPIO 1, APP_ID_LSB_GPIO) (gpio_input) at `firmware/configs/app_config.h:18`.
- `GPIO0` — TOP GPIO (GPIO 0, APP_TOP_GPIO) (gpio_input) at `firmware/configs/app_config.h:19`.
- `GPIO14` — BOTTOM GPIO (GPIO 14, APP_BOTTOM_GPIO) (gpio_input) at `firmware/configs/app_config.h:20`.
- `GPIO4` — IR GPIO (GPIO 4, APP_IR_GPIO) (sensor_input) at `firmware/configs/app_config.h:21`.
- mqtt_client — `components/firmgen_telemetry/firmgen_proto_monitor.c`.
- uart_device — `firmware/platforms/esp32/machine_port.c`.
- pwm_output — `firmware/platforms/esp32/machine_port.c`.

This is a static inventory, not verified wiring. Check the Firmware Topology panel and board wiring for unresolved connections.

## Build, flash, and documentation

Open this project in FirmGen and select its configured board/toolchain. Use **Build** to compile, **Flash** to program the connected board, and **Monitor** to inspect UART output. Debug/Production telemetry switching rebuilds and reflashes the firmware.

The API report is in `api/html/index.html` beside this overview. Review application behavior on hardware separately. Expand this overview with intended behavior, operating instructions, and validation evidence as these become available.

## Analyzed source inventory

- `CMakeLists.txt`
- `components/firmgen_telemetry/firmgen_proto_monitor.c`
- `components/firmgen_telemetry/firmgen_telemetry.c`
- `components/firmgen_telemetry/include/firmgen_proto_monitor.h`
- `components/firmgen_telemetry/include/firmgen_telemetry.h`
- `firmware/app/app.c`
- `firmware/app/app.h`
- `firmware/bsp/board.c`
- `firmware/bsp/board.h`
- `firmware/bsp/hh4_wiring.h`
- `firmware/configs/app_config.h`
- `firmware/interfaces/machine_port.h`
- `firmware/osal/osal.h`
- `firmware/platforms/esp32/machine_port.c`
- `firmware/platforms/esp32/osal_freertos.c`
- `firmware/services/machine.c`
- `firmware/services/machine.h`
- `firmware/utils/helpers/helpers.c`
- `firmware/utils/helpers/helpers.h`
- `firmware/utils/logger/logger.c`
- `firmware/utils/logger/logger.h`
- `main/CMakeLists.txt`
- `main/entry.c`
- `main/firmgen_sources.cmake`
- `sdkconfig`
- `sdkconfig.defaults`
