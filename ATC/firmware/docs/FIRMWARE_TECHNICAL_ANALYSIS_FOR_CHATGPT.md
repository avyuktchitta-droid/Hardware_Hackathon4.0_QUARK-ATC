# HH4 Automatic Tool Changer (ATC) — Comprehensive Firmware Technical Analysis

> **Document Purpose:** Self-contained technical audit and architectural explanation of the Team Quark HH4 / PS07 Automatic Tool Changer firmware (`ATC/firmware/`). Every explanation traces actual source files, functions, and line numbers observed in the repository and distinguishes implemented behaviour from documented design intent.  
> **Stage 2.1 Revision Notice:** Section 17 documents the subsequent `HH4_WiFi_Console` Rev 2 update (`911` lines, `36,161 B`) and links the clean `FIRMWARE/{Arduino,ESP_IDF,Archive,my_firmware}/` layout; historical Sections 1–16 findings are preserved intact. See also [`firmware_revision_audit.md`](firmware_revision_audit.md).

---

## 1. Executive Summary

### What Exists in the Firmware Repository
The `ATC/firmware/FIRMWARE/` directory targets the **ESP32-C6** (`Glyph C6` / `ESP32-C6FH4`) and contains **four distinct firmware families** (plus archived `HH4_WiFi_Console_v1` and `HH4_WiFi_Console_v2`):

1. **`HH4_GlyphC6 - Copy/HH4_GlyphC6.ino`** (743 lines) — **Reference Arduino-ESP32 3.x single-file USB Serial firmware.** Implements the full command parser, calibration store, `DISARMED`/`BENCH`/`AUTO` state machine, carousel IR indexing, 3-bit tool ID, Scotch-yoke Z-axis control, and MG90S latch PWM.
2. **`HH4_WiFi_Console - Copy/HH4_GlyphC6_wifi/HH4_GlyphC6_wifi.ino`** (902 lines + embedded `index_html.h` / `HH4_WiFi_Console.html`) — **Arduino-ESP32 3.x Wi-Fi + WebSocket Console firmware.** Preserves the exact motion/control logic of `HH4_GlyphC6.ino` while adding a FreeRTOS `netTask` serving an HTTP console (port `80`), WebSocket server (port `81`), and mDNS (`hh4.local`).
3. **`HH4_GlyphC6 - Copy/hh4_tool_changer/`** — **ESP-IDF v5.5 layered C firmware.** Ports `HH4_GlyphC6.ino` into a 4-task static FreeRTOS architecture (`hh4_inputs`, `hh4_controller`, `hh4_console`, `hh4_telemetry`) with hardware `GPTimer` one-shot ISR step timing, `LEDC` PWM, Task Watchdog (`5 s`), `UART_NUM_0` console (GPIO 16/17), and 10 Hz `hh4.v1` JSON telemetry. **Compiled and flashed to COM7 (`ESP32-C6FH4`)**, though command responsiveness and physical motion remain unverified.
4. **`HH4_GlyphC6 - Copy/hh4_wireless/`** — **ESP-IDF v5.5 partial wireless port (work-in-progress).** Adds a standalone WPA2 SoftAP (`wireless_runtime.c`) and serial/Wi-Fi ownership state machine (`control_owner.c`), **but does not implement an HTTP or WebSocket server** (`wireless_runtime.c:107` logs `"Web control not ready."`, and `web/` is an unserved frontend draft).

### Key Takeaways (Actual Behaviour vs. Documentation)
- **Core Hardware Logic Matches Docs:** GPIO pins, active-LOW switch logic (`10 kΩ` pull-ups on 5 limit switches, no internal pull-up on IR), `T1=100, T2=010, T3=001, T4=011` lookup table, relative `P1` homing on first detected IR opening, and separate IR indexing vs. 3-bit switch ID all match the documented hardware architecture.
- **No Acceleration & Open-Loop Stepping:** Both stepper axes (`28BYJ-48` half-step and `NEMA 17` step/dir) run at constant pulse periods without acceleration ramps, closed-loop encoders, or motor stall/disconnect detection.
- **RAM-Only Calibration:** All calibration values (`MachineConfig` / `calibration_t`) are zeroed/unset on every boot and reset. There is no NVS persistence for machine calibration.
- **UART Console Discrepancy in ESP-IDF Builds:** The `.ino` builds use native USB Serial, whereas `hh4_tool_changer` and `hh4_wireless` bind `UART_NUM_0` to GPIO 16/17 (which are marked no-connect on the `tooltool` PCB schematic).
- **Testing Status:** No physical tool-changing, motor commissioning, or mechanical integration tests have been verified in logs; `evidence.jsonl` shows only boot/watchdog captures on an isolated ESP32-C6 board (`COM7`).

---

## 2. Repository File Inventory

### 2.1 Top-Level Layout (`ATC/firmware/`)
| Path | Type | Role / Status |
|---|---|---|
| `ATC/firmware/README.md` | Markdown | Current firmware index, selection guidance, and variant summary |
| `ATC/firmware/HH4_WiFi_Console.zip` | Archive (`58.3 KB`) | Rev 3 Wi-Fi Console archive snapshot (`FIRMWARE.zip` removed to keep repo compact) |
| `ATC/firmware/FIRMWARE/Arduino/HH4_GlyphC6/` | Reference project | `HH4_GlyphC6.ino`, `.firmgen/`, and `sources/` (moved from `HH4_GlyphC6 - Copy/`) |
| `ATC/firmware/FIRMWARE/Arduino/HH4_WiFi_Console/` | Revised project (Rev 2) | `HH4_GlyphC6_wifi.ino` (`911` lines), `index_html.h`, `HH4_WiFi_Console.html`, and `README.md` |
| `ATC/firmware/FIRMWARE/Archive/HH4_WiFi_Console_v1/` | Superseded v1 backup | Pre-revision `HH4_GlyphC6_wifi.ino` (`902` lines, `35,260 B`) and v1 `README.md` (`2,542 B`) |
| `ATC/firmware/FIRMWARE/ESP_IDF/hh4_tool_changer/` & `hh4_wireless/` | ESP-IDF v5.5 projects | Layered RTOS C port & partial wireless WIP |
| `ATC/firmware/FIRMWARE/my_firmware/` | Empty folder | Contains only an empty `sources/` directory |

### 2.2 Arduino Projects
| File | Size | Role |
|---|---|---|
| `HH4_GlyphC6 - Copy/HH4_GlyphC6.ino` | 29,051 B (743 lines) | Reference USB Serial Arduino-ESP32 3.x controller |
| `HH4_GlyphC6 - Copy/sources/image_1797568913326_0.png` | 171,647 B | Screenshot of `COM7` serial monitor showing `proto_monitor` / `rtos` JSON telemetry and `HELP` typed |
| `HH4_GlyphC6 - Copy/.firmgen/verification/evidence.jsonl` | 434 B | Single flash-and-watch verification log entry on `COM7` (`ESP32-C6FH4`) |
| `HH4_WiFi_Console - Copy/HH4_GlyphC6_wifi/HH4_GlyphC6_wifi.ino` | 35,260 B (902 lines) | Arduino-ESP32 3.x controller + Wi-Fi/HTTP/WebSocket task (`WebSocketsServer` by Markus Sattler) |
| `HH4_WiFi_Console - Copy/HH4_GlyphC6_wifi/index_html.h` | 64,938 B | PROGMEM C header embedding the HTML/JS console |
| `HH4_WiFi_Console - Copy/HH4_WiFi_Console.html` | 64,833 B | Standalone browser console copy (`SHA-256` differs from `index_html.h` only by C header wrapper) |
| `HH4_WiFi_Console - Copy/README.md` | 2,542 B | Setup, library, and operating guide for the Wi-Fi sketch |

