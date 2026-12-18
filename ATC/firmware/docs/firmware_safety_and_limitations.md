# Firmware Safety Policy & Limitations

**Scope:** Actual safety behaviour and gaps observed across [`HH4_GlyphC6_wifi.ino` (Active Rev 3)](../FIRMWARE/Arduino/HH4_WiFi_Console/HH4_GlyphC6_wifi/HH4_GlyphC6_wifi.ino), [`HH4_GlyphC6.ino`](../FIRMWARE/Arduino/HH4_GlyphC6/HH4_GlyphC6.ino), [`Archive/HH4_WiFi_Console_v1`](../FIRMWARE/Archive/HH4_WiFi_Console_v1/HH4_GlyphC6_wifi.ino), [`Archive/HH4_WiFi_Console_v2`](../FIRMWARE/Archive/HH4_WiFi_Console_v2/HH4_GlyphC6_wifi/HH4_GlyphC6_wifi.ino), [`hh4_tool_changer`](../FIRMWARE/ESP_IDF/hh4_tool_changer/), and [`hh4_wireless`](../FIRMWARE/ESP_IDF/hh4_wireless/).

---

## 1. Implemented Safety Interlocks

- **Safe Power-Up:** Boots `DISARMED` with `STEP = LOW`, `MAG = LOW`, `PWM = LOW`, Z enable released (`INPUT_PULLUP`), `mapValid = false`, and `heldKnown = false`.
- **Two-Step Arming & Empty-Spindle Gate:** `ARM AUTO CONFIRM` requires non-zero calibration (`readyForAuto()`), checks `!(TOP && BOTTOM)`, and relies on operator confirmation that the spindle is empty.
- **Z-Top Carousel Interlock:** In `AUTO`, `magazineStep()` checks `topClear()` (`TOP` pressed, `BOTTOM` released) on **every single half-step**.
- **Simultaneous Z Endpoint Protection:** Pressing both `TOP` and `BOTTOM` for `>= 15 ms` while armed triggers a latched `fault("Both Z endpoints are pressed")` (`loop()` / `hh4_inputs`).
- **Z-Stroke Watchdogs:** `zMove()` enforces origin switch release (`zReleaseMax`), rejects origin reassertion mid-stroke, rejects early target arrival (`< zMin`), enforces `zMax` pulse bounds, and aborts after `45 s`.
- **Retained-Hold Fault Policy (`AUTO`):** Entering `fault()` immediately pulls `STEP` `LOW`, turns off `MAG` coils, clears `mapValid` and `heldKnown`, and **intentionally retains `Z` enable hold and latch PWM in `AUTO`** so a lifted Scotch-yoke or held tool does not drop under gravity. Releasing hold requires explicit `DISARM CONFIRM` after physically supporting the mechanism.
- **Software `STOP`:** Accepted immediately during `pauseUs()` (Arduino) or via `console_task` atomic `cancel_code = 1` (ESP-IDF). **Software `STOP` is not a safety-rated emergency stop**; an independent physical power disconnect is required.

---

## 2. Known Limitations & Unverified Edge Cases

1. **No Closed-Loop Position, Stall, or Latch Feedback:** Both steppers run open-loop at constant speed (no acceleration profiles). A stalled motor, skipped step, or detached servo horn cannot be directly detected; `verifyTool(0)` after pickup only confirms the tool left the ID switches, not that the latch securely holds it.
2. **Calibration Persistence & IR Polarity (Resolved in Rev 3):** `HH4_WiFi_Console` Rev 3 persists calibration in NVS (`cal-explicit`, CRC-32 + bounds checks + `VERIFY_IR` / `legacyIrPending` guard) and boots with `IR_UNSET = -1` (blocking `AUTO` until explicit `SET IR`). `HH4_GlyphC6.ino` and ESP-IDF builds remain RAM-only. *(Archived `v2` defaulted `irActive = HIGH` and should not be used.)*
3. **Already-at-`TOP` Homing Hold (`zMove()`):** **Fixed in Rev 3** (`HH4_GlyphC6_wifi.ino:337–340` calls `setZEnabled(true)` before returning `true`). Still unpatched in `HH4_GlyphC6.ino:188–195` and archived `v1`/`v2`.
4. **Arduino `pickTool()` Unchecked Index:** In `.ino:312` (and `.wifi.ino:458`), `pickTool()` passes `toolPocket(tool)` directly to `goToPocket(source)` without guarding `-1` inside `pickTool()` (currently protected only by `autoCommand()` checking `toolPocket(tool) < 0` first; fixed inside `machine.c:308`).
5. **Broken Wire Ambiguity:** Normally-open switches with pull-ups read `HIGH` when open or unplugged, indistinguishable from `0` (`000` empty pocket or unpressed limit switch).
6. **Wi-Fi Link-Loss Setting (`.wifi.ino:38`):** `FAULT_ON_LINK_LOSS` is `false` in `v1`/`v2`/`v3`, so an issued move completes even if the browser disconnects; no transport ownership arbitration exists between USB Serial and WebSocket in `.wifi.ino`.
7. **ESP-IDF `UART_NUM_0`, `2 MB` Flash & Tick-Rate Details:** `hh4_tool_changer` and `hh4_wireless` configure `UART_NUM_0` on `GPIO 16/17` (NC on `tooltool` PCB), `CONFIG_ESPTOOLPY_FLASHSIZE="2MB"` (vs `4 MB` probed), and `CONFIG_FREERTOS_HZ = 100` (`10 ms` tick). Physical motion and command responsiveness remain **PENDING** verification.
