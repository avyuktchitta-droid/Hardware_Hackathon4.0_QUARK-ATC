# HH4 Wi-Fi tool changer

## Flash and connect

1. Extract the ZIP and open `HH4_GlyphC6_wifi/HH4_GlyphC6_wifi.ino` in Arduino IDE. Keep `index_html.h` next to the sketch. The sketch in this folder is the supplied firmware.
2. Install **WebSockets by Markus Sattler** in Library Manager. Use **ESP32C6 Dev Module** and your existing Glyph C6 upload settings.
3. Set `WIFI_SSID` and `WIFI_PASS` to the network you want to use. Set your own `WIFI_TOKEN` and fallback `AP_PASS` before flashing. The browser asks for the control token separately from the Wi-Fi password.
4. Upload, open Serial Monitor at **115200**, and send `WIFI` to get the controller IP. Join the same Wi-Fi network. If the board fell back to its own hotspot, join **HH4-ToolChanger** using the configured AP password, and use the IP reported by the sketch.
5. Open **http://hh4.local** or **http://<reported-IP>** in your browser. Enter the firmware token and choose **Connect Wi-Fi**. The page defaults to the hostname it was loaded from and uses WebSocket port **81**. The downloadable HTML is also usable as a local page with a manually entered address. Serving it from the ESP32 is the simplest option.

The token is sent to the board for authentication and is kept out of the local settings and command log. Use a trusted local network. The supplied firmware uses local HTTP and WebSocket without TLS.

## Operate

- **Read state** requests the controller mode, most recent sensor inputs, calibration and pocket inventory.
- **Machine setup** lets you send your measured calibration, arm AUTO and home/scan. Calibration stays in firmware RAM, and the page can save the SET lines in this browser. Re-send after restart. The page begins with no live calibration values.
- **Change to** requests one tool. **Tool sequence** sends the requested changes in order and optionally returns the last tool. Keep the page open during a sequence. **Simulator** exercises the controls without connecting to the board.
- **Command terminal** sends individual commands, including `HELP`, `WIFI`, `WATCH ON`, and the existing BENCH commands. Open the serial terminal only when you need diagnostics or the board's IP. When testing motion, use one control session.
- **STOP** sends the firmware's STOP command over Wi-Fi. Use the physical stop or power disconnect when you need to stop the machine regardless of network state. With the supplied link-loss setting, a move already sent can continue after disconnection. A reconnect reads state and leaves any new motion up to the operator.
