# Firmware GPIO Mapping & PCB Cross-Check

**Source Files:** [`HH4_GlyphC6_wifi.ino` (Active Rev 3)](../FIRMWARE/Arduino/HH4_WiFi_Console/HH4_GlyphC6_wifi/HH4_GlyphC6_wifi.ino) (lines 153–161, 853–862), [`HH4_GlyphC6.ino`](../FIRMWARE/Arduino/HH4_GlyphC6/HH4_GlyphC6.ino) (lines 13–18), [`app_config.h`](../FIRMWARE/ESP_IDF/hh4_tool_changer/firmware/configs/app_config.h) (lines 8–23), [`hh4_wiring.h`](../FIRMWARE/ESP_IDF/hh4_tool_changer/firmware/bsp/hh4_wiring.h)  
**Hardware Reference:** [`electronics_and_pcb_guide.md`](../../docs/Electronics/electronics_and_pcb_guide.md), [`tooltool.kicad_sch`](../../hardware/Electronics/tooltool.kicad_sch)

---

## 1. Complete Firmware GPIO Assignment Table

All four firmware implementations use identical actuator and sensor pin assignments on the Glyph C6 (ESP32-C6):

| GPIO | Glyph Label | Connected Subsystem | Function | Pin Mode / Direction | Active State | Documentation Status |
|---:|---|---|---|---|---|---|
| **18** | `D18` | ULN2003 `IN1` | Carousel coil phase A | `OUTPUT` (preloaded `LOW`) | Active `HIGH` | **MATCH** |
| **19** | `D19` | ULN2003 `IN2` | Carousel coil phase B | `OUTPUT` (preloaded `LOW`) | Active `HIGH` | **MATCH** |
| **20** | `D20` | ULN2003 `IN3` | Carousel coil phase C | `OUTPUT` (preloaded `LOW`) | Active `HIGH` | **MATCH** |
| **21** | `SCK` | ULN2003 `IN4` | Carousel coil phase D | `OUTPUT` (preloaded `LOW`) | Active `HIGH` | **MATCH** |
| **22** | `MO` | `J4` A4988 `STEP` | Z-axis step pulse (`4 µs` high; PCB `1/8` microstepping via `MS1/MS2=HIGH`, `MS3=LOW`) | `OUTPUT` (preloaded `LOW`) | Rising edge | **MATCH** *(legacy `MD` typo fixed in `HH4_WiFi_Console` Rev 2/3; `HH4_GlyphC6.ino:14` retains comment typo)* |
| **23** | `MI` | A4988 `DIR` | Z-axis direction | `OUTPUT` (preloaded `LOW`) | Configurable (`SET ZDIR`) | **MATCH** |
| **7** | `D7` | A4988 `EN` | Driver enable / torque hold | `OUTPUT_OPEN_DRAIN` (ON) / `INPUT_PULLUP` (OFF) | **Active `LOW`** | **MATCH** *(PCB `R6` `10 kΩ` pull-up to `3.3 V`)* |
| **6** | `D6` | MG90S `PWM` | Keyhole latch servo | `OUTPUT` (`LOW`) → `LEDC` 50 Hz, 14-bit | `900..2100 µs` pulse | **MATCH** |
| **3** | `A3` | Limit Switch 1 (`J5`) | Tool ID Bit 2 (**MSB / `SW1`**) | `INPUT_PULLUP` | **Active `LOW`** (`pressed == LOW`) | **MATCH** (`project_handoff_18.md`) |
| **2** | `A2` | Limit Switch 2 (`J6`) | Tool ID Bit 1 (**MID / `SW2`**) | `INPUT_PULLUP` | **Active `LOW`** (`pressed == LOW`) | **MATCH** (`project_handoff_18.md`) |
| **1** | `A1` | Limit Switch 3 (`J7`) | Tool ID Bit 0 (**LSB / `SW3`**) | `INPUT_PULLUP` | **Active `LOW`** (`pressed == LOW`) | **MATCH** (`project_handoff_18.md`) |
| **0** | `A0` | Limit Switch 4 (`J8`) | Z-axis top limit (`Z_TOP`) | `INPUT_PULLUP` | **Active `LOW`** (`pressed == LOW`) | **MATCH** (`project_handoff_18.md`) |
| **14** | `D14` | Limit Switch 5 (`J13`) | Z-axis bottom limit (`Z_BOTTOM`) | `INPUT_PULLUP` | **Active `LOW`** (`pressed == LOW`) | **MATCH** (`project_handoff_18.md`) |
| **4** | `SDA` | IR Sensor (`J2`, `3.3 V`) | Carousel index-hole signal (`Data_IR`) | `INPUT` (**no internal pull-up**) | `IR_UNSET` (`-1`) at boot; explicit `SET IR HIGH/LOW` required | **MATCH** |
| **16** | `TX` | `UART_NUM_0` TX | Console & telemetry TX *(ESP-IDF only)* | UART0 TX (`115200 8N1`) | N/A | **DISCREPANCY** — NC on `tooltool` PCB |
| **17** | `RX` | `UART_NUM_0` RX | Console RX *(ESP-IDF only)* | UART0 RX (`115200 8N1`) | N/A | **DISCREPANCY** — NC on `tooltool` PCB |

---

## 2. Electrical & Documentation Notes

1. **Five Limit Switches (`Limit1`–`Limit5`):** Every switch input enables the ESP32-C6 internal pull-up in addition to the PCB's external `10 kΩ` pull-ups (`R1`–`R5`). Unpressed = `HIGH`; pressed = `LOW`. Note that [`electronics_and_pcb_guide.md`](../../docs/Electronics/electronics_and_pcb_guide.md) marked `Limit1`–`Limit5` roles `"To be confirmed"`, whereas the firmware and [`project_handoff_18.md`](../../docs/Project_Management/project_handoff_18.md) assign `Limit1..3` to Tool ID (`MSB..LSB`) and `Limit4..5` to `Z_TOP` / `Z_BOTTOM`.
2. **Strapping / Shared Pins:** Per `electronics_and_pcb_guide.md` Section 4, GPIO `4` (`IR`), GPIO `14` (`Z_BOTTOM`, associated with onboard LED on some Glyph C6 boards), and GPIO `0` (`Z_TOP`, battery-measurement jumper) require physical HIGH/LOW voltage verification on the real PCB.
3. **ESP-IDF UART0 vs. USB-C Console Discrepancy:** The Arduino sketches use native USB Serial (`Serial` / `ARDUINO_USB_CDC_ON_BOOT`), matching the `tooltool` PCB where `TX`/`RX` (`GPIO 16/17`) are unconnected. The ESP-IDF projects (`hh4_tool_changer` and `hh4_wireless`) configure `UART_NUM_0` on `GPIO 16/17` (`CONFIG_ESP_CONSOLE_UART_DEFAULT=y`), leaving native USB Serial/JTAG secondary only.