### 2.3 ESP-IDF Project 1: `HH4_GlyphC6 - Copy/hh4_tool_changer/`
| File | Role |
|---|---|
| `CMakeLists.txt`, `main/CMakeLists.txt`, `main/firmgen_sources.cmake` | ESP-IDF v5.5 project and `main` component build configuration (`COMPONENTS main`) |
| `sdkconfig`, `sdkconfig.defaults` | Target `esp32c6`, `CONFIG_ESPTOOLPY_FLASHSIZE="2MB"`, `CONFIG_FREERTOS_HZ=100`, `CONFIG_ESP_TASK_WDT_EN=y`, `TIMEOUT_S=5`, `PANIC=y`, `CONSOLE_UART_DEFAULT=y` (UART0 115200) |
| `main/entry.c` | Entry point `app_main()`: starts `firmgen_telemetry`, `firmgen_proto_monitor`, and `app_start()` |
| `firmware/app/app.h`, `firmware/app/app.c` | Calls `machine_port_start()` |
| `firmware/bsp/board.h`, `board.c`, `hh4_wiring.h` | Declarative pin arrays (`BOARD_HH4_OUTPUT_PINS`, `BOARD_HH4_INPUT_PINS`) and active levels (`0`) |
| `firmware/configs/app_config.h`, `build_config.h`, `feature_config.h`, `platform_config.h` | Compile-time GPIO definitions, queue/stack sizes, timings, and debounce constants |
| `firmware/interfaces/machine_port.h` | Hardware/RTOS abstraction boundary (`machine_signal_t`, `machine_snapshot_t`, `machine_port_*`) |
| `firmware/services/machine.h`, `firmware/services/machine.c` | Core ATC command parser, calibration, inventory, and motion sequences (561 lines) |
| `firmware/platforms/esp32/machine_port.c` | ESP-IDF GPIO, LEDC, GPTimer ISR, UART0, TWDT, and 4 static FreeRTOS tasks (316 lines) |
| `firmware/osal/osal.h`, `firmware/platforms/esp32/osal_freertos.c` | Generic OSAL wrappers (unused by `machine.c`/`machine_port.c`, which use `machine_port_*` directly) |
| `firmware/utils/helpers/*`, `firmware/utils/logger/*` | Thin utility headers/helpers |
| `components/firmgen_telemetry/*` | Auto-included profiling/proto-monitor telemetry component |
| `tools/capture_telemetry.py` | Host Python script (`pyserial`, 115200 baud) capturing `hh4.v1` JSON lines to `.jsonl`/`.csv` |
| `.firmgen/verification/evidence.jsonl`, `.firmgen/ml/board_probe.json`, `.refact/last_build.log` | Build logs and `COM7` flash/boot logs (showing 1st build TWDT panic on `hh4_controller`, 2nd build `f2f94161d` 15 s boot capture) |

### 2.4 ESP-IDF Project 2: `HH4_GlyphC6 - Copy/hh4_wireless/`
Contains the same layered structure as `hh4_tool_changer`, **plus**:
- `firmware/interfaces/controller_runtime.h`, `control_link.h`, `wireless_runtime.h` — transport-neutral command submission and Wi-Fi runtime contracts.
- `firmware/services/control_owner.h`, `control_owner.c` — pure ownership state machine (`NONE`, `SERIAL`, `WIFI`, `takeover_pending`).
- `firmware/platforms/esp32/wireless_runtime.c` — NVS-backed random 32-hex-char WPA2 SoftAP (`HH4-<MAC>`), **without** HTTP/WebSocket servers.
- `firmware/platforms/esp32/machine_port.c` (374 lines) — adds `CONTROL SERIAL`, `CONTROL TAKEOVER`, `WIFI INFO`, and `control_link_submit()`.
- `firmware/services/machine.c` (567 lines) — preserves asynchronous `cancel_reason` in `pause_us()` and `z_move()`.
- `web/index.html`, `web/app.js`, `web/style.css`, `web/README.md` — unserved frontend draft expecting JSON WebSocket `/ws`.
- **Entry Point Note:** `hh4_wireless/main/entry.c` calls `app_start()` (`firmware/app/app.c`), which starts both `controller_runtime_start()` and `wireless_runtime_start()`.

---

## 3. Software Architecture

### 3.1 Frameworks & Execution Models

1. **Arduino-ESP32 (`HH4_GlyphC6.ino` & `HH4_GlyphC6_wifi.ino`):**
   - **Entry points:** `setup()` initializes GPIOs, Serial (`115200`), and (in the Wi-Fi variant) calls `startNetwork()` to spawn one FreeRTOS task (`netTask`, 10 KB stack, priority 1).
   - **Single Motion Owner (`loop()`):** All state changes, sensor reads, and actuator stepping run synchronously inside `loop()` via `serviceSerial()` → `dispatch()`.
   - **Cooperative Polling During Motion (`pauseUs()`):** Every step interval and sensor settle delay calls `pauseUs()` (`HH4_GlyphC6.ino:94-106`, `.wifi.ino:232-244`), which repeatedly calls `serviceSerial()` (and `serviceNetwork()` in the Wi-Fi build) so `STOP` can set `faulted = true` mid-motion.
   - **Wi-Fi Task Decoupling (`.wifi.ino`):** `netTask` handles `httpServer.handleClient()`, `wsServer.loop()`, `AUTH <token>` checks, and `PING`/`PONG`; authenticated text commands are pushed into `inQ` (`QueueHandle_t`, depth 8) and drained by `loop()`, while `Tee Out` queues output lines to `outQ` (depth 32) for WebSocket broadcast.

2. **ESP-IDF v5.5 (`hh4_tool_changer` & `hh4_wireless`):**
   - **Entry point:** `app_main()` (`main/entry.c`) → `app_start()` (`app/app.c`) → `machine_port_start()` (`platforms/esp32/machine_port.c`).
   - **Static Four-Task RTOS Architecture (`machine_port.c:306-314`):**
     - `hh4_inputs` (Priority `6`, highest): Polls `TOP` and `BOTTOM` every `pdMS_TO_TICKS(1) + 1` (= 1 tick + 1 = 2 ticks = `20 ms` at `100 Hz`? Wait: `pdMS_TO_TICKS(1)` truncates to `0`, so `0 + 1 = 1 tick = 10 ms`!) and updates `input_sample_us`. Sets atomic `cancel_code = 2` if both endpoints are pressed for ≥ `15 ms`.
     - `hh4_controller` (Priority `5`): Sole owner of `machine.c` RAM state and actuator GPIOs. Receives commands from `commands` queue (depth 8), executes `machine_execute()`, and publishes `machine_snapshot_t` to `snapshots` mailbox queue.
     - `hh4_console` (Priority `4`): Reads `UART_NUM_0` in 64-byte chunks, normalizes lines, intercepts `STOP` immediately (`cancel_code = 1`) bypassing queue/busy checks, and queues valid commands.
     - `hh4_telemetry` (Priority `2`, lowest): Drains `messages` queue (`machine_port_print`) and emits `hh4.v1` JSON records at `100 ms` (`10 Hz`) over `UART_NUM_0`.
   - **Hardware Timer & ISR:** `machine_port_wait()` (`machine_port.c:109-127`) uses ESP-IDF `GPTimer` (`1 MHz` resolution) in one-shot alarm mode. When `step_pulse == true`, it raises `STEP` HIGH, starts the timer for `4 µs`, and `timer_alarm()` ISR lowers `STEP` LOW and gives binary semaphore `timer_done`.

```mermaid
flowchart TB
    subgraph Inputs_Transports["Command & Sensor Ingress"]
        UART["UART0 / USB Serial<br/>(console_task / Serial)"]
        WIFI["Wi-Fi HTTP:80 & WS:81<br/>(netTask in .wifi.ino only)"]
        LIM["5x Limit Switches + IR<br/>(input_task / loop)"]
    end

    subgraph Queues_Sync["Queues & Atomic Cancellation"]
        CMDQ["Command Queue (depth 8)<br/>& STOP atomic cancel_code"]
        OVL["Endpoint Overlap Monitor<br/>(15 ms -> cancel_code=2)"]
    end

    subgraph Controller["Single Actuator Owner (loop() / hh4_controller)"]
        EXEC["Command Dispatcher<br/>(dispatch / machine_execute)"]
        SM["Mode & Safety State<br/>(DISARMED / BENCH / AUTO / faulted)"]
        SEQ["Motion Sequencer<br/>(scan, goTo, pick, return, zMove)"]
    end

    subgraph Hardware_Drivers["Hardware Interfaces"]
        MAG["28BYJ-48 / ULN2003<br/>GPIO 18,19,20,21 (Half-Step)"]
        ZDRV["NEMA 17 / A4988<br/>STEP:22 DIR:23 EN:7(OD)"]
        SERVO["MG90S Servo<br/>LEDC 50Hz 14-bit GPIO 6"]
        TELEM["Telemetry / Out<br/>10Hz JSON + Console"]
    end

    UART -->|"STOP (immediate)"| CMDQ
    UART -->|"Normal commands"| CMDQ
    WIFI -->|"inQ (after AUTH)"| CMDQ
    LIM --> OVL -->|"cancel_code"| EXEC
    CMDQ --> EXEC --> SM --> SEQ
    SEQ --> MAG
    SEQ --> ZDRV
    SEQ --> SERVO
    SM --> TELEM
```

