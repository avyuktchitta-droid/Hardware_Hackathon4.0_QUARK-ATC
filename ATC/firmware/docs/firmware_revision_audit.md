# Firmware Revision Audit — `HH4_WiFi_Console` (`v1` → `v2` → Active `v3`)

**Initial Rev 2 Audit Date:** `2026-12-18` · **Final Rev 3 Promotion:** `2026-12-19`  
**Active Rev 3 Source:** [`HH4_GlyphC6_wifi.ino`](../FIRMWARE/Arduino/HH4_WiFi_Console/HH4_GlyphC6_wifi/HH4_GlyphC6_wifi.ino) (`41,414 B`, `1,037` lines) + [`README.md`](../FIRMWARE/Arduino/HH4_WiFi_Console/README.md) (`6,458 B`)  
**Archived Revisions:** [`Archive/HH4_WiFi_Console_v2/`](../FIRMWARE/Archive/HH4_WiFi_Console_v2/) (`36,161 B`, `911` lines) · [`Archive/HH4_WiFi_Console_v1/`](../FIRMWARE/Archive/HH4_WiFi_Console_v1/) (`35,260 B`, `902` lines)  
**Baseline Reference Audit:** [`FIRMWARE_TECHNICAL_ANALYSIS_FOR_CHATGPT.md`](FIRMWARE_TECHNICAL_ANALYSIS_FOR_CHATGPT.md)  
**Sections 1–6 record the historical Rev 2 audit; Section 7 records the final Rev 3 resolutions.**

---

## 1. Summary of Newly Received Revision

Inspection (`SHA-256` and unified line diff) against all existing firmware variants shows that **only two files changed** inside `HH4_WiFi_Console.zip`:

1. `HH4_GlyphC6_wifi/HH4_GlyphC6_wifi.ino`: `35,260 B` (`902` lines) → `36,161 B` (`911` lines), `+901 B` / `+9` lines net.
2. `HH4_WiFi_Console/README.md`: `2,542 B` (`38` lines) → `4,488 B` (`38` lines) — adds a `## Current PCB schematic` section matching the `tooltool` schematic.

All other files remain **byte-for-byte unchanged**:
- `index_html.h` (`64,938 B`) and `HH4_WiFi_Console.html` (`64,833 B`): identical `SHA-256` to v1 (deduplicated; single current copy kept in [`Arduino/HH4_WiFi_Console/`](../FIRMWARE/Arduino/HH4_WiFi_Console/)).
- `Arduino/HH4_GlyphC6/HH4_GlyphC6.ino` (`29,051 B`, `743` lines): untouched.
- `ESP_IDF/hh4_tool_changer/` & `ESP_IDF/hh4_wireless/`: untouched.

---

## 2. Architecture Comparison (Previous vs. Revised)

- **Execution Model:** **Unchanged.** `HH4_GlyphC6_wifi.ino` retains the exact single motion-owner `loop()` + `netTask` (FreeRTOS core task, stack `10 KB`, priority `1`, `inQ`/`outQ` queues) design from v1.
- **What Changed in Code (`HH4_GlyphC6_wifi.ino` lines `149–171`, `205`, `507`, `751–757`):**
  1. Added PCB schematic net annotations matching `tooltool.kicad_sch` (`J9` ULN2003 `5 V`, `J4` A4988 `VMOT 12 V`, `R6` pull-up on active-low `EN`, `J10` servo, `J5–J7` Tool ID, `J8` `TOP`, `J13` `BOTTOM`, `J2` IR `3.3 V`) and fixed the `MO (handoff MD)` comment typo to `MO/MI`.
  2. Added `constexpr uint8_t Z_MICROSTEP_DIVISOR = 8;` (`MS1/MS2 high, MS3 low` fixed on the `tooltool` PCB) and prints `1/8` microstepping in `CONFIG` (`showConfig()`, line `507`) and `PINS` (`dispatch()`, line `753`).
  3. Added `constexpr uint8_t DEFAULT_INDEX_ACTIVE_LEVEL = HIGH;` (line `157`, annotated as `"Bench sensor: high over the hole"`) and changed boot initialisation in `MachineConfig` from `int irActive = -1;` to `int irActive = DEFAULT_INDEX_ACTIVE_LEVEL;` (line `162`).
  4. Added schematic summary details to `PINS` output while preserving the final line (`Z_TOP=A0/0 Z_BOTTOM=D14/14 INDEX_IR=SDA/4`) for the web terminal matcher (`lines 751–759`).

