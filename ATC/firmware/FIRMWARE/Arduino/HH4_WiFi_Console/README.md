# HH4 Wi-Fi tool changer

## Flash and connect

1. Extract the ZIP and open `HH4_GlyphC6_wifi/HH4_GlyphC6_wifi.ino` in Arduino IDE. Keep `index_html.h` next to the sketch. If updating an existing install, copy your Wi-Fi credentials and token into this revision.
2. Install **WebSockets by Markus Sattler** in Library Manager. Use **ESP32C6 Dev Module** and your existing Glyph C6 upload settings.
3. Set `WIFI_SSID` and `WIFI_PASS` to the network you want to use. Set your own `WIFI_TOKEN` and fallback `AP_PASS` before flashing. The browser asks for the control token separately from the Wi-Fi password.
4. Upload, open Serial Monitor at **115200**, and send `WIFI` to get the controller IP. Join the same Wi-Fi network. If the board fell back to its own hotspot, join **HH4-ToolChanger** using the configured AP password, and use the IP reported by the sketch.
5. Open **http://hh4.local** or **http://<reported-IP>** in your browser. Enter the firmware token and choose **Connect Wi-Fi**. The page defaults to the hostname it was loaded from and uses WebSocket port **81**. The downloadable HTML is also usable as a local page with a manually entered address. Serving it from the ESP32 is the simplest option.

The token is sent to the board for authentication and is kept out of the local settings and command log. Use a trusted local network. The supplied firmware uses local HTTP and WebSocket without TLS.

## Current PCB schematic

| Circuit | Wiring and firmware interpretation |
| --- | --- |
| J4, lift A4988 | STEP = MO/GPIO22, DIR = MI/GPIO23, EN = D7/GPIO7. EN is active low with the R6 10 kΩ pull-up. |
| J4, microstepping | MS1 and MS2 are tied to 3.3 V, MS3 to ground. The driver is set to **1/8** in hardware. RESET and SLEEP are tied to 3.3 V. |
| J9 and J10 | ULN2003 IN1 through IN4 use D18, D19, D20 and SCK. Servo PWM uses D6. Both connectors get 5 V from the buck. |
| J5/J6/J7, tool ID | Limit1, Limit2 and Limit3 use A3, A2 and A1 in MSB-to-LSB order. |
| J8/J13, lift limits | Limit4 is TOP on A0. Limit5 is BOTTOM on D14. Each switch uses NO and COM, with COM grounded. |
| J2, index sensor | Data_IR uses SDA/GPIO4, with 3.3 V sensor power. IR starts unset. Compare `READ` over a hole and over solid material. If the readings differ, enter `SET IR HIGH` for 1 over the hole or `SET IR LOW` for 0, then `SAVE CAL` while disarmed. |

J1 feeds the 12 V motor rail and 12 V-to-5 V buck. J12 is connected to the **12 V net** (“Extra 12V”). For bench testing, power the Glyph via its USB-C connector. The schematic shows no buck-to-Glyph-USB feed. Check connector polarity and both supply rails on the PCB before attaching loads.

Run `PINS`, `CONFIG` and `READ` while disarmed. Test each limit separately. In `CONFIG`, expect `A4988 PCB microstepping=1/8`. That line reports the schematic setting. The ESP32 has no feedback from the MS pins.

**Recalibrate lift travel in STEP pulses at 1/8 microstepping.** Old pulse counts may be for a different driver setting. Enter the measured values with `SET Z` and verify the physical travel direction with `SET ZDIR` before arming AUTO. The sketch starts disarmed.

[Glyph C6 pinout](https://github.com/pcbcupid/pcbcupid-docs/blob/main/documentation/modules/glyph/glyph-esp32c6/glyphc6-pinouts.mdx) · [A4988 microstep table and wiring](https://www.pololu.com/product/1182)

## Operate

- **Read state** requests the controller mode, most recent sensor inputs, calibration and pocket inventory.
- **Machine setup** lets you send your measured calibration, arm AUTO and home/scan. Use **Send** to apply SET lines temporarily. Check CONFIG, then use **Save to ESP32** while disarmed. The button stores the active board values, including partial calibration. The text box is a separate browser draft. Saving requires a physical board.
- **Change to** requests one tool. **Tool sequence** sends the requested changes in order and optionally returns the last tool. Keep the page open during a sequence. **Simulator** exercises the controls without connecting to the board.
- **Command terminal** sends individual commands, including `HELP`, `WIFI`, `WATCH ON`, and the existing BENCH commands. Open the serial terminal only when you need diagnostics or the board's IP. When testing motion, use one control session.
- **STOP** sends the firmware's STOP command over Wi-Fi. Use the physical stop or power disconnect when you need to stop the machine regardless of network state. With the supplied link-loss setting, a move already sent can continue after disconnection. A reconnect reads state and leaves any new motion up to the operator.

## Keeping calibration through power loss

Before uploading, copy any existing CONFIG values and keep your personal Wi-Fi settings. The previous RAM-only firmware cannot recover them after a reset. Leave full flash erase disabled.

1. Apply your measured SET commands over USB or Wi-Fi. CONFIG shows UNSAVED after changes.
2. With the board disarmed, issue SAVE CAL. Wait for CAL storage=SAVED before cutting power. Repeating the same save skips rewriting the record.
3. Reconnect after reboot and run CONFIG. LOADED means the version, layout size, microstepping, CRC and value checks passed. Compare all settings. Check CAL completeness separately. PARTIAL lists missing settings and blocks AUTO even when storage reports SAVED or LOADED. For missing IR, compare READ on and off the hole, then issue SET IR HIGH or SET IR LOW and SAVE CAL. COMPLETE means all calibration groups are configured.
4. STATUS should show DISARMED with no map and unknown spindle contents. Check the machine, verify the spindle is empty, then arm and run INIT only when mechanically ready.

VERIFY_IR means an older HIGH could have been the factory default. Other valid settings are retained. SAVE CAL is blocked until an explicit SET IR HIGH or SET IR LOW, even after other edits. The old record stays intact until the new save passes readback. Ordinary partial bench saves are still allowed. Older LOW was explicit. New saves use the cal-explicit key with the same v1 record and CRC. DEFAULTS means no saved record was found. INVALID or NVS_ERROR means the stored settings could not be used. Boot falls back to uncalibrated defaults. SAVE_ERROR means the write was not verified. Keep a copy of your SET commands, check storage and retry. Never assume a failed save persisted. A valid record cannot verify physical direction or travel after a wiring or mechanical change.