---

## 4. Hardware Interface Mapping & Documentation Cross-Check

All four active firmware projects define the **exact same actuator and sensor GPIO pins** (`HH4_GlyphC6.ino:13-18`, `HH4_GlyphC6_wifi.ino:150-155`, `app_config.h:8-23`).

### 4.1 Extracted Firmware GPIO Table

| GPIO | Board Label (`.ino` comment) | Component | Function | Direction / Mode | Active State | Notes & Citations |
|---:|---|---|---|---|---|---|
| **18** | `D18` | ULN2003 `IN1` | Carousel coil A | `OUTPUT` (preloaded `LOW`) | Active HIGH | `MAG[0]` (`HH4_GlyphC6.ino:13,706`, `app_config.h:8`) |
| **19** | `D19` | ULN2003 `IN2` | Carousel coil B | `OUTPUT` (preloaded `LOW`) | Active HIGH | `MAG[1]` (`HH4_GlyphC6.ino:13`, `app_config.h:9`) |
| **20** | `D20` | ULN2003 `IN3` | Carousel coil C | `OUTPUT` (preloaded `LOW`) | Active HIGH | `MAG[2]` (`HH4_GlyphC6.ino:13`, `app_config.h:10`) |
| **21** | `SCK` | ULN2003 `IN4` | Carousel coil D | `OUTPUT` (preloaded `LOW`) | Active HIGH | `MAG[3]` (`HH4_GlyphC6.ino:13`, `app_config.h:11`) |
| **22** | `MO` | A4988 `STEP` | Z-axis step pulse (`4 µs` high) | `OUTPUT` (preloaded `LOW`) | Rising edge | Comment in `.ino:14` writes `MO (handoff MD)` (typo for `MO`) |
| **23** | `MI` | A4988 `DIR` | Z-axis direction | `OUTPUT` (preloaded `LOW`) | Configurable (`SET ZDIR`) | `cfg.zUpLevel` (`HIGH` or `LOW`) |
| **7** | `D7` | A4988 `EN` | Driver enable / torque hold | `OUTPUT_OPEN_DRAIN` (ON) / `INPUT_PULLUP` (OFF) | **Active LOW** | Relies on external `10 kΩ` pull-up (`R6`) or internal pull-up when OFF (`setZEnabled`, `machine_port_enable`) |
| **6** | `D6` | MG90S `PWM` | Keyhole latch servo signal | `OUTPUT` (`LOW`) → `LEDC` 50 Hz, 14-bit | `900..2100 µs` pulse | `LATCH OFF` stops PWM and drives `LOW` |
| **3** | `A3` | Limit Switch 1 (`SW1`) | Tool ID Bit 2 (**MSB**) | `INPUT_PULLUP` | **Active LOW** | `ID[0]` / `APP_ID_MSB_GPIO` (`HH4_GlyphC6.ino:16,50,713`) |
| **2** | `A2` | Limit Switch 2 (`SW2`) | Tool ID Bit 1 (**MID**) | `INPUT_PULLUP` | **Active LOW** | `ID[1]` / `APP_ID_MID_GPIO` (`HH4_GlyphC6.ino:16,50,713`) |
| **1** | `A1` | Limit Switch 3 (`SW3`) | Tool ID Bit 0 (**LSB**) | `INPUT_PULLUP` | **Active LOW** | `ID[2]` / `APP_ID_LSB_GPIO` (`HH4_GlyphC6.ino:16,50,713`) |
| **0** | `A0` | Limit Switch 4 | Z-axis top endpoint (`Z_TOP`) | `INPUT_PULLUP` | **Active LOW** | `TOP` / `APP_TOP_GPIO` (`HH4_GlyphC6.ino:17,714`) |
| **14** | `D14` | Limit Switch 5 | Z-axis bottom endpoint (`Z_BOTTOM`) | `INPUT_PULLUP` | **Active LOW** | `BOTTOM` / `APP_BOTTOM_GPIO` (`HH4_GlyphC6.ino:17,715`) |
| **4** | `SDA` | Reflective IR Sensor | Carousel index-hole sensor | `INPUT` (**NO pull-up**) | Configurable (`SET IR`) | `IR` / `APP_IR_GPIO` (`HH4_GlyphC6.ino:18,716`) |
| **16** | `TX` | `UART_NUM_0` TX | ESP-IDF console & telemetry TX | UART0 TX (ESP-IDF only) | N/A | **Discrepancy:** Used in `hh4_tool_changer`/`hh4_wireless`, but PCB schematic marks `TX` no-connect! |
| **17** | `RX` | `UART_NUM_0` RX | ESP-IDF console RX | UART0 RX (ESP-IDF only) | N/A | **Discrepancy:** Used in `hh4_tool_changer`/`hh4_wireless`, but PCB schematic marks `RX` no-connect! |

### 4.2 Pin Mapping Discrepancies Against Documentation
1. **Console Interface (`UART0` vs Native USB-C):** `electronics_and_pcb_guide.md` (Section 4) states that Glyph pins `TX` (GPIO 16) and `RX` (GPIO 17) are **not connected** on the PCB and recommends native USB Serial/JTAG. The `.ino` files use `Serial` (USB CDC), matching the PCB. However, `hh4_tool_changer` and `hh4_wireless` install `UART_NUM_0` on GPIO 16/17 (`machine_port.c:293`) with `CONFIG_ESP_CONSOLE_UART_DEFAULT=y` in `sdkconfig`.
2. **Limit Switch Roles (`Limit1`–`Limit5`):** `electronics_and_pcb_guide.md` leaves `Limit1`–`Limit5` roles `"To be confirmed"`. Both the firmware and `project_handoff_18.md` assign `Limit1..3` (GPIO 3, 2, 1) = ID MSB..LSB and `Limit4..5` (GPIO 0, 14) = `Z_TOP` / `Z_BOTTOM`.
3. **Comment Typo:** `HH4_GlyphC6.ino:14` comments GPIO 22 as `MO (handoff MD)` instead of `MO`.

---

## 5. Carousel Control Implementation

### 5.1 Stepper Drive (`magazineStep` / `magazine_step`)
- **Waveform:** 8-state **half-step** sequence on `MAG[0..3]` (`HALF_STEP[8] = {1, 3, 2, 6, 4, 12, 8, 9}`, i.e., `0001, 0011, 0010, 0110, 0100, 1100, 1000, 1001`).
- **Direction:** `direction > 0` advances `phaseIndex = (phaseIndex + 1) & 7`; `direction < 0` decrements `(phaseIndex + 7) & 7` (`HH4_GlyphC6.ino:132`).
- **Safety Interlock:** In `AUTO` mode, **every single step** checks `topClear()` (`pressed(TOP) && !pressed(BOTTOM)`). If the Z head is not cleanly at `Z_TOP`, stepping immediately faults (`"Z_TOP required during carousel movement"`, line 131).
- **Timing & Coils:** Pauses `cfg.magStepUs` (default `3500 µs` = ~285.7 half-steps/sec) after each step. `stopMagazine()` sets all 4 coils `LOW` (de-energized) on fault, disarm, or end of bench jog — **not** between `AUTO` pockets (`AUTO` leaves the last half-step phase energized unless `STOP`/`DISARM` occurs).

