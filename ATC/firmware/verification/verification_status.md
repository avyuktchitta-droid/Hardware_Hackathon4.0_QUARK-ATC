# Firmware Verification Status & Evidence Audit

**Scope:** Summary of all verification artifacts currently present in [`../FIRMWARE/`](../FIRMWARE/). No physical ATC assembly or actuator commissioning has been performed.

---

## 1. Recorded Evidence in Repository

| Variant | Artifact | Observed Evidence | Classification |
|---|---|---|---|
| **Arduino Reference** (`HH4_GlyphC6`) | [`evidence.jsonl`](../FIRMWARE/Arduino/HH4_GlyphC6/.firmgen/verification/evidence.jsonl) & [`image_1797568913326_0.png`](../FIRMWARE/Arduino/HH4_GlyphC6/sources/image_1797568913326_0.png) | Flashed to `ESP32-C6FH4` on `COM7` (`2026-12-18T05:41:11Z`, `verify: verified`); serial monitor screenshot shows `COM7` at `115200` baud with `proto_monitor` / `rtos` JSON packets and `HELP` in input box. | **TESTED ON DEVELOPMENT BOARD** *(board-level flash/boot only)* |
| **ESP-IDF** (`hh4_tool_changer`) | [`evidence.jsonl`](../FIRMWARE/ESP_IDF/hh4_tool_changer/.firmgen/verification/evidence.jsonl), [`board_probe.json`](../FIRMWARE/ESP_IDF/hh4_tool_changer/.firmgen/ml/board_probe.json), [`overview.md`](../FIRMWARE/ESP_IDF/hh4_tool_changer/firmware/docs/overview.md), [`last_build.log`](../FIRMWARE/ESP_IDF/hh4_tool_changer/.refact/last_build.log) | Build succeeded (`hh4_tool_changer.bin`, `0x2e780` bytes). 1st flash triggered TWDT panic on `hh4_controller` (`pdMS_TO_TICKS(1)` rounded to `0`). After clamping wait to `>= 1` tick, 2nd flash (`f2f94161d`) ran `15 s` cleanly on `COM7` (`ESP32-C6FH4`, 4 MB flash probed vs 2 MB header warning). Subsequent `STATUS` capture received 0 lines. | **TESTED ON DEVELOPMENT BOARD** *(boot verified; serial `STATUS` unverified)* |
| **Arduino Wi-Fi Console (`Active Rev 3`)** (`HH4_WiFi_Console`) | [`HH4_GlyphC6_wifi.ino`](../FIRMWARE/Arduino/HH4_WiFi_Console/HH4_GlyphC6_wifi/HH4_GlyphC6_wifi.ino), [`README.md`](../FIRMWARE/Arduino/HH4_WiFi_Console/README.md) | `1,037` lines (`41,414 B`). Fixed `zMove()` already-at-`TOP` hold, restored `IR_UNSET = -1`, added CRC-32 NVS persistence (`cal-explicit`) + `VERIFY_IR`/`legacyIrPending` guard + `CAL completeness=` UI reporting. Python static checks passed (`0` trailing ws/tabs, HTML parity `True`, `TOOL_FROM_CODE` valid); **not compiled or flashed locally** (`arduino-cli` absent). | **IMPLEMENTED IN SOFTWARE** / **SOURCE-AUDITED** |
| **Arduino Wi-Fi Console (`v2`, Superseded)** | [`Archive/HH4_WiFi_Console_v2/`](../FIRMWARE/Archive/HH4_WiFi_Console_v2/) | Preserved prior `911`-line release (`36,161 B`) and UI assets; no flash/runtime log. | **SUPERSEDED** |
| **Arduino Wi-Fi Console (`v1`, Superseded)** | [`Archive/HH4_WiFi_Console_v1/`](../FIRMWARE/Archive/HH4_WiFi_Console_v1/) | Preserved pre-revision `.ino` (`35,260 B`) and `README.md`; no flash/runtime log. | **SUPERSEDED** |
| **ESP-IDF Wireless** (`hh4_wireless`) | [`last_build.log`](../FIRMWARE/ESP_IDF/hh4_wireless/.refact/last_build.log), [`overview.md`](../FIRMWARE/ESP_IDF/hh4_wireless/firmware/docs/overview.md) | Build succeeded (`hh4_wireless.bin`, `0x2cdb0` bytes). Earlier capture printed `app: firmware started` (ELF `41aab2ed1`); `machine_port_start()` / wireless console integration not verified on hardware. | **IMPLEMENTED IN SOFTWARE** *(partial WIP)* / **DOCUMENTED BUT NOT VERIFIED** |

---

## 2. Pending Physical & Integration Verification

All items below remain **PENDING** until fabricated mechanical parts, custom PCB, and 12 V supply are assembled:
1. Electrical continuity, `12 V` / `5 V` / `3.3 V` rail checks, and `Limit1`–`Limit5` / `IR` logic-level tests on the physical `tooltool` PCB.
2. Unloaded `BENCH` commissioning (`READ`, `WATCH ON`, `MAG TRACE`, `Z JOG`, `LATCH US`) to measure actual calibration parameters (`pitchMin/Max`, `widthMin/Max`, `zMin/Max`, `openUs/closeUs`).
3. Console routing verification (`UART_NUM_0` GPIO 16/17 vs USB-C Serial/JTAG) if ESP-IDF builds are used.
4. Full `AUTO` tool-change cycle validation (`INIT`, `PICK`, `RETURN`, `TRANSFER`, `CHANGE`) across repeated runs.
