# ATC Firmware Directory — HH4 Automatic Tool Changer

**Controller Target:** PCB Cupid Glyph C6 (`ESP32-C6FH4`, `4 MB` flash)  
**Hardware Status:** Source-audited & organised — **Physical mechanism commissioning and Rev 3 flashing remain PENDING**.

---

## 1. Active, Reference, Archived & Experimental Firmware

| Variant | Location | Role & Recommendation | Validation Classification |
|---|---|---|---|
| **Arduino Wi-Fi Console (`HH4_WiFi_Console` Rev 3)** | [`FIRMWARE/Arduino/HH4_WiFi_Console/`](FIRMWARE/Arduino/HH4_WiFi_Console/) | **Active Primary Firmware.** Dual USB Serial (`115200`) + HTTP (`:80`) / WS (`:81`) / mDNS (`hh4.local`) release (`41,414 B`, `1,037` lines). Fixes `zMove()` already-at-`TOP` holding torque, restores `IR_UNSET = -1`, adds validated `<Preferences.h>` NVS persistence (`SAVE CAL` / `"cal-explicit"`), blocks legacy `VERIFY_IR` saves until explicit `SET IR`, and reports `CAL completeness=` + `1/8` microstepping. | `IMPLEMENTED IN SOFTWARE` / `SOURCE-AUDITED` *(uncompiled locally)* |
| **Arduino USB Serial (`HH4_GlyphC6`)** | [`FIRMWARE/Arduino/HH4_GlyphC6/`](FIRMWARE/Arduino/HH4_GlyphC6/HH4_GlyphC6.ino) | **Minimal Wired Bench Reference.** Single-file cooperative `loop()` (`743` lines), USB Serial only (`115200`), zero Wi-Fi/WebSocket dependency, `irActive = -1` at boot. Useful for bare-bones electrical bring-up. | `IMPLEMENTED IN SOFTWARE` / `TESTED ON DEVELOPMENT BOARD` *(flash/boot on `COM7`)* |
| **Arduino No-IR Fallback (`HH4_ContactIndex`)** | [`FIRMWARE/Arduino/HH4_ContactIndex/`](FIRMWARE/Arduino/HH4_ContactIndex/HH4_ContactIndex.ino) | **Alternate Contact-Indexed Variant (`30,156 B`, `764` lines).** Omits IR sensor (`GPIO 4`) and indexes using the three tool-ID limit switches (`GPIO 3, 2, 1`, `idBits() != 0`); USB Serial (`115200`), RAM calibration, includes `zMove()` already-at-`TOP` hold fix. Requires all 4 holders present during `INIT`; cannot index while a tool is held. | `IMPLEMENTED IN SOFTWARE` *(alternate / uncompiled locally)* |
| **Archived Wi-Fi `v2` (`36,161 B`)** | [`FIRMWARE/Archive/HH4_WiFi_Console_v2/`](FIRMWARE/Archive/HH4_WiFi_Console_v2/) | Preserved prior revision (`911` lines; added `1/8` & schematic annotations, lacked NVS persistence, defaulted `irActive = HIGH`). | `SUPERSEDED` |
| **Archived Wi-Fi `v1` (`35,260 B`)** | [`FIRMWARE/Archive/HH4_WiFi_Console_v1/`](FIRMWARE/Archive/HH4_WiFi_Console_v1/) | Preserved initial Wi-Fi revision (`902` lines `.ino` + `README.md`; shared identical UI files with `v2`). | `SUPERSEDED` |
| **ESP-IDF Port (`hh4_tool_changer`)** | [`FIRMWARE/ESP_IDF/hh4_tool_changer/`](FIRMWARE/ESP_IDF/hh4_tool_changer/) | **Experimental / Not Ready for `tooltool` PCB.** 4-task FreeRTOS + `GPTimer` ISR (`5 s` TWDT). Blocked for `tooltool` PCB by `UART_NUM_0` (`GPIO 16/17`, NC on PCB), `2 MB` `sdkconfig` flash setting (`4 MB` chip), and unverified `STATUS`. | `IMPLEMENTED IN SOFTWARE` / `TESTED ON DEVELOPMENT BOARD` *(booted 15 s; `STATUS` returned 0 lines)* |
| **ESP-IDF Wireless (`hh4_wireless`)** | [`FIRMWARE/ESP_IDF/hh4_wireless/`](FIRMWARE/ESP_IDF/hh4_wireless/) | **Experimental Work-in-Progress.** SoftAP + `control_owner.c` arbitration + unserved `web/` draft; HTTP/WebSocket server **not implemented**. | `DOCUMENTED BUT NOT VERIFIED` *(WIP)* |

> **Preserved Archive:** [`HH4_WiFi_Console.zip`](HH4_WiFi_Console.zip) (`58.3 KB`, Rev 3 snapshot before `README.md` `"Extra 12V"` wording update; large `FIRMWARE.zip` archive was removed — all live firmware sources remain intact under [`FIRMWARE/`](FIRMWARE/)).

---

## 2. Firmware Documentation & Verification Index

- [`docs/firmware_revision_audit.md`](docs/firmware_revision_audit.md) — Revision audit matrix (`v1` → `v2` → `v3`), NVS & `zMove()` fix verification
- [`docs/firmware_architecture.md`](docs/firmware_architecture.md) — Execution models, queues/tasks, and Mermaid architecture diagram
- [`docs/firmware_gpio_mapping.md`](docs/firmware_gpio_mapping.md) — GPIO table cross-checked against `tooltool.kicad_sch` and `pcb_schematic_reference.jpeg`
- [`docs/firmware_operation.md`](docs/firmware_operation.md) — `DISARMED`/`BENCH`/`AUTO`, IR indexing, 3-bit ID (`T1=100..T4=011`), Scotch-yoke Z-axis, servo latch, and tool-change flowchart
- [`docs/firmware_safety_and_limitations.md`](docs/firmware_safety_and_limitations.md) — Safety interlocks, retained-hold fault policy, and remaining constraints
- [`docs/firmware_variant_comparison.md`](docs/firmware_variant_comparison.md) — Side-by-side comparison across all variants
- [`docs/FIRMWARE_TECHNICAL_ANALYSIS_FOR_CHATGPT.md`](docs/FIRMWARE_TECHNICAL_ANALYSIS_FOR_CHATGPT.md) — Self-contained line-by-line engineering reference (baseline audit + Rev 2/Rev 3 notes)
- [`verification/verification_status.md`](verification/verification_status.md) — Dev-board evidence, Python static checks, and pending physical commissioning tests