### 5.2 Optical IR Indexing & Relative Homing (`advanceIndex`, `scanInventory`, `goToPocket`)
1. **IR Edge Seeking (`seekIr`, lines 139–151):** Steps forward (`+1`) up to `maxSteps`. On seeing `irActive() == desired`, **stops stepping**, waits `cfg.irDebounceUs` (`1500 µs` default), and re-reads `irActive()`. If confirmed, records `edge = magSteps`. Otherwise faults (`"IR opening not found"` / `"IR opening did not end"`).
2. **Window Measurement & Backlash-Compensated Centering (`advanceIndex`, lines 153–182):**
   - Reads `stableIr(active)` (up to 4 checks spaced by `irDebounceUs`).
   - If `first == true` (startup scan) and already over an opening (`active == true`), steps forward up to `widthMax + approach` to exit the partial opening first so it isn't mistaken for a full centered pocket.
   - If `first == false` and `!active`, immediately faults (`"Carousel left the indexed opening"`).
   - Seeks leading edge (`true`) within `seekMax` (if `first`) or `pitchMax` (subsequent). For non-first openings, validates `pitch = leading - lastLeading` is within `[pitchMin, pitchMax]`.
   - Seeks trailing edge (`false`) within `widthMax`. Validates `width = trailing - leading` is within `[widthMin, widthMax]`.
   - Computes target center offset `offset = width / 2 + centerTrim` (must satisfy `0 < offset < width`).
   - **Backlash take-up:** Steps **backward** (`-1`) by `width - offset + approach` half-steps (overshooting past center), then steps **forward** (`+1`) by `approach` half-steps to always settle onto center from the forward direction!
   - Confirms `stableIr(active) == true` at rest, updates `lastLeading = leading`, and settles `80 ms` (`80000 µs`).
3. **Relative Homing & Full-Turn Closure (`scanInventory`, lines 261–286):**
   - Requires `topClear()` and empty spindle (`!held && heldKnown`).
   - Calls `advanceIndex(true)` to find and center on the first complete opening → **assigned `P1` (`inventory[0]`)**.
   - Loops `i = 0..3`: reads `stableId(tool)`, rejects non-zero duplicate tools (`seen & (1 << tool)`), stores `inventory[i]`, and calls `advanceIndex(false)` to step to the next opening. On `i = 3`, `advanceIndex(false)` wraps back onto `P1`!
   - Validates total 4-pocket turn (`lastLeading - firstLeading`) is inside `[4 * pitchMin, 4 * pitchMax]` and calls `verifyTool(inventory[0], "Wrap scan disagrees with first pocket")`. Sets `pocket = 0` (`P1`) and `mapValid = true`.
4. **Pocket Navigation (`goToPocket`, lines 288–298):**
   - **Forward-only indexing:** Repeatedly calls `advanceIndex(false)` and increments `pocket = (pocket + 1) % 4` until `pocket == destination` (never steps backward for a 270° vs −90° shortcut).
   - Verifies `stableIr(active) == true` upon arrival.

### 5.3 Intended Design vs. Actual Implementation
- **Match:** Relative `P1` homing, 4-interval closure check, backlash take-up approach, and strict separation of IR indexing from tool ID match the handoff specification closely.
- **Limitation / Difference:** Because `goToPocket()` only steps forward (`+1` pocket per `advanceIndex`), moving from `P1` to `P4` advances 3 pockets (270°) rather than reversing 1 pocket. Also, coil power remains energized on the last half-step state during `AUTO` idle until `DISARM`/`STOP`.

---

## 6. Tool Identification Implementation

- **Pin & Electrical Setup:** `ID[0..2]` = GPIO `{3, 2, 1}` configured as `INPUT_PULLUP` (`HH4_GlyphC6.ino:16,713`). `pressed(pin)` returns `digitalRead(pin) == LOW` (active-LOW).
- **Binary Assembly (`idBits`, lines 52–54):**
  ```cpp
  uint8_t idBits() {
    return (pressed(ID[0]) << 2) | (pressed(ID[1]) << 1) | pressed(ID[2]);
  }
  ```
  - Bit 2 (`MSB`) = GPIO 3 (`A3` / `Limit1`)
  - Bit 1 (`MID`) = GPIO 2 (`A2` / `Limit2`)
  - Bit 0 (`LSB`) = GPIO 1 (`A1` / `Limit3`)
- **Debouncing (`stableId`, lines 108–117):** Takes an initial reading `bits = idBits()`, then takes 4 more samples separated by `5000 µs` (`5 ms`, total `20 ms` window). **Zero tolerance for bounce:** if any sample differs from `bits`, it immediately enters `fault("Tool ID switches are unstable")` (no retry loop).
- **Lookup Table (`TOOL_FROM_CODE`, line 20):**
  ```cpp
  constexpr uint8_t TOOL_FROM_CODE[] = {0, 3, 2, 4, 1, 255, 255, 255};
  ```
  | `idBits()` | Binary (`B2 B1 B0`) | `TOOL_FROM_CODE[bits]` | Meaning | Matches Doc (`T1=100, T2=010, T3=001, T4=011`)? |
  |---:|---|---|---|---|
  | `0` | `000` | `0` | Empty pocket | **MATCH** |
  | `1` | `001` | `3` | `T3` | **MATCH** |
  | `2` | `010` | `2` | `T2` | **MATCH** |
  | `3` | `011` | `4` | `T4` | **MATCH** |
  | `4` | `100` | `1` | `T1` | **MATCH** |
  | `5` | `101` | `255` | Fault (`Invalid tool ID code`) | **MATCH** |
  | `6` | `110` | `255` | Fault (`Invalid tool ID code`) | **MATCH** |
  | `7` | `111` | `255` | Fault (`Invalid tool ID code`) | **MATCH** |
- **Verification (`verifyTool`, lines 253–259):** Reads `stableId(actual)` and faults if `actual != expected`. Used during `scanInventory()` wrap-check, before `pickTool()` (`expected = tool`), after `pickTool()` lift (`expected = 0`), before `returnTool()` (`expected = 0`), and after `returnTool()` lift (`expected = held`).

---

## 7. Z-Axis Control Implementation