---

## 3. Fix Verification Matrix (Against Previous Firmware Audit)

| Previous Issue | New Implementation (`HH4_WiFi_Console` Rev 2 & Current Tree) | Evidence (File, Symbol, Line Numbers) | Status |
|---|---|---|---|
| **1. ESP-IDF Console on NC Pins (`UART_NUM_0` GPIO `16/17`)** | `hh4_tool_changer` and `hh4_wireless` remain untouched and still configure `UART_NUM_0` TX=`16`, RX=`17` (`CONFIG_ESP_CONSOLE_UART_DEFAULT=y`). Arduino `.ino` builds already use native USB Serial (`115200`, `Serial.setTxTimeoutMs(0)`). | `ESP_IDF/hh4_tool_changer/firmware/configs/app_config.h:22-23`, `sdkconfig:917-927`; `hh4_wireless/app_config.h:25-26`, `sdkconfig:966-976`; `HH4_GlyphC6_wifi.ino:881-885` | **NOT FIXED** *(ESP-IDF still mismatched; Arduino uses USB Serial)* |
| **2. ESP32 Flash Size Mismatch (`2 MB` vs `4 MB` Probed)** | Both ESP-IDF `sdkconfig` files remain untouched at `CONFIG_ESPTOOLPY_FLASHSIZE="2MB"` (`board_probe.json` detected `4 MB` on `ESP32-C6FH4`). Arduino sketches rely on external Arduino IDE board settings. | `hh4_tool_changer/sdkconfig:590,597`; `hh4_wireless/sdkconfig:590,597`; `.firmgen/ml/board_probe.json` | **NOT FIXED** |
| **3. FreeRTOS TWDT & `100 Hz` Tick Timing (`hh4_tool_changer`)** | `hh4_tool_changer` and `hh4_wireless` untouched (`CONFIG_FREERTOS_HZ=100`, `CONFIG_ESP_TASK_WDT_PANIC=y`, `TIMEOUT_S=5`, `10 ms` minimum `hh4_inputs` poll cadence). Arduino `.ino` builds use cooperative `loop()` + `pauseUs()`. | `hh4_tool_changer/sdkconfig:930-934,977`; `hh4_tool_changer/firmware/platforms/esp32/machine_port.c:236-263` | **NOT FIXED** |
| **4. RAM-Only Calibration (No NVS Persistence)** | All calibration parameters (`MachineConfig cfg` / `calibration_t`) remain volatile in RAM and reset to `0` (`pitchMin`, `zMin`, `openUs`, `closeUs`) or `-1` (`zUpLevel`) on every reboot. Only `irActive` changed to default `HIGH`. | `HH4_GlyphC6_wifi.ino:161-178`; `HH4_GlyphC6.ino:22-37`; static check confirmed no `Preferences` / NVS calls for calibration | **NOT FIXED** |
| **5. Carousel IR Indexing Polarity & Algorithm** | Relative homing (`scanInventory`), edge debounce, width/pitch tolerances, backlash take-up (`approach`), and 4-pocket closure (`advanceIndex`) are unchanged. **However**, setting `irActive = HIGH` at boot (`.ino:162`) lets `readyForAuto()` (`.ino:674-677`) pass without running `READ`/`SET IR` first. | `HH4_GlyphC6_wifi.ino:157,162,285-324,395-451,674-677` | **NEW REGRESSION** *(risk: if mounted IR pulls `LOW` over hole, `AUTO` arms with wrong polarity unless overridden via `SET IR LOW`)* |
| **6. Three-Bit Tool ID Mapping (`T1=100..T4=011`)** | GPIO `{3, 2, 1}` (`INPUT_PULLUP`, active `LOW`) and `TOOL_FROM_CODE[] = {0, 3, 2, 4, 1, 255, 255, 255}` remain unchanged (`000=0, 100=T1, 010=T2, 001=T3, 011=T4`, `101/110/111=255`). | `HH4_GlyphC6_wifi.ino:153,159,246-263`; Python verification script confirmed exact mapping | **NOT APPLICABLE** *(matched in code previously; physical switches pending)* |
| **7. Scotch-Yoke Z-Axis (`1/8` Microstepping & Homing Hold)** | Explicitly documents PCB `J4` nets (`12 V` VMOT, `R6` `10 kΩ` pull-up on `EN`), defines `Z_MICROSTEP_DIVISOR = 8` (`MS1=H, MS2=H, MS3=L`), and prints `1/8` in `CONFIG`/`PINS`. **Unresolved:** `zMove()` still returns `true` without calling `setZEnabled(true)` if `Z_TOP` is already pressed at homing start (`minimum == 0`), and `zMin..zReleaseMax` remain `0` uncalibrated. | `HH4_GlyphC6_wifi.ino:151-156,170-171,205,333,507,752-753`; `README.md` (`Current PCB schematic`) | **PARTIALLY FIXED** *(PCB `1/8` microstep & schematic nets documented; `zMove` homing hold gap and uncalibrated stroke counts remain)* |
| **8. Servo Latch Feedback (`MG90S`, GPIO `6` / `J10`)** | PWM timing (`LEDC` `50 Hz`, `14-bit`, `900..2100 µs`) and open-loop settle (`350 ms`) are unchanged. No physical latch feedback switch exists in firmware or PCB. | `HH4_GlyphC6_wifi.ino:152,184-199,382-393,754` | **NOT FIXED** *(hardware has no latch sensor)* |
| **9. Hardware E-Stop, Fault Hold & `pickTool` Guard** | No dedicated hardware E-stop exists (software `STOP` only). `AUTO` `fault()` intentionally retains `Z` hold and servo PWM. In `HH4_GlyphC6_wifi.ino:453-455`, `pickTool()` still passes `toolPocket(tool)` directly without a `-1` guard inside `pickTool()` (guarded upstream in `autoCommand` line `716`). | `HH4_GlyphC6_wifi.ino:211-225,453-455,716,781-790` | **NOT FIXED** |
| **10. Wireless Ownership & `hh4_wireless` Server** | `HH4_GlyphC6_wifi.ino:34` keeps `FAULT_ON_LINK_LOSS = false` and allows unarbitrated interleaved commands between USB Serial and single-client WebSocket (`netTask`). `hh4_wireless` still lacks HTTP/WebSocket servers. | `HH4_GlyphC6_wifi.ino:34,119-147,834-866`; `ESP_IDF/hh4_wireless/platforms/esp32/wireless_runtime.c:107` | **NOT FIXED** |
| **11. `tooltool` Schematic Typo & Net Reporting (`MO/MI`, `12 V`)** | Removed `"handoff MD"` typo; aligned `PINS` and `README.md` with `J2, J4, J5–J10, J13`, `12 V` VMOT, `5 V` ULN2003/servo, `3.3 V` IR, and active-LOW `NO->COM` limit switch wiring; corrected `24 V` legacy confusion in `README.md`. | `HH4_GlyphC6_wifi.ino:149-157,751-757`; `Arduino/HH4_WiFi_Console/README.md` | **FIXED IN CODE, NOT HARDWARE VERIFIED** |

