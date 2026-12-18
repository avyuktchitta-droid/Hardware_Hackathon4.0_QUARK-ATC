# Firmware Operation & Control Sequences

**Active Firmware (Rev 3):** [`HH4_GlyphC6_wifi.ino`](../FIRMWARE/Arduino/HH4_WiFi_Console/HH4_GlyphC6_wifi/HH4_GlyphC6_wifi.ino)  
**Wired Reference:** [`HH4_GlyphC6.ino`](../FIRMWARE/Arduino/HH4_GlyphC6/HH4_GlyphC6.ino)  
**Detailed Reference:** [`FIRMWARE_TECHNICAL_ANALYSIS_FOR_CHATGPT.md`](FIRMWARE_TECHNICAL_ANALYSIS_FOR_CHATGPT.md)

---

## 1. Operating Modes & Calibration Persistence

The controller boots into **`DISARMED`** with all motion outputs inactive and all calibration parameters unset (`irActive = -1` / `IR_UNSET`, `zUpLevel = -1`, `pitchMin = 0`, `zMin = 0`, `openUs = 0`, `closeUs = 0`).
- **Active `HH4_WiFi_Console` Rev 3:** Loads validated calibration from ESP32 NVS (`<Preferences.h>`, namespace `"hh4-atc"`, key `"cal-explicit"`, `64 B` `CalRecord` with `magic`, `version`, `microsteps = 8`, CRC-32, and `validCal()`). Missing/corrupt records fall back safely to uncalibrated defaults (`DEFAULTS`/`INVALID`/`NVS_ERROR`). Older `"cal"` records with `HIGH` trigger `VERIFY_IR` (`legacyIrPending = true`) until explicit `SET IR HIGH/LOW`. Use `SAVE CAL` while `DISARMED` to persist.
- **`HH4_GlyphC6.ino` (and ESP-IDF builds):** Calibration is stored **in RAM only** and is lost on reset.

1. **`DISARMED`:** Accepts diagnostics (`HELP`, `PINS`, `STATUS`, `READ`, `CONFIG`, `LIST`, `WATCH ON/OFF`) and `SET` commands (`SET IR`, `SET MAG_US`, `SET MAG`, `SET ZDIR`, `SET Z_US`, `SET Z`, `SET LATCH`).
2. **`BENCH` (`ARM BENCH`):** Requires `!zEnabled`. Permits uninterlocked commissioning commands (`MAG JOG/TRACE/OFF`, `Z JOG UP/DOWN`, `LATCH US/OPEN/CLOSE/OFF`, `OUT`).
3. **`AUTO` (`ARM AUTO CONFIRM`):** Requires complete calibration (`readyForAuto()`) and no simultaneous `TOP && BOTTOM` press. Operator explicitly asserts that the spindle is empty and mechanism is calibrated (`held = 0`, `heldKnown = true`, `mapValid = false`).

---

## 2. Subsystem Control Implementation

### 2.1 Carousel & Relative IR Indexing (`magazineStep`, `advanceIndex`, `scanInventory`)
- **Drive:** 8-phase half-step sequence (`HALF_STEP[8] = {1, 3, 2, 6, 4, 12, 8, 9}`) on `MAG[0..3]` at `cfg.magStepUs` (`3500 µs` default). In `AUTO`, every half-step requires `topClear()` (`TOP` pressed, `BOTTOM` released).
- **Relative Homing (`SCAN` / `INIT`):**
  1. `advanceIndex(true)` clears any partial opening if already active, seeks the next leading IR edge (`seekMax`), checks trailing edge (`widthMin..widthMax`), then performs **backlash-compensated centering** (reverses `width - offset + approach` half-steps, then steps forward `approach` half-steps). The first centered opening is assigned **`P1`**.
  2. Loops `P1..P4`: reads `stableId()`, rejects duplicate non-zero tools, records `inventory[i]`, and steps forward (`advanceIndex(false)`) checking `pitchMin..pitchMax`.
  3. On the 4th advance (wrapping back to `P1`), verifies total 4-pocket turn is within `[4 * pitchMin, 4 * pitchMax]` and re-verifies `inventory[0]`.