- **Signals:** `STEP` = GPIO 22, `DIR` = GPIO 23, `EN` = GPIO 7 (`TOP` = GPIO 0, `BOTTOM` = GPIO 14).
- **Enable Driver (`setZEnabled`, lines 58–67):**
  - Enabled (`true`): sets `EN` `LOW` using `OUTPUT_OPEN_DRAIN` (`GPIO_MODE_OUTPUT_OD` in ESP-IDF).
  - Disabled (`false`): switches `EN` to `INPUT_PULLUP` (high-Z with pull-up, letting A4988's external `R6` `10 kΩ` pull-up disable driver outputs).
- **Speed & Acceleration:** **Constant step rate only — NO acceleration/deceleration profile.** Default `zStepUs = 4000 µs` (`250` pulses/sec, configurable `1500..20000 µs`). `DIR` setup wait before first pulse is `3000 µs` (`3 ms`). High pulse width is `4 µs` (`delayMicroseconds(4)` in `.ino`; `GPTimer` `4 µs` alarm ISR in ESP-IDF).
- **Movement & Limit-Switch Protection (`zMove` / `z_move`, lines 184–239 in `.ino`):**
  1. **Pre-move checks:** Faults if `TOP && BOTTOM` are both pressed. If `target` switch is already pressed, debounces `15 ms`; if `seekEndpoint && minimum == 0` (homing), returns `true` (note: in `.ino` this returns **without** calling `setZEnabled(true)`!), whereas for full strokes (`minimum > 0`, i.e., `moveStroke`), an already-pressed destination faults (`"Z destination was already pressed at stroke start"`).
  2. **Stepping loop (`count = 0..maximum`):**
     - **Hard wall-clock timeout:** `45,000 ms` (`45 s`, `APP_Z_TIMEOUT_US`).
     - **Overlap guard:** Faults immediately if `TOP && BOTTOM` are both pressed.
     - **Target switch hit:** Stops stepping immediately on raw `pressed(target)`, pauses `15 ms` (`15000 µs`) for rest debounce, re-checks `pressed(target)` and `!pressed(origin)`, and rejects early arrival (`count < cfg.zMin` during `seekEndpoint`). In `BENCH` mode, disables Z hold at endpoint; in `AUTO` mode, **keeps Z hold enabled**!
     - **Origin switch watchdog:** Tracks origin release with a `10 ms` debounce (`APP_ORIGIN_DEBOUNCE_US`). During `seekEndpoint` (`AUTO` strokes / homing), if origin hasn't released by `count >= cfg.zReleaseMax` → faults (`"Z origin switch did not release"`); if origin releases and later re-asserts mid-stroke → faults (`"Z origin switch reasserted during travel"`).
     - **Pulse bound miss:** If `count == maximum` (`zMax` or `zHomeMax`) is reached without hitting `target` during `seekEndpoint`, faults (`"Z endpoint missed within pulse limit"`).
- **Stall / Disconnected Motor Detection:** **None.** The firmware cannot measure motor current, back-EMF, or encoder position. A stalled or disconnected NEMA 17 is only detected indirectly if it causes `Z origin switch did not release`, `Z endpoint missed within pulse limit`, or `Z motion timed out` (`45 s`).
- **Software vs. Mechanical Scotch-Yoke Constraints:** The firmware treats Z motion purely as pulse-bounded travel between two binary endpoint switches (`TOP` and `BOTTOM`) with a linear step period. It does **not** compute sinusoidal Scotch-yoke kinematics (`y = r·sin(θ)`), crank angle, or crank-stop hard limits (`−84°..+88°`); mechanical safety depends entirely on `Z_TOP` / `Z_BOTTOM` switch placement and `zMax` / `zHomeMax` calibration falling inside the physical crank stops.

---

## 8. Servo and Tool Retention Implementation

- **PWM Initialization (`servoCommand` / `machine_port_latch`):**
  - Lazily attaches GPIO 6 (`PWM`) on first command to ESP32 LEDC at **`50 Hz`** (`20,000 µs` period) and **`14-bit` resolution** (`16,384` ticks).
  - Duty formula: `(pulse * 16384 + 10000) / 20000` (rounded 14-bit duty cycle).
  - Accepted pulse range: `900..2100 µs` (`SET LATCH` and `LATCH US`).
- **Open & Closed Positions:** Both `cfg.openUs` and `cfg.closeUs` default to **`0` (unset)** at boot and must be configured via `SET LATCH <open_us> <close_us> <settle_ms>` (requiring `open != close`) before `ARM AUTO CONFIRM` is allowed.
- **Timing & Latch Off:** After writing the PWM duty, `servoCommand()` sets `servoUs = pulse` and waits `cfg.latchSettleMs` (or **`350 ms`** default if `0`, though `SET LATCH` enforces `50..3000 ms`). In `BENCH` mode, `LATCH OFF` detaches LEDC (`ledcDetach` / `ledc_stop`) and drives GPIO 6 `LOW`.
- **No Independent Lock Verification:** The MG90S provides **zero position or torque feedback**. `servoUs` / `latch_command_us` records only the *last commanded pulse width*. Neither `servoCommand()` nor `pickTool()` can verify that the servo horn actually moved, that the keyhole plate engaged the pull-stud neck, or that the tool did not drop during lift (checking `verifyTool(0)` at the source pocket only confirms the tool left the ID switches, not that it is securely retained in the head).

---

## 9. Complete Tool-Change Sequence

### 9.1 Pre-Run Calibration & Arming Sequence
1. Boot → `DISARMED` (`cfg` zeroed except `magStepUs=3500`, `irDebounceUs=1500`, `zStepUs=4000`; `heldKnown=false`, `mapValid=false`).
2. Operator calibrates in `DISARMED` or `BENCH`: `SET IR`, `SET MAG_US`, `SET MAG`, `SET ZDIR`, `SET Z_US`, `SET Z`, `SET LATCH`.
3. Operator sends `ARM AUTO CONFIRM` → `readyForAuto()` checks non-zero calibration and `! (TOP && BOTTOM)`, sets `held = 0`, `heldKnown = true`, `returnPocket = -1`, `mapValid = false`, `mode = AUTO`.
4. Operator sends `INIT` → `zMove(true, zHomeMax, 0, true)` (homes to `Z_TOP`), `servoCommand(cfg.openUs)` (opens latch), `scanInventory()` (discovers `P1..P4` and populates `inventory[0..3]`, ending at `P1` with `mapValid = true`).

### 9.2 Execution Flows (`PICK`, `RETURN`, `TRANSFER`, `CHANGE`)
- **`PICK Tn` (`pickTool(tool)`, lines 311–323):**
  1. Checks `toolPocket(tool) >= 0` and `!held` (enforced in `autoCommand()`, lines 568–572).
  2. `goToPocket(source)`: steps forward pocket-by-pocket (`advanceIndex(false)`) to `source`, verifying `topClear()` on every half-step and `stableIr()` at arrival.
  3. `verifyTool(tool)`: reads 3-bit ID switches and faults if pocket does not match `Tn`.
  4. `servoCommand(cfg.openUs)`: commands latch OPEN and waits `latchSettleMs`.
  5. `moveStroke(false)`: moves Z down from `Z_TOP` to `Z_BOTTOM` (`zMin..zMax` pulses).
  6. `servoCommand(cfg.closeUs)`: commands latch CLOSED around pull-stud and waits `latchSettleMs`.
  7. `moveStroke(true)`: raises Z from `Z_BOTTOM` to `Z_TOP`.
  8. `verifyTool(0)`: confirms the source pocket ID switches now read `000` (empty). Updates `inventory[source] = 0`, `held = tool`, `heldKnown = true`, `returnPocket = source`.
- **`RETURN [Pn]` (`returnTool(destination)`, lines 325–334):**
  1. Requires `held != 0`, valid destination `p` (`returnPocket` if omitted), and `inventory[p] == 0`.
  2. `goToPocket(destination)` → `verifyTool(0)` (confirms destination physically empty).
  3. `moveStroke(false)` (lowers tool to `Z_BOTTOM`) → `servoCommand(cfg.openUs)` (releases stud) → `moveStroke(true)` (raises empty head to `Z_TOP`).
  4. `verifyTool(held)`: verifies destination switches now read the returned tool ID. Sets `inventory[destination] = held`, `held = 0`, `returnPocket = -1`.
- **`CHANGE Tn` (`autoCommand`, lines 563–581):**
  - If `tool == held`: prints `"Requested tool already held"` and exits.
  - If `held != 0`: requires `returnPocket >= 0 && inventory[returnPocket] == 0`, calls `returnTool(returnPocket)` first, then calls `pickTool(tool)`.
- **`TRANSFER Tn Pn`:**
  - Requires `!held` and `inventory[p] == 0`. **First** visits `goToPocket(p)` and checks `verifyTool(0)` *before* picking, then calls `pickTool(tool)` and `returnTool(p)`.

### 9.3 Implemented Flowchart (`CHANGE Tn`)

```mermaid
flowchart TD
    START["Command: CHANGE Tn (in AUTO, mapValid=true)"] --> CHK_HELD{"Is held == Tn?"}
    CHK_HELD -->|Yes| DONE_SAME["Print: Already held -> Idle"]
    CHK_HELD -->|No| CHK_OCC{"Is another tool held != 0?"}
    CHK_OCC -->|Yes| RET_GO["goToPocket(returnPocket) + verifyTool(0)"]
    RET_GO --> RET_SEQ["Z Down -> Latch OPEN -> Z Up -> verifyTool(held)"]
    RET_SEQ --> CLEAR_HELD["inventory[returnPocket]=held, held=0"]
    CLEAR_HELD --> PICK_GO
    CHK_OCC -->|No| PICK_GO["goToPocket(source) + verifyTool(Tn)"]
    PICK_GO --> OPEN_L["Latch OPEN (openUs) + settle"]
    OPEN_L --> Z_DN["Z Stroke Down (Z_TOP -> Z_BOTTOM)"]
    Z_DN --> CLOSE_L["Latch CLOSED (closeUs) + settle"]
    CLOSE_L --> Z_UP["Z Stroke Up (Z_BOTTOM -> Z_TOP)"]
    Z_UP --> VER_EMPTY["verifyTool(0) at source pocket"]
    VER_EMPTY --> UPD["inventory[source]=0, held=Tn, returnPocket=source"]
    UPD --> IDLE["AUTO Idle (Z hold ON, Latch CLOSED)"]
    RET_GO & RET_SEQ & PICK_GO & Z_DN & Z_UP & VER_EMPTY -.->|"Any sensor/limit/timeout/STOP error"| FAULT["fault(): STEP=0, MAG=0, mapValid=0, heldKnown=false<br/>(AUTO retains Z hold & latch PWM)"]
```

### 9.4 Absent or Partial Steps
- **No Spindle-State Sensor:** Startup assumes empty spindle (`ARM AUTO CONFIRM` sets `held = 0`, `heldKnown = true` solely on operator confirmation).
- **Bug in `.ino` `pickTool()`:** Unlike `machine.c:308`, `HH4_GlyphC6.ino:312` does not guard `source < 0` inside `pickTool()` itself (it relies on `autoCommand()` checking `toolPocket(tool) < 0` beforehand).
- **`CHANGE` Always Uses `returnPocket`:** Cannot return a held tool to an arbitrary empty pocket during `CHANGE Tn`; if `returnPocket` became occupied or invalid, `CHANGE` refuses rather than choosing another empty pocket.

---

## 10. State Machine & Fault Handling

### 10.1 Modes & State Variables
- **Primary Modes (`enum Mode`):** `DISARMED` (boot default), `BENCH` (isolated testing/jogging), `AUTO` (interlocked automated sequences).
- **Auxiliary Flags:** `faulted` (latched error state), `busy` (command running), `mapValid` (inventory scanned), `heldKnown` (spindle state trusted), `zEnabled` (`EN` pulled LOW), `servoAttached` (LEDC active).
- **Extra State in `hh4_wireless`:** `control_owner_t` (`NONE`, `SERIAL`, `WIFI`) + `takeover_pending` flag (`control_owner.c`).

| State | Entry Triggers | Permitted Actions / Actuators | Exit Conditions | Fault / Failure Response |
|---|---|---|---|---|
| **`DISARMED`** | Boot (`setup`/`machine_init`), `DISARM CONFIRM`, `RECOVER CONFIRM` | Read-only diagnostics (`STATUS`, `READ`, `LIST`, `CONFIG`), `SET *` calibration. **No motion allowed.** | `ARM BENCH` (requires `!zEnabled`) or `ARM AUTO CONFIRM` (requires `readyForAuto()` and no Z overlap) | Z hold released (`DISARM CONFIRM`); `RECOVER CONFIRM` leaves outputs untouched |
| **`BENCH`** | `ARM BENCH` from `DISARMED` with `!zEnabled` | Uninterlocked `MAG JOG/TRACE/OFF`, `Z JOG UP/DOWN`, `LATCH US/OPEN/CLOSE/OFF`, `OUT` direct pin writes, `SET *` | `DISARM CONFIRM`, or any fault (`faulted = true`) | `fault()` drops `STEP=0`, `MAG=0`, **releases Z hold** (`setZEnabled(false)`) |
| **`AUTO`** | `ARM AUTO CONFIRM` from `DISARMED` (calibrated, no Z overlap) | `Z HOME CONFIRM`, `INIT`, `SCAN`, `GOTO`, `PICK`, `RETURN`, `TRANSFER`, `CHANGE`, `RESET MAP`. `SET *` blocked. | `DISARM CONFIRM`, or any fault (`faulted = true`) | `fault()` drops `STEP=0`, `MAG=0`, **retains Z hold & latch PWM**, clears `mapValid` & `heldKnown` |
| **`FAULTED`** (`faulted=true`) | `STOP`, Z endpoint overlap (`>=15 ms`), `pauseUs` failure, timeout, IR/ID/GPIO error | Read-only queries (`HELP`, `PINS`, `STATUS`, `READ`, `CONFIG`, `LIST`, `WATCH`). All motion & `ARM` blocked. | `RECOVER CONFIRM` → clears `faulted`, transitions to `DISARMED` (does **not** move or release Z/latch) | Requires physical inspection before `DISARM CONFIRM` or re-arming |

### 10.2 Emergency Stop, Timeouts, and Failure Modes
- **Software `STOP` (NOT a Safety-Rated E-Stop):** Sending `STOP` invokes `fault("Serial STOP")` / `SERIAL_STOP`. In `.ino`, `STOP` is polled inside `pauseUs()` (`micros()` loop) and `loop()`; in ESP-IDF, `console_task` sets `cancel_code = 1` immediately upon receiving `STOP`, aborting the next `machine_poll()`/`machine_port_wait()`. **If `AUTO` is active, `STOP` intentionally keeps Z hold energized and latch PWM active** so a held tool/carriage does not drop under gravity.
- **No Hardware E-Stop Input:** There is no dedicated physical E-stop GPIO interrupt or safety relay feedback.
- **Timeouts & Bounds:** Z motion `45 s` hard timeout (`45,000 ms` / `APP_Z_TIMEOUT_US`), Z step pulse bounds (`zMin`, `zMax`, `zHomeMax`, `zReleaseMax`), IR step search bounds (`seekMax`, `pitchMin..pitchMax`, `widthMin..widthMax`), ESP-IDF GPTimer wait timeout (`100 ms`), ESP-IDF Task Watchdog (`5 s` panic reset).

---

## 11. Parameters and Engineering Logic

### 11.1 Compile-Time Constants (`HH4_GlyphC6.ino`, `app_config.h`, `sdkconfig`)
| Parameter | Value | File Citation | Engineering Significance |
|---|---|---|---|
| `APP_SERIAL_BAUD` | `115200` | `app_config.h:24`, `.ino:717` | USB Serial / UART0 baud rate |
| `HALF_STEP[8]` | `{1,3,2,6,4,12,8,9}` | `.ino:19`, `machine.c:30` | 8-phase half-step drive pattern for 28BYJ-48 / ULN2003 |
| `TOOL_FROM_CODE[8]` | `{0,3,2,4,1,255,255,255}` | `.ino:20`, `machine.c:31` | 3-bit switch state to Tool ID (`T1..T4`, `0=empty`, `255=fault`) |
| `APP_STEP_HIGH_US` | `4 µs` | `app_config.h:38`, `.ino:231` | A4988 `STEP` high pulse width |
| `APP_DIRECTION_SETUP_US` | `3000 µs` | `app_config.h:39`, `.ino:203` | Settling delay after setting `DIR`/`EN` before first `STEP` pulse |
| `APP_ENDPOINT_DEBOUNCE_US` | `15000 µs` (`15 ms`) | `app_config.h:40`, `.ino:210` | Rest-state debounce after raw `Z_TOP`/`Z_BOTTOM` contact |
| `APP_ORIGIN_DEBOUNCE_US` | `10000 µs` (`10 ms`) | `app_config.h:41`, `.ino:222` | Debounce before declaring origin endpoint released/reasserted |
| `APP_OVERLAP_US` | `15000 µs` (`15 ms`) | `app_config.h:42`, `.ino:728` | Debounced simultaneous `TOP && BOTTOM` fault threshold |
| `APP_Z_TIMEOUT_US` | `45,000,000 µs` (`45 s`) | `app_config.h:43`, `.ino:206` | Wall-clock safety cap on any single Z move |
| `APP_ID_SAMPLES` / `SAMPLE_US` | `5` samples / `5000 µs` | `app_config.h:44-45`, `.ino:110-111` | `20 ms` total stability window for 3-bit tool ID switches |
| `APP_IR_ATTEMPTS` | `4` attempts | `app_config.h:46`, `.ino:121` | Max retries for consecutive equal IR reads in `stableIr()` |
| `APP_CENTER_SETTLE_US` | `80000 µs` (`80 ms`) | `app_config.h:47`, `.ino:181` | Mechanical settling pause after centering magazine pocket |
| `APP_LATCH_FREQUENCY_HZ` / `SCALE` | `50 Hz` / `16384` (14-bit) | `app_config.h:49-51`, `.ino:243` | Standard 20 ms servo PWM frame at 14-bit LEDC resolution |
| `APP_LATCH_DEFAULT_SETTLE_MS` | `350 ms` | `app_config.h:48`, `.ino:250` | Fallback servo settle delay if `latchSettleMs == 0` |
| `APP_INPUT_STALE_US` | `100000 µs` (`100 ms`) | `app_config.h:58` | ESP-IDF watchdog check ensuring `hh4_inputs` task hasn't stalled |
| `CONFIG_ESP_TASK_WDT_TIMEOUT_S` | `5 s` (`PANIC=y`) | `sdkconfig` | ESP-IDF hardware reset if any registered task stalls > 5 s |
| `FAULT_ON_LINK_LOSS` | `false` | `.wifi.ino:34` | Allows an already-started move to finish if Wi-Fi drops |

### 11.2 Runtime RAM Calibration (`MachineConfig` / `calibration_t`)
| Parameter (`SET` command) | Boot Default | Validated Input Range | Controls / Significance |
|---|---|---|---|
| `irActive` (`SET IR`) | `-1` (unset) | `HIGH` (1) or `LOW` (0) | Polarity of IR module when over an index opening |
| `irDebounceUs` (`SET IR`) | `1500 µs` | `100..20000 µs` | Confirmation wait for IR edge & `stableIr` |
| `magStepUs` (`SET MAG_US`) | `3500 µs` | `1500..20000 µs` | Carousel half-step period |
| `pitchMin`, `pitchMax` (`SET MAG`) | `0`, `0` | `20..6000` (`min <= max`) | Expected half-steps between consecutive IR leading edges |
| `widthMin`, `widthMax` (`SET MAG`) | `0`, `0` | `4..3000` (`wMax + approach < pitchMin`) | Expected half-step width of one IR index opening |
| `approach`, `seekMax`, `centerTrim` | `0`, `0`, `0` | `1..400`, `>= pitchMax`, `\|trim\| < wMin/2` | Backlash take-up steps, initial seek bound, optical center offset |
| `zUpLevel` (`SET ZDIR`) | `-1` (unset) | `HIGH` (1) or `LOW` (0) | `DIR` logic level corresponding to upward Z travel |
| `zStepUs` (`SET Z_US`) | `4000 µs` | `1500..20000 µs` | Z-axis pulse period (NEMA 17 / A4988) |
| `zMin`, `zMax`, `zHomeMax`, `zReleaseMax` (`SET Z`) | `0` (all) | `1..10000` (`release < zMin <= zMax`, `home <= zMax`) | Stroke pulse bounds, homing bound, origin-switch release bound |
| `openUs`, `closeUs`, `latchSettleMs` (`SET LATCH`) | `0` (all) | `900..2100 µs` (`open != close`), `50..3000 ms` | Servo open/closed PWM widths and mechanical settle delay |

---

## 12. Safety and Reliability Review

| Area | Implemented Protection | Gaps & Risks |
|---|---|---|
| **Limit-Switch Protection** | Simultaneous `TOP && BOTTOM` monitored continuously (`>= 15 ms` overlap faults); `zMove` checks origin release (`zReleaseMax`), prevents reassertion mid-stroke, and debounces target contact at rest for `15 ms`. | In `.ino` `zMove()`, if `target` is already pressed during homing (`minimum == 0`), it returns `true` without enabling Z hold (`setZEnabled(true)`). Also `input_task` in ESP-IDF runs every `10 ms` (`100 Hz` tick), not `1 ms`. |
| **Invalid Sensor Readings** | `stableId()` faults immediately on any mismatch across 5 reads or codes `101/110/111`. `scanInventory()` rejects duplicate non-zero tools and 4-pitch closure mismatch. | Broken/unplugged NO switch reads `HIGH` (unpressed), indistinguishable from `0` (empty pocket = `000` or unpressed `Z_TOP`/`Z_BOTTOM`). |
| **Motor Overrun** | `seekIr` bounded by `seekMax`/`pitchMax`/`widthMax`; `zMove` bounded by `zMax`/`zHomeMax` and `45 s` timeout; `AUTO` carousel steps require `topClear()`. | Open-loop steppers have no stall/skipped-step detection; Scotch-yoke physical crank stops rely solely on correct `zMax` and switch calibration. |
| **Resets & Power Loss** | Boot defaults to `DISARMED` with `heldKnown = false`, `mapValid = false`, Z hold OFF, `STEP = LOW`, `MAG = LOW`. | **All calibration is RAM-only** (lost on every reset/brownout). A mid-stroke reset or ESP-IDF TWDT panic drops Z enable torque (`EN` pulled HIGH by `R6`), allowing Scotch-yoke back-drive under gravity, and leaves `held` unknown. |
| **Servo / Latch Failure** | `PICK` verifies pocket ID becomes `000` after lifting (`verifyTool(0)`). | **No latch feedback sensor.** Firmware cannot detect servo jam, stripped horn, or dropped tool once clear of the ID switches. |
| **Concurrency & Blocking** | ESP-IDF isolates actuation in `hh4_controller`, uses `atomic_int cancel_code` for `STOP`, and enables 5 s TWDT. | **1)** `.ino` `pauseUs()` recursively calls `serviceSerial()` during motion (`dispatch` inside `pauseUs` inside `dispatch`), mitigated only by `busy` blocking non-`STOP` commands. **2)** `HH4_GlyphC6_wifi.ino` allows simultaneous USB Serial and WebSocket commands with `FAULT_ON_LINK_LOSS = false` (moves continue if Wi-Fi drops!). **3)** `hh4_wireless` does not yet implement its HTTP/WebSocket server. |