---

## 4. Remaining Defects, Regressions & Risks

1. **New Risk (`irActive = HIGH` Default):** In [`HH4_GlyphC6_wifi.ino:157,162`](../FIRMWARE/Arduino/HH4_WiFi_Console/HH4_GlyphC6_wifi/HH4_GlyphC6_wifi.ino), booting with `irActive = HIGH` satisfies `readyForAuto()` immediately for IR polarity, whereas [`HH4_GlyphC6.ino:23`](../FIRMWARE/Arduino/HH4_GlyphC6/HH4_GlyphC6.ino) boots with `irActive = -1` so the operator *must* test the sensor (`READ`) and run `SET IR HIGH|LOW`. **Mitigation before powered testing:** Always run `READ` over hole vs solid disc and verify polarity explicitly with `SET IR`.
2. **Homing Hold Edge Case (`zMove` line `333`):** If `Z_TOP` is already pressed when `INIT` or `Z HOME CONFIRM` runs (`seekEndpoint && minimum == 0`), [`zMove()`](../FIRMWARE/Arduino/HH4_WiFi_Console/HH4_GlyphC6_wifi/HH4_GlyphC6_wifi.ino#L326-L337) returns `true` without calling `setZEnabled(true)`.
3. **ESP-IDF Blockers Left Unresolved:** Neither `hh4_tool_changer` nor `hh4_wireless` can communicate over the `tooltool` PCB USB-C port reliably until `CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG=y` (instead of `UART_NUM_0` on NC pins `16/17`) and `CONFIG_ESPTOOLPY_FLASHSIZE="4MB"` are updated and tested on hardware.
4. **Local Toolchain Absence:** `arduino-cli`, `idf.py`, `gcc`, and `clang` are **not installed** in the verification host environment; compilation of `HH4_WiFi_Console` Rev 2 could not be executed locally.

---

## 5. Checks Executed (Software / Static Only)

| Check | Outcome | Scope & Notes |
|---|---|---|
| `SHA-256` & Unified Diff (`v1` -> `Rev 2`) | **PASS** | Verified exact changes isolated to `HH4_GlyphC6_wifi.ino` (`+9` lines, `+901 B`) and `README.md`; `index_html.h` & `HH4_WiFi_Console.html` unchanged. |
| HTML vs `index_html.h` Parity | **PASS** | Verified standalone `HH4_WiFi_Console.html` (`64,828` stripped chars) matches `INDEX_HTML` raw literal inside `index_html.h` byte-for-byte. |
| `TOOL_FROM_CODE[]` Lookup Verification | **PASS** | Static Python evaluation confirmed `100=T1, 010=T2, 001=T3, 011=T4, 000=0, 101/110/111=255` across `HH4_GlyphC6.ino`, `HH4_GlyphC6_wifi.ino` (v1 & Rev 2). |
| GPIO & Schematic Constant Parity | **PASS** | Verified identical 14 operational GPIOs across all Arduino and ESP-IDF builds; confirmed `Z_MICROSTEP_DIVISOR = 8` and `J*` net notes in Rev 2. |
| Arduino / ESP-IDF Compilation | **NOT EXECUTED** | Blocked by absence of `arduino-cli` and `idf.py` toolchains in this workspace; no board flash/runtime test performed for Rev 2. |

---

## 6. Current Reference Recommendation & Commissioning Prerequisites

- **Current Active Release (Rev 3):** [`Arduino/HH4_WiFi_Console/`](../FIRMWARE/Arduino/HH4_WiFi_Console/) (`41,414 B`, `1,037` lines) — matches all `tooltool` schematic nets and `1/8` A4988 microstepping, resolves `zMove()` top-hold and `IR_UNSET`, and adds validated NVS persistence (`SAVE CAL`). See Section 7.
- **Minimal Wired Bench Commissioning Reference:** [`Arduino/HH4_GlyphC6/HH4_GlyphC6.ino`](../FIRMWARE/Arduino/HH4_GlyphC6/HH4_GlyphC6.ino) — simplest single-loop USB Serial build, already has dev-board flash evidence (`COM7`), and enforces `irActive = -1` (must run `SET IR`).
- **Experimental / Not PCB-Ready:** [`ESP_IDF/hh4_tool_changer/`](../FIRMWARE/ESP_IDF/hh4_tool_changer/) and [`ESP_IDF/hh4_wireless/`](../FIRMWARE/ESP_IDF/hh4_wireless/) — keep preserved for reference; do not deploy on `tooltool` PCB without fixing console routing and flash size.

---

## 7. Revision 3 Resolution Update (`v2` → Active `v3`, `2026-12-19`)

The final active **`HH4_WiFi_Console` Rev 3** release (`41,414 B`, `1,037` lines) has been promoted into [`../FIRMWARE/Arduino/HH4_WiFi_Console/`](../FIRMWARE/Arduino/HH4_WiFi_Console/), with prior Rev 2 archived under [`../FIRMWARE/Archive/HH4_WiFi_Console_v2/`](../FIRMWARE/Archive/HH4_WiFi_Console_v2/) and initial v1 under [`../FIRMWARE/Archive/HH4_WiFi_Console_v1/`](../FIRMWARE/Archive/HH4_WiFi_Console_v1/).

| Previously Open Item (Rev 2) | Rev 3 Implementation & Evidence | Status |
|---|---|---|
| **`zMove()` already-at-`TOP` holding torque** | `HH4_GlyphC6_wifi.ino:337–340`: calls `setZEnabled(true)` before returning `true` when `seekEndpoint && minimum == 0` (`Z HOME CONFIRM` / `INIT`). | **FIXED IN CODE, NOT HARDWARE VERIFIED** |
| **Default `irActive = HIGH` bypassing calibration** | `HH4_GlyphC6_wifi.ino:161,166,698,777–780`: removed `DEFAULT_INDEX_ACTIVE_LEVEL`, restored `IR_UNSET = -1`, updated `readyForAuto()` to check `validCal(cfg) && cfg.irActive != IR_UNSET`. | **FIXED IN CODE, NOT HARDWARE VERIFIED** |
| **RAM-only calibration (no NVS persistence)** | `HH4_GlyphC6_wifi.ino:506–614`: `<Preferences.h>` namespace `"hh4-atc"`, key `"cal-explicit"`, zero-padding `64 B` `CalRecord` (`magic`, `version`, `microsteps = 8`, IEEE CRC-32, `validCal()`), read-back `memcmp` verification, safe `DEFAULTS`/`INVALID`/`NVS_ERROR` fallbacks. | **FIXED IN CODE, NOT HARDWARE VERIFIED** |
| **Legacy `"cal"` implicit-`HIGH` migration** | `HH4_GlyphC6_wifi.ino:513,566–574,593–596,676,721`: sets `legacyIrPending = true` / `calState = "VERIFY_IR"`, resets `cfg.irActive = IR_UNSET`, blocks `SAVE CAL` even after other `SET` commands until explicit `SET IR HIGH/LOW`. | **FIXED IN CODE, NOT HARDWARE VERIFIED** |
| **Completeness reporting & UI sync** | `showCalStatus()` (`lines 579–589`) emits `CAL completeness=COMPLETE|PARTIAL missing=...` and `CAL storage=...`; `HH4_WiFi_Console.html:514–516,792` parses and displays missing groups (`HTML`/`index_html.h` parity verified, `65,855` stripped chars). | **FIXED IN CODE, NOT HARDWARE VERIFIED** |

> **Still Open (Unchanged by Design or Hardware):** `arduino-cli` / compilation not yet run on Rev 3; `FAULT_ON_LINK_LOSS = false`; no USB/WS session lock; open-loop steppers/latch (no lock confirmation sensor); no hardware E-stop; ESP-IDF `UART_NUM_0` / `2 MB` flash config untouched.

