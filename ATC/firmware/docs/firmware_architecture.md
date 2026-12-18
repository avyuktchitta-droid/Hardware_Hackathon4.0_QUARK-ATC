# Firmware Architecture — HH4 Automatic Tool Changer

**Target:** ESP32-C6 (`Glyph C6`)  
**Reference Implementation:** [`HH4_GlyphC6.ino`](../FIRMWARE/Arduino/HH4_GlyphC6/HH4_GlyphC6.ino) (Arduino-ESP32 3.x)  
**Detailed Line-by-Line Reference:** [`FIRMWARE_TECHNICAL_ANALYSIS_FOR_CHATGPT.md`](FIRMWARE_TECHNICAL_ANALYSIS_FOR_CHATGPT.md)

---

## 1. Architectural Patterns Across Variants

The codebase implements the same ATC state machine and motion policies using two distinct runtime architectures:

### 1.1 Arduino Single-Owner Loop (`HH4_GlyphC6.ino` & `HH4_GlyphC6_wifi.ino`)
- **Single Motion Thread (`loop()`):** All serial parsing (`serviceSerial()`), state transitions (`dispatch()`), sensor reads, and actuator stepping execute synchronously on the Arduino loop task.
- **Cooperative `STOP` Polling (`pauseUs()`):** Every step delay and sensor settle window runs a `micros()` loop (`pauseUs()`, `HH4_GlyphC6.ino:94-106`) that calls `serviceSerial()` repeatedly so a `STOP` command sets `faulted = true` mid-motion.
- **Wi-Fi Task Isolation (`HH4_GlyphC6_wifi.ino`):** Spawns one FreeRTOS task `netTask` (`10,240`-byte stack, priority `1`) running `WebServer` (`:80`), `WebSocketsServer` (`:81`), and `MDNS` (`hh4.local`). Authenticated commands enter `loop()` via FreeRTOS queue `inQ` (depth `8`), while `Tee Out` routes output lines to USB Serial and `outQ` (depth `32`).

### 1.2 ESP-IDF Layered Static-RTOS Architecture (`hh4_tool_changer` & `hh4_wireless`)
- **Entry Chain:** `app_main()` (`main/entry.c`) → `app_start()` (`firmware/app/app.c`) → `machine_port_start()` (`platforms/esp32/machine_port.c`).
- **Four Static FreeRTOS Tasks (`machine_port.c:306-314`):**
  1. `hh4_inputs` (Priority `6`): Polls `Z_TOP` / `Z_BOTTOM` every tick (`10 ms` at `100 Hz` tick rate), tracks `15 ms` overlap faults (`cancel_code = 2`), and updates `input_sample_us`.
  2. `hh4_controller` (Priority `5`): Sole owner of `services/machine.c` RAM state and actuator GPIOs. Drains `commands` queue (depth `8`) and publishes `machine_snapshot_t` to `snapshots`.
  3. `hh4_console` (Priority `4`): Reads `UART_NUM_0` (64-byte chunks), normalizes commands, intercepts `STOP` immediately (`cancel_code = 1`) bypassing queue/busy checks, and queues valid lines.
  4. `hh4_telemetry` (Priority `2`): Emits console lines from `messages` queue and `10 Hz` `hh4.v1` JSON telemetry records over `UART_NUM_0`.
- **Hardware Timer ISR (`GPTimer`):** `machine_port_wait()` (`machine_port.c:109-127`) uses a `1 MHz` `GPTimer` one-shot alarm. When `step_pulse == true`, `STEP` is raised `HIGH`, the `4 µs` alarm fires `timer_alarm()` ISR to pull `STEP` `LOW`, and `xSemaphoreGiveFromISR(timer_done)` wakes `hh4_controller`.

```mermaid
flowchart TB
    subgraph Ingress["Command & Sensor Ingress"]
        SER["USB Serial / UART0<br/>(Serial / hh4_console)"]
        NET["Wi-Fi HTTP:80 + WS:81<br/>(netTask in .wifi.ino)"]
        SENS["5x Limit Switches + 1x IR<br/>(loop / hh4_inputs)"]
    end

    subgraph Sync["Queues & Cancellation"]
        Q["Command Queue (depth 8)"]
        CAN["STOP / Overlap Cancel<br/>(faulted / atomic cancel_code)"]
    end

    subgraph Core["Single Actuator Owner (loop / hh4_controller)"]
        DISP["Command Dispatcher<br/>(dispatch / machine_execute)"]
        SEQ["Motion & Sequence Engine<br/>(scan, goTo, pick, return, zMove)"]
    end

    subgraph IO["Actuators & Outputs"]
        MAG["28BYJ-48 / ULN2003<br/>GPIO 18-21 Half-Step"]
        Z["NEMA 17 / A4988<br/>STEP:22 DIR:23 EN:7"]
        SRV["MG90S Latch Servo<br/>LEDC 50Hz 14-bit GPIO 6"]
        LOG["Console & Telemetry<br/>(Serial / Out / hh4.v1 JSON)"]
    end

    SER --> Q
    NET -->|"inQ (after AUTH)"| Q
    SER & NET -->|"STOP"| CAN
    SENS -->|"15 ms Z overlap"| CAN
    Q --> DISP --> SEQ
    CAN --> DISP
    SEQ --> MAG & Z & SRV
    DISP --> LOG
```