---

## 13. Documentation Cross-Check

| Topic | Existing Documentation (`project_handoff_18.md` / `electronics_and_pcb_guide.md`) | Actual Firmware (`HH4_GlyphC6.ino`, `.wifi.ino`, `hh4_tool_changer`, `hh4_wireless`) | Status |
|---|---|---|---|
| **MCU Target** | Glyph C6 (ESP32-C6) | ESP32-C6 (`ESP32-C6FH4` probed on COM7) | **MATCH** |
| **Motor & Servo GPIOs** | `MAG`=18..21, `STEP`=22, `DIR`=23, `EN`=7 (active LOW), `PWM`=6 | Identical in all 4 firmware variants | **MATCH** |
| **5 Limit Switches & IR GPIOs** | `Limit1..3`=3,2,1 (ID); `Limit4..5`=0,14 (Z limits); `IR`=4 (`INPUT`, no pull-up) | Identical in all 4 firmware variants (`ID={3,2,1}`, `TOP=0`, `BOTTOM=14`, `IR=4`) | **MATCH** |
| **Tool ID Mapping** | `T1=100, T2=010, T3=001, T4=011, Empty=000, Invalid=101/110/111` | `TOOL_FROM_CODE[] = {0, 3, 2, 4, 1, 255, 255, 255}` | **MATCH** |
| **Carousel Relative Home** | First detected IR index opening = session `P1`; 4-interval closure check | Implemented in `scanInventory()`/`scan()` via `advanceIndex()` | **MATCH** |
| **Serial Console Interface** | USB-C native USB Serial/JTAG (`TX16/RX17` marked NC on PCB) | `.ino` uses USB `Serial`; **ESP-IDF builds configure `UART_NUM_0` on GPIO 16/17** | **DISCREPANCY** |
| **Flash Size Config** | ESP32-C6 module | `board_probe.json` detects **4 MB** flash; `sdkconfig` sets **2 MB** | **DISCREPANCY** |
| **Wi-Fi Console Implementation** | Documented as optional / planned wireless interface | Working in `HH4_GlyphC6_wifi.ino`; **incomplete in `hh4_wireless`** (SoftAP only, no HTTP/WS server) | **PARTIALLY IMPLEMENTED** |
| **Physical Commissioning** | Pending fabricated hardware & PCB testing | `evidence.jsonl` shows boot/TWDT test on bare ESP32-C6 (`COM7`); `STATUS` test in `hh4_tool_changer` returned 0 lines | **NOT IMPLEMENTED** (physical motion tests) |
| **Calibration Persistence** | Requires calibration before `AUTO` | RAM-only (`cfg` cleared on every boot/reset); no NVS calibration storage | **MATCH** (explicitly RAM-only in `overview.md`) |

