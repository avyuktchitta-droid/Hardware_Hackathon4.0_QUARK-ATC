# Firmware Variant Comparison

Active, reference, archived, and experimental firmware variants are organised under [`../FIRMWARE/`](../FIRMWARE/). Physical ATC assembly and end-to-end commissioning remain **PENDING** for all variants.

| Aspect | `Arduino/HH4_WiFi_Console/` (**Active Rev 3**) | `Arduino/HH4_GlyphC6/` (**Bench Reference**) | `ESP_IDF/hh4_tool_changer/` (**Experimental**) | `ESP_IDF/hh4_wireless/` (**WIP**) |
|---|---|---|---|---|
| **Framework** | Arduino-ESP32 3.x + `WebSocketsServer` + `Preferences` | Arduino-ESP32 3.x | ESP-IDF v5.5 | ESP-IDF v5.5 |
| **Source Size** | `1,037` lines (`41,414 B`) + `index_html.h` | `743` lines (`29,051 B`) | Multi-module C (`machine.c` `561` L) | Multi-module C + `control_owner.c` |
| **Status Classification** | `IMPLEMENTED IN SOFTWARE` / `SOURCE-AUDITED` | `IMPLEMENTED IN SOFTWARE` / `TESTED ON DEVELOPMENT BOARD` | `IMPLEMENTED IN SOFTWARE` / `TESTED ON DEVELOPMENT BOARD` | Partial WIP (`DOCUMENTED BUT NOT VERIFIED`) |
| **Calibration Persistence** | **NVS (`cal-explicit`, CRC-32, `64 B`, `VERIFY_IR`)** | RAM-only | RAM-only | RAM-only |
| **Boot `irActive` Default** | `-1` (`IR_UNSET`, explicit `SET IR` required) | `-1` (explicit `SET IR` required) | `-1` | `-1` |
| **`zMove()` Top-Hold Fix** | **Fixed (`setZEnabled(true)` before `return true`)** | Unpatched (returns `true` before enabling) | Separate port (`machine.c`) | Separate port (`machine.c`) |
| **Console Transport** | USB Serial (`115200`, `setTxTimeoutMs(0)`) + HTTP `:80` + WS `:81` | USB Serial (`115200`) | `UART_NUM_0` (`GPIO 16/17`, NC on PCB) | `UART_NUM_0` (`GPIO 16/17`, NC on PCB) |
| **PCB Schematic Annotations** | `J2/J4/J5–J10/J13`, `12 V` VMOT, `1/8` microstep | Legacy `MD` comment typo | `hh4_wiring.h` | `hh4_wiring.h` |
| **Wireless / Web UI** | Station + AP fallback + embedded HTML/JS (`Save to ESP32`) | None | None | WPA2 SoftAP only (`Web control not ready`) |
| **Control Ownership** | Single WS token (newest wins); Serial unarbitrated | USB Serial only | UART0 only | `control_owner.c` |
| **Watchdog & Telemetry** | WS heartbeat (`5 s` / `3 s`) | None | `5 s` TWDT (`PANIC=y`) + `10 Hz` JSON (`2 MB` flash cfg) | `5 s` TWDT (`PANIC=y`) + `10 Hz` JSON (`2 MB` flash cfg) |

> **Archived Revisions:** Pre-Rev-3 Wi-Fi releases are preserved in [`Archive/HH4_WiFi_Console_v1/`](../FIRMWARE/Archive/HH4_WiFi_Console_v1/) (`35,260 B`) and [`Archive/HH4_WiFi_Console_v2/`](../FIRMWARE/Archive/HH4_WiFi_Console_v2/) (`36,161 B`). See [`firmware_revision_audit.md`](firmware_revision_audit.md).