- **Pocket Navigation (`goToPocket`):** Always steps **forward** (`pocket = (pocket + 1) % 4`) pocket-by-pocket and verifies `stableIr()` upon arrival.

### 2.2 Three-Bit Tool Identification (`idBits`, `stableId`, `verifyTool`)
- Reads GPIO `{3, 2, 1}` (`INPUT_PULLUP`, active `LOW`) as `(B2 << 2) | (B1 << 1) | B0`.
- `stableId()` samples `5` times spaced by `5000 µs` (`20 ms` window) and immediately faults on any mismatch.
- Lookup table `TOOL_FROM_CODE[] = {0, 3, 2, 4, 1, 255, 255, 255}`:
  - `000` → Empty (`0`)
  - `100` → **T1** (`1`)
  - `010` → **T2** (`2`)
  - `001` → **T3** (`3`)
  - `011` → **T4** (`4`)
  - `101`, `110`, `111` → Fault (`255`, Invalid tool ID code)

### 2.3 Scotch-Yoke Z-Axis Control (`zMove`, `moveStroke`)
- Constant pulse period `cfg.zStepUs` (`4000 µs` default, **no acceleration profile**), `4 µs` `STEP` high pulse, `3 ms` `DIR` setup delay. `HH4_WiFi_Console` Rev 3 explicitly documents `Z_MICROSTEP_DIVISOR = 8` matching `tooltool` `J4` (`MS1=HIGH, MS2=HIGH, MS3=LOW`) and calls `setZEnabled(true)` even if `Z_TOP` is already pressed at the start of `INIT` or `Z HOME CONFIRM`.
- `EN` (GPIO 7) is pulled `LOW` (`OUTPUT_OPEN_DRAIN`) during moves and **retained `LOW` in `AUTO`** (`BENCH` releases to `INPUT_PULLUP` at endpoints).
- Monitors `TOP` and `BOTTOM` (`15 ms` rest debounce on target hit, `10 ms` debounce on origin release/reassertion, `zReleaseMax` release bound, `zMin..zMax` pulse bounds, and `45 s` wall-clock timeout).

### 2.4 MG90S Keyhole Latch (`servoCommand`)
- Configures LEDC on GPIO 6 at `50 Hz`, `14-bit` resolution (`900..2100 µs`), waits `cfg.latchSettleMs` (`350 ms` fallback).
- Provides **commanded PWM only** — no position feedback sensor verifies mechanical lock engagement.

---

## 3. Tool-Change Workflow (`PICK`, `RETURN`, `TRANSFER`, `CHANGE`)

```mermaid
flowchart TD
    CMD["CHANGE Tn (in AUTO, mapValid=true)"] --> SAME{"held == Tn?"}
    SAME -->|Yes| NOOP["Print 'Already held' -> Idle"]
    SAME -->|No| HELD{"held != 0?"}
    HELD -->|Yes| RET["goToPocket(returnPocket) -> verifyTool(0)<br/>Z Down -> Latch OPEN -> Z Up -> verifyTool(held)"]
    RET --> PICK
    HELD -->|No| PICK["goToPocket(source) -> verifyTool(Tn)"]
    PICK --> OP["Latch OPEN -> Z Down -> Latch CLOSED -> Z Up"]
    OP --> CHK["verifyTool(0) at source pocket"]
    CHK --> DONE["inventory[source]=0, held=Tn, returnPocket=source"]
    RET & PICK & OP & CHK -.->|"STOP / Sensor / Limit / Timeout"| FLT["fault(): STEP=0, MAG=0, mapValid=0<br/>(AUTO retains Z hold & latch PWM)"]
```