---

## 14. Known Limitations and Incomplete Features

1. **No Calibration Persistence:** Every reboot wipes `cfg`; operators must re-send all 7 `SET` groups before `ARM AUTO CONFIRM`.
2. **Incomplete `hh4_wireless` ESP-IDF Project:** `wireless_runtime.c` starts a SoftAP only and logs `"Web control not ready."`; `control_link_submit()` is unattached to any HTTP/WebSocket server, and `web/` assets are unserved.
3. **Unverified ESP-IDF Command Response:** Per `hh4_tool_changer/firmware/docs/overview.md:5`, after fixing the 1st-build TWDT panic (`pdMS_TO_TICKS(1)` → `>= 1` tick), a subsequent `STATUS` test on `COM7` received no response lines (likely tied to `UART_NUM_0` GPIO 16/17 vs USB-CDC routing).
4. **Empty `my_firmware - Copy` Folder:** Contains no source code.
5. **Unilateral Forward Carousel Indexing:** `goToPocket()` always steps forward (`+1`), taking 3 pocket steps to reach `P4` from `P1`.
6. **No Hardware E-Stop or Closed-Loop Feedback:** No encoder, motor-stall detection, latch-engagement sensor, or non-volatile held-tool recovery state.

---

## 15. Glossary of Firmware Concepts Used in This Project

- **Active-LOW (`INPUT_PULLUP`):** Input pin is pulled to `3.3 V` internally (and via external `10 kΩ` resistors on `Limit1..5`); pressing the normally-open switch shorts it to `GND` (`LOW` = `0`), so `pressed()` evaluates `level == 0`.
- **Open-Drain Enable (`OUTPUT_OPEN_DRAIN`):** MCU pulls `EN` (GPIO 7) to `GND` when enabled (`LOW`) and releases the pin to `INPUT_PULLUP` when disabled so external pull-up `R6` (`10 kΩ`) pulls `EN` HIGH.
- **Half-Step Sequence:** Alternating 1-coil and 2-coil energization (`8` states per electrical cycle) driving the 28BYJ-48 via ULN2003 for smoother motion and twice the angular step resolution vs. full-step.
- **Backlash Take-Up (`approach`):** Deliberately stepping past the target center in reverse and approaching forward by `approach` half-steps so gear-train play in the 28BYJ-48 always loads on the same tooth face.
- **Relative Homing:** Establishing logical pocket `P1` dynamically at startup from whichever index hole is encountered first, rather than relying on a fixed physical home switch.
- **LEDC (LED Control Peripheral):** ESP32 hardware PWM peripheral repurposed here at `50 Hz`, `14-bit` resolution to generate `900..2100 µs` RC servo pulses for the MG90S.
- **GPTimer One-Shot Alarm:** ESP32-C6 hardware microsecond timer used in ESP-IDF (`hh4_tool_changer`) to terminate the `4 µs` `STEP` pulse inside an ISR (`timer_alarm`) and wake the controller task via a FreeRTOS binary semaphore.
- **TWDT (Task Watchdog Timer):** Hardware safety timer (`5 s` in `sdkconfig`) that panics and resets the ESP32-C6 if any monitored FreeRTOS task fails to yield/feed it.

---

## 16. Recommended Learning Order for Understanding the Code

1. **Start with `HH4_GlyphC6.ino` (lines 1–78):** Learn the 14 GPIO constants, `HALF_STEP[]`, `TOOL_FROM_CODE[]`, `MachineConfig`, and global state flags (`mode`, `faulted`, `mapValid`, `heldKnown`).
2. **Read Input Helpers & Safety (`HH4_GlyphC6.ino` lines 79–128):** Trace `fault()`, `pauseUs()` (cooperative `STOP` polling), `stableId()`, and `stableIr()`.
3. **Trace Carousel Indexing (`HH4_GlyphC6.ino` lines 130–182, 261–298):** Follow `magazineStep()` → `seekIr()` → `advanceIndex()` → `scanInventory()` → `goToPocket()`.
4. **Trace Z-Axis & Latch (`HH4_GlyphC6.ino` lines 184–251, 300–334):** Follow `zMove()`, `servoCommand()`, `pickTool()`, and `returnTool()`.
5. **Trace Command Dispatch & Main Loop (`HH4_GlyphC6.ino` lines 526–743):** See how `ARM`, `SET`, `BENCH`, `AUTO`, and `STOP` gate state transitions.
6. **Compare the Wi-Fi Layer (`HH4_GlyphC6_wifi.ino` lines 27–147, 825–857):** Understand `netTask`, `inQ`/`outQ`, `Tee Out`, and `AUTH <token>`.
7. **Study the ESP-IDF Port (`hh4_tool_changer`):** Read `configs/app_config.h`, `interfaces/machine_port.h`, `platforms/esp32/machine_port.c` (4 tasks + `GPTimer` ISR), and `services/machine.c`.
8. **Review `hh4_wireless` WIP Additions:** Read `services/control_owner.c`, `platforms/esp32/wireless_runtime.c`, and `web/README.md` to see what remains unfinished.

---

## 17. Revision Audit Update — `HH4_WiFi_Console` Rev 2 (`2026-12-18`)

A subsequent delivery ([`HH4_WiFi_Console.zip`](../HH4_WiFi_Console.zip)) updated **only** `HH4_GlyphC6_wifi.ino` (`35,260 B` / `902` lines → `36,161 B` / `911` lines) and `Arduino/HH4_WiFi_Console/README.md` (`2,542 B` → `4,488 B`). `HH4_GlyphC6.ino`, `hh4_tool_changer`, `hh4_wireless`, `index_html.h`, and `HH4_WiFi_Console.html` remain byte-for-byte unchanged, and the pre-revision v1 `HH4_GlyphC6_wifi.ino` (`35,260 B`) is preserved in [`FIRMWARE/Archive/HH4_WiFi_Console_v1/`](../FIRMWARE/Archive/HH4_WiFi_Console_v1/).

### Summary of Code Changes in Rev 2 (`HH4_GlyphC6_wifi.ino`)
- **PCB Schematic Net Annotations (`lines 149–157`, `205`, `751–757`):** Corrected `"handoff MD"` comment typo to `MO/MI`, documented `tooltool` PCB headers (`J2` IR `3.3 V`, `J4` A4988 `12 V` VMOT + `R6` pull-up on `EN`, `J5–J7` ID `NO/COM`, `J8` `TOP`, `J13` `BOTTOM`, `J9` ULN2003 `5 V`, `J10` servo), and aligned `PINS` command output while preserving its trailing line for the browser matcher.
- **Explicit `1/8` A4988 Microstepping Constant (`lines 156, 170, 507, 753`):** Added `constexpr uint8_t Z_MICROSTEP_DIVISOR = 8;` matching `MS1=HIGH, MS2=HIGH, MS3=LOW` on `J4`, printed in `CONFIG` and `PINS`.
- **Default Boot IR Active Polarity (`lines 157, 162`):** Added `constexpr uint8_t DEFAULT_INDEX_ACTIVE_LEVEL = HIGH;` (bench IR sensor reading high over index holes) and changed boot `MachineConfig::irActive` from `-1` to `HIGH`.

### Issues Confirmed Still Unfixed (Full Matrix in `firmware_revision_audit.md`)
- ESP-IDF builds still bind `UART_NUM_0` to `GPIO 16/17` (`app_config.h`, `sdkconfig`, NC on PCB), still specify `2 MB` flash (`4 MB` probed), and still run FreeRTOS at `100 Hz` (`10 ms` tick) with `5 s` TWDT panic enabled.
- Calibration remains **RAM-only** across all builds (`Preferences`/NVS persistence is not implemented).
- `zMove()` (`line 333`) still omits `setZEnabled(true)` when `Z_TOP` is already pressed at homing start, `pickTool()` (`line 454`) still relies on `autoCommand()` (`line 716`) for `-1` pocket checks, no hardware E-stop or physical latch sensor exists, `FAULT_ON_LINK_LOSS` remains `false` (`line 34`), and `hh4_wireless` still lacks HTTP/WebSocket handlers.
- **New Operational Risk:** Because Rev 2 defaults `cfg.irActive = HIGH` at boot, `readyForAuto()` (`line 675`) passes for IR polarity without forcing an explicit `READ`/`SET IR` check — operators must still run `READ` over hole vs. disc and override via `SET IR LOW` if the installed IR sensor outputs active-LOW.

---

## 18. Revision 3 Final Update — Promoted Active Release (`2026-12-19`)

[`FIRMWARE/Arduino/HH4_WiFi_Console/`](../FIRMWARE/Arduino/HH4_WiFi_Console/) now holds **Revision 3** (`41,414 B`, `1,037` lines), with prior Rev 2 archived under [`FIRMWARE/Archive/HH4_WiFi_Console_v2/`](../FIRMWARE/Archive/HH4_WiFi_Console_v2/) and initial v1 under [`FIRMWARE/Archive/HH4_WiFi_Console_v1/`](../FIRMWARE/Archive/HH4_WiFi_Console_v1/).

**Resolved vs. Rev 2:**
- `zMove()` (`lines 337–340`) now calls `setZEnabled(true)` before returning `true` when already at `Z_TOP` during `INIT` or `Z HOME CONFIRM`.
- Removed `DEFAULT_INDEX_ACTIVE_LEVEL = HIGH`; restored `IR_UNSET = -1` (`lines 161, 166`) and tightened `readyForAuto()` (`lines 777–780`) to require `validCal(cfg) && cfg.irActive != IR_UNSET`.
- Added validated `<Preferences.h>` NVS persistence (`"hh4-atc"`, `"cal-explicit"`, zero-padding `64 B` `CalRecord` with CRC-32, `memcmp` read-back check), legacy `"cal"` `VERIFY_IR` / `legacyIrPending` guard (`lines 566–596, 676, 721`), and `CAL completeness=COMPLETE|PARTIAL missing=...` reporting synced to `HH4_WiFi_Console.html` (`lines 514–516, 792`).


