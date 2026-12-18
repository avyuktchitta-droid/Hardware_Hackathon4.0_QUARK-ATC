# HH4 Four-Position Automatic Tool Changer (ATC)

**PCB Cupid Hardware Hackathon 4.0 — Problem Statement 07**
**Team Quark:** Avyukt, Tanya, Aditya, and Daivik

<p align="center">
  <img src="ATC/media/CAD/complete_cad_assembly.jpeg" alt="Complete HH4 Automatic Tool Changer CAD Assembly" width="760">
</p>

> **Project Scope & Status Summary:** This repository contains the CAD sources, fabrication files (merged laser DXF and Revision 2 STLs), clean `25`-footprint KiCad PCB project (`tooltool`), **audited Rev 3 ESP32-C6 Wi-Fi + USB Serial firmware**, cost records, media, and engineering documentation for a **four-position tabletop Automatic Tool Changer (ATC) demonstrator** handling **dummy tool holders** (not functional cutting tools). Physical PCB/part receipt, fresh Gerber generation, mechanical assembly, firmware flashing, and end-to-end tool-change validation remain **pending**.

---

## Quick Navigation

- [Project Overview & Objectives](#1-project-overview--objectives)
- [System Architecture](#2-system-architecture)
- [How the Four-Position ATC Works](#3-how-the-four-position-atc-works)
- [Mechanical Design & CAD Resources](#4-mechanical-design--cad-resources)
- [Electronics, PCB & Fabrication Resources](#5-electronics-pcb--fabrication-resources)
- [GPIO Mapping & Hardware Configuration](#6-gpio-mapping--hardware-configuration)
- [Active Rev 3 Firmware & Usage](#7-active-rev-3-firmware--usage)
- [Manufacturing & Procurement Costs](#8-manufacturing--procurement-costs)
- [Media, Exploded Views & Video](#9-media-exploded-views--video)
- [Testing & Validation Status](#10-testing--validation-status)
- [Known Limitations & Future Improvements](#11-known-limitations--future-improvements)
- [Repository Layout & Documentation Index](#12-repository-layout--documentation-index)

---

## 1. Project Overview & Objectives

Manual tool changes slow down desktop prototyping machines and introduce repeatability errors. **Team Quark's HH4 Automatic Tool Changer** demonstrates an integrated, compact, four-position ATC mechanism combining:

- **Rotary tool storage:** A four-pocket carousel holding four **dummy tool holders** (`T1`–`T4`) spaced `90°` apart.
- **Discrete positional indexing:** Optical hole detection via a reflective IR sensor using relative homing.
- **Separate binary tool identification:** Three stationary limit switches reading a 3-bit tool identity (`T1=100`, `T2=010`, `T3=001`, `T4=011`).
- **Guided vertical actuation:** A Scotch-yoke crank mechanism driven by a `NEMA 17` stepper (`1/8` microstepping) constrained by dual guide rails and top/bottom endpoint limit switches.
- **Positive mechanical retention:** A servo-rotated keyhole latch plate that engages/releases each dummy tool's pull stud.
- **Embedded control & browser UI:** A custom two-layer carrier PCB (`tooltool`) hosting a `Glyph C6` (`ESP32-C6`) controller powered over USB-C, with a `12 V, 2 A` external power supply driving the actuation rails and dual USB Serial / Wi-Fi WebSocket control (`Rev 3`).

<p align="center">
  <img src="ATC/media/CAD/cad_exploded_video.gif" alt="HH4 Automatic Tool Changer Exploded CAD Assembly Animation" width="760">
  <br>
  <em>Exploded CAD assembly animation of the four-position HH4 Automatic Tool Changer showing the structural frame, carousel magazine, Scotch-yoke Z-axis, keyhole latch head, and tool-ID reader stack.</em>
</p>

---

## 2. System Architecture

```mermaid
flowchart LR
    subgraph Power["Power Rails"]
        PSU["12 V, 2 A DC Supply (J1)"] --> VMOT["A4988 VMOT (12 V)"]
        PSU --> BUCK["MP1584 Buck (5.0 V)"]
        BUCK --> ULN["ULN2003 / 28BYJ-48 (5 V)"]
        BUCK --> SRV_PWR["MG90S Servo (5 V)"]
        USBC["USB-C (Data + Power)"] --> MCU["Glyph C6 (ESP32-C6, 3.3 V Logic)"]
    end

    subgraph Control["Control & Interfaces"]
        MCU -->|"GPIO 18-21"| ULN
        MCU -->|"STEP 22, DIR 23, EN 7"| VMOT
        MCU -->|"PWM 6 (LEDC 50 Hz)"| SRV_PWR
        IR["Reflective IR Sensor (J2, GPIO 4)"] -->|"Index Holes"| MCU
        SW_ID["3x Limit Switches (J5-J7, GPIO 3,2,1)"] -->|"3-Bit Tool ID"| MCU
        SW_Z["2x Limit Switches (J8, J13, GPIO 0,14)"] -->|"Z_TOP / Z_BOTTOM"| MCU
    end

    subgraph UI["Operator Consoles (Rev 3)"]
        USBC <--> SER["USB Serial (115200)"]
        MCU <-->|"HTTP :80 / WS :81"| WEB["Wi-Fi Web Console"]
    end
```

---

## 3. How the Four-Position ATC Works

### 3.1 Four-Pocket Tool-Change Workflow

1. **Startup (`DISARMED`):** The controller boots disarmed with stepper outputs off, Z enable released, magazine map invalid, and held tool marked `UNKNOWN`. Validated calibration saved in NVS (`cal-explicit`) loads automatically; missing/corrupt NVS falls back safely to uncalibrated defaults.
2. **Arm & Initialize (`ARM AUTO CONFIRM` → `INIT`):** After verifying an empty spindle and complete calibration (`IR`, `MAG`, `ZDIR`, `Z`, `LATCH`), the lift homes to `Z_TOP` (retaining holding torque even if already at `Z_TOP`), opens the keyhole latch, and scans all four pockets (`P1`–`P4`) sequentially.
3. **Pick (`PICK Tn`):** Indexes forward to the mapped pocket → verifies `Tn` via the three tool-ID limit switches → opens latch → strokes Z down to `Z_BOTTOM` → closes latch → strokes Z up to `Z_TOP` → confirms the source pocket reads empty (`000`).
4. **Return / Change (`RETURN [Pn]` / `CHANGE Tn`):** Indexes to a verified empty pocket (`000`) → strokes Z down → opens latch → strokes Z up → confirms the returned tool's 3-bit ID matches `held`.

### 3.2 Carousel Indexing vs. Three-Bit Tool Identification

Indexing and tool identification are **two separate hardware functions**:

- **Carousel Indexing (Reflective IR Sensor, `GPIO 4`):** A reflective IR sensor mounted below the `Ø140 mm` opaque carousel disc detects four index openings as the `28BYJ-48` stepper rotates the magazine (`ULN2003`, half-step sequence with backlash-compensated centering). During relative homing (`INIT` / `SCAN`), the **first detected opening is assigned `P1`**, and subsequent openings establish `P2`, `P3`, and `P4`. The IR sensor **only determines carousel pocket position** — it does not identify individual tools.
- **Three-Bit Tool Identification (3 Limit Switches, `GPIO 3, 2, 1`):** Three stationary active-`LOW` limit switches provide three binary inputs (MSB → LSB: `Limit1/A3/GPIO3`, `Limit2/A2/GPIO2`, `Limit3/A1/GPIO1`), giving $2^3 = 8$ possible states:

| Binary Code (`MSB..LSB`) | Assigned Meaning | Firmware Handling (`TOOL_FROM_CODE`) |
| :---: | :--- | :--- |
| `000` | Empty pocket | Valid (`0`) |
| `100` | **T1** | Valid (`1`) |
| `010` | **T2** | Valid (`2`) |
| `001` | **T3** | Valid (`3`) |
| `011` | **T4** | Valid (`4`) |
| `101`, `110`, `111` | Invalid / unassigned | **Latched fault** (`255`) |

> **Limit Switch Count:** The entire ATC uses **exactly five limit switches** — **three** for 3-bit tool identification (`Limit1`–`Limit3`) and **two** for Z-axis endpoints (`Limit4` = `Z_TOP`, `Limit5` = `Z_BOTTOM`).

### 3.3 Z-Axis Scotch-Yoke & Keyhole Latch Mechanisms

- **Z-Axis Scotch-Yoke Mechanism:** A `NEMA 17` stepper driven by an `A4988` (`1/8` microstepping hardwired on PCB `J4`) turns a crank and sliding pin inside a slotted carriage plate, converting rotary motion into guided linear vertical travel along dual guide rails. `Z_TOP` (`GPIO 0`) and `Z_BOTTOM` (`GPIO 14`) bound the stroke; carousel rotation is software-interlocked to require `Z_TOP` active and `Z_BOTTOM` released.
- **Tool-Retention Keyhole Latch:** An `MG90S` micro servo (`GPIO 6`, `50 Hz` LEDC PWM) rotates a `3 mm` laser-cut keyhole latch plate inside the head assembly. The open angle aligns the wide opening with the dummy tool's pull stud; the closed angle captures the pull stud inside the narrow slot for positive mechanical retention.

<p align="center">
  <img src="ATC/media/CAD/carousel_and_tool_id_closeup.jpeg" alt="Carousel and Tool ID Reader Closeup" width="46%">
  &nbsp;
  <img src="ATC/media/CAD/gripper_latch_and_z_axis_closeup.jpeg" alt="Keyhole Latch Head and Z-Axis Closeup" width="46%">
</p>

---

## 4. Mechanical Design & CAD Resources

All structural plates (`3 mm` laser-cut, `A01`–`A13a–d`, 16 parts) and 3D-printed parts (`P01`–`P25`, Revision 2 two-plate set) are maintained under [`ATC/hardware/Mechanical/`](ATC/hardware/Mechanical/):

| Resource | Path | Notes / Status |
|---|---|---|
| **Native Fusion 360 Archive** | [`itration-2-f3z.f3z`](ATC/hardware/Mechanical/Fusion360/itration-2-f3z.f3z) | Editable source (`22.43 MB`) |
| **STEP Export** | [`itration-2-final.step`](ATC/hardware/Mechanical/STEP/itration-2-final.step) | Vendor-neutral 3D CAD (`26.98 MB`) |
| **Material File (MTL)** | [`itration-2.mtl`](ATC/hardware/Mechanical/Fusion360/itration-2.mtl) | Retained material file (`itration-2.obj` removed to reduce repo size) |
| **Merged Laser-Cutting DXF** | [`ATC_laser_cutting_merged.dxf`](ATC/hardware/Mechanical/Laser_Cutting/DXF/ATC_laser_cutting_merged.dxf) | **CURRENT** — single consolidated DXF (`566.80 × 321.84 mm` `CUT` extent, all 16 parts; no second DXF needed) |
| **Active 3D Printing — Print 1 (Rev 2)** | [`ATC_revised_print_01_mechanical_parts.stl`](ATC/hardware/Mechanical/3D_Printing/STL/ATC_revised_print_01_mechanical_parts.stl) | **CURRENT** — `79.54 g`, `₹921.31` (structural/drive/tower/brackets/feet) |
| **Active 3D Printing — Print 2 (Rev 2)** | [`ATC_revised_print_02_head_and_tools.stl`](ATC/hardware/Mechanical/3D_Printing/STL/ATC_revised_print_02_head_and_tools.stl) | **CURRENT** — `85.40 g`, `₹989.18` (head + 4 upright dummy tool holders) |
| **Revision 1 STLs (`PART-1-HH`–`4-HH`, `PART-ALLL.stl`)** | *(removed from repository)* | Superseded / rejected prior revision; retained only as historical record in [`3d_printing_revision_history.md`](ATC/docs/Fabrication/3d_printing_revision_history.md) |

See [`mechanical_design_context.md`](ATC/docs/Mechanical_Design/mechanical_design_context.md) and [`3d_printing_revision_history.md`](ATC/docs/Fabrication/3d_printing_revision_history.md) for full part details.

---

## 5. Electronics, PCB & Fabrication Resources

The custom two-layer **`70.20 × 57.75 mm`** (`25`-footprint) carrier PCB (`tooltool`) accepts a **`12 V, 2 A` DC power supply** on `J1` (feeding `A4988` `VMOT`, auxiliary `J12` `Extra 12V`, and an `MP1584` `5.0 V` buck for the `ULN2003` and `MG90S` servo). The `Glyph C6` (`ESP32-C6`) is powered via USB-C and shares a common signal `GND`.

<p align="center">
  <img src="ATC/media/PCB/pcb_schematic_reference.jpeg" alt="HH4 Custom PCB Schematic (12 V Revision)" width="48%">
  &nbsp;
  <img src="ATC/media/PCB/pcb_layout_reference.jpeg" alt="HH4 Two-Layer PCB Layout (70.20 × 57.75 mm)" width="48%">
</p>

| Resource | Location | Contents |
|---|---|---|
| **Active KiCad 10 Project (`tooltool`)** | [`ATC/hardware/Electronics/`](ATC/hardware/Electronics/) | Clean **`25`-footprint** project: [`tooltool.kicad_pro`](ATC/hardware/Electronics/tooltool.kicad_pro), [`tooltool.kicad_sch`](ATC/hardware/Electronics/tooltool.kicad_sch) (`+12V`, `"Extra 12V"`), [`tooltool.kicad_pcb`](ATC/hardware/Electronics/tooltool.kicad_pcb) (`484 KB`, `133` tracks, `52` vias, `1` zone), `.gitignore` |
| **Gerber & Drill Exports** | *(pending fresh export)* | Fresh 10-file Gerber + drill export from the clean `70.20 × 57.75 mm` `tooltool.kicad_pcb` is **pending** (not a blocker for source submission). Superseded `2026-12-17` multi-board Gerbers were removed from the active tree. |
| **Electronics Guide** | [`electronics_and_pcb_guide.md`](ATC/docs/Electronics/electronics_and_pcb_guide.md) | Power architecture, connector tables, safety checks, and bring-up plan |

> **Electrical Verification Note:** The clean `tooltool.kicad_pcb` (`484 KB`, `70.20 × 57.75 mm`, `25` footprints) and `tooltool.kicad_sch` are synchronised on the **`+12V`** rail (zero `24 V` references remain in schematic, PCB, or project netclass patterns). Run KiCad 10 ERC/DRC (`kicad-cli` unavailable here) before exporting fresh Gerbers.

---

## 6. GPIO Mapping & Hardware Configuration

Verified across [`HH4_GlyphC6_wifi.ino`](ATC/firmware/FIRMWARE/Arduino/HH4_WiFi_Console/HH4_GlyphC6_wifi/HH4_GlyphC6_wifi.ino), [`tooltool.kicad_sch`](ATC/hardware/Electronics/tooltool.kicad_sch), and [`pcb_schematic_reference.jpeg`](ATC/media/PCB/pcb_schematic_reference.jpeg):

| GPIO | Board Label | PCB Connector / Subsystem | Function | Mode / Active State |
|---:|---|---|---|---|
| **18, 19, 20, 21** | `D18, D19, D20, SCK` | `J9` ULN2003 (`IN1`–`IN4`) | 28BYJ-48 carousel half-step drive (`5 V`) | `OUTPUT`, active `HIGH` |
| **22** | `MO` | `J4` A4988 `STEP` | NEMA 17 Z-axis step (`1/8` microstep fixed on PCB) | `OUTPUT`, rising edge (`4 µs`) |
| **23** | `MI` | `J4` A4988 `DIR` | NEMA 17 Z-axis direction | `OUTPUT`, `SET ZDIR` |
| **7** | `D7` | `J4` A4988 `EN` | Driver enable / hold (`R6` `10 kΩ` pull-up) | `OUTPUT_OPEN_DRAIN` ON / `INPUT_PULLUP` OFF (**active `LOW`**) |
| **6** | `D6` | `J10` MG90S `PWM` | Keyhole latch servo (`5 V` supply) | `LEDC` `50 Hz`, `14-bit` (`900–2100 µs`) |
| **3** | `A3` | `J5` `Limit1` | Tool ID Bit 2 (**MSB**) | `INPUT_PULLUP` + `10 kΩ`, active `LOW` |
| **2** | `A2` | `J6` `Limit2` | Tool ID Bit 1 (**MID**) | `INPUT_PULLUP` + `10 kΩ`, active `LOW` |
| **1** | `A1` | `J7` `Limit3` | Tool ID Bit 0 (**LSB**) | `INPUT_PULLUP` + `10 kΩ`, active `LOW` |
| **0** | `A0` | `J8` `Limit4` | Z-axis top limit (`Z_TOP`) | `INPUT_PULLUP` + `10 kΩ`, active `LOW` |
| **14** | `D14` | `J13` `Limit5` | Z-axis bottom limit (`Z_BOTTOM`) | `INPUT_PULLUP` + `10 kΩ`, active `LOW` |
| **4** | `SDA` | `J2` `Data_IR` | Carousel index-hole IR sensor (`3.3 V`) | `INPUT` (no internal pull-up), `SET IR HIGH/LOW` |

**A4988 Hardware Microstepping (`J4`):** `MS1 = +3.3V (HIGH)`, `MS2 = +3.3V (HIGH)`, `MS3 = GND (LOW)` → fixed **`1/8` microstepping** (`RESET` and `SLEEP` tied to `+3.3 V`).

See [`firmware_gpio_mapping.md`](ATC/firmware/docs/firmware_gpio_mapping.md) for the complete cross-check (including the ESP-IDF `UART_NUM_0` `GPIO 16/17` discrepancy).

---

## 7. Active Rev 3 Firmware & Usage

The single active Wi-Fi + USB Serial firmware implementation is **Revision 3** (`41,414 B`, `1,037` lines):

- **Active Rev 3 Sketch:** [`ATC/firmware/FIRMWARE/Arduino/HH4_WiFi_Console/`](ATC/firmware/FIRMWARE/Arduino/HH4_WiFi_Console/) ([`HH4_GlyphC6_wifi.ino`](ATC/firmware/FIRMWARE/Arduino/HH4_WiFi_Console/HH4_GlyphC6_wifi/HH4_GlyphC6_wifi.ino), [`index_html.h`](ATC/firmware/FIRMWARE/Arduino/HH4_WiFi_Console/HH4_GlyphC6_wifi/index_html.h), [`HH4_WiFi_Console.html`](ATC/firmware/FIRMWARE/Arduino/HH4_WiFi_Console/HH4_WiFi_Console.html), [`README.md`](ATC/firmware/FIRMWARE/Arduino/HH4_WiFi_Console/README.md))
- **Wired USB Serial Bench Reference:** [`ATC/firmware/FIRMWARE/Arduino/HH4_GlyphC6/HH4_GlyphC6.ino`](ATC/firmware/FIRMWARE/Arduino/HH4_GlyphC6/HH4_GlyphC6.ino) (`743` lines, minimal single-loop reference with `COM7` flash/boot evidence)
- **Archived Revisions:** [`HH4_WiFi_Console_v1/`](ATC/firmware/FIRMWARE/Archive/HH4_WiFi_Console_v1/) (`35,260 B`) and [`HH4_WiFi_Console_v2/`](ATC/firmware/FIRMWARE/Archive/HH4_WiFi_Console_v2/) (`36,161 B`)
- **Experimental ESP-IDF Ports (not PCB-ready):** [`hh4_tool_changer/`](ATC/firmware/FIRMWARE/ESP_IDF/hh4_tool_changer/) and [`hh4_wireless/`](ATC/firmware/FIRMWARE/ESP_IDF/hh4_wireless/) (`UART_NUM_0` on NC pins `16/17` and `2 MB` flash config)

### Key Rev 3 Capabilities (Source-Audited)
- **Dual Transport:** USB Serial (`115200`, `Serial.setTxTimeoutMs(0)`) + HTTP console (`:80`), authenticated WebSocket (`:81`), and mDNS (`hh4.local`) with AP fallback (`HH4-ToolChanger`).
- **Validated NVS Persistence (`SAVE CAL`):** Stores a 64-byte, zero-padding `CalRecord` (`magic`, `version`, `microsteps = 8`, IEEE CRC-32, bounds/group validation) under `<Preferences.h>` key `"cal-explicit"` with read-back `memcmp` verification and safe `DEFAULTS`/`INVALID`/`NVS_ERROR` fallback.
- **Explicit IR Polarity Enforcement:** Starts with `IR_UNSET = -1`; blocks `MAG TRACE`, `AUTO`, and legacy `"cal"` migration (`VERIFY_IR` / `legacyIrPending`) until the operator explicitly runs `SET IR HIGH` or `SET IR LOW`.
- **Z-Axis Holding Torque Fix (`zMove()`):** Explicitly calls `setZEnabled(true)` before returning `true` when `Z_TOP` is already pressed during `INIT` or `Z HOME CONFIRM`, ensuring `AUTO` retains holding torque.
- **Completeness Reporting:** `CAL completeness=COMPLETE|PARTIAL missing=...` and `CAL storage=...` printed on boot, `CONFIG`, and `SAVE CAL` and parsed directly by the browser console.

### Quick Flashing Summary
1. Install **WebSockets by Markus Sattler** in Arduino IDE; select **ESP32C6 Dev Module** with **USB CDC On Boot = Enabled** (leave full flash erase disabled when preserving calibration).
2. Set `WIFI_SSID`, `WIFI_PASS`, `WIFI_TOKEN`, and `AP_PASS` in `HH4_GlyphC6_wifi.ino`, then upload.
3. Run `PINS`, `CONFIG`, and `READ` while disarmed; calibrate `SET IR`, `SET MAG_US`/`SET MAG`, `SET ZDIR`, `SET Z_US`/`SET Z`, and `SET LATCH` (at `1/8` microstepping); save with `SAVE CAL` while `DISARMED`.

See [`ATC/firmware/README.md`](ATC/firmware/README.md) and [`firmware_revision_audit.md`](ATC/firmware/docs/firmware_revision_audit.md) for the full firmware guide.

---

## 8. Manufacturing & Procurement Costs

Mechanical **manufacturing costs** and electronic/hardware **component procurement costs** are tracked separately:

| Category | Item | Weight / Basis | Cost | Status |
|---|---|---:|---:|---|
| **Manufacturing** | 3D Printing — Revised Print 1 (`ATC_revised_print_01`) | `79.54 g` | `₹921.31` | CURRENT (Ordered) |
| **Manufacturing** | 3D Printing — Revised Print 2 (`ATC_revised_print_02`) | `85.40 g` | `₹989.18` | CURRENT (Ordered) |
| **Manufacturing** | Laser Cutting (`ATC_laser_cutting_merged.dxf`) | 1 merged DXF (16 parts) | `₹850.23` | CURRENT (Ordered) |
| **Manufacturing Subtotal** | **Combined Manufacturing Expenditure** | `164.94 g` + DXF | **`₹2,760.72`** | **CURRENT** |
| **Procurement (Separate)** | Electronic & Hardware Component Order | `₹4,901` parts + `₹99` delivery | **`~₹5,000`** | Separate from manufacturing |

> Superseded Revision 1 3D-printing totals (`162.56 g`, `₹1,882.71`; combined `₹2,732.94`) are archived strictly as history in [`manufacturing_costs.md`](ATC/procurement/Manufacturing_Costs/manufacturing_costs.md).

### Authoritative Purchased Fasteners (`10` line items, `115` pieces total)

| Fastener | Qty | Fastener | Qty |
|---|---:|---|---:|
| M4 screw, 25 mm | 9 | M2 × 6 mm SS304 Phillips pan-head screw | 10 |
| M4 × 30 mm SS304 hex-head bolt | 2 | M2 SS304 hex nut | 10 |
| M4 SS304 hex nut | 38 | M4 bolt, 10 mm | 27 |
| M3 × 6 mm SS304 Phillips pan-head screw | 14 | M3, 8 mm standoff | 2 |
| M3 screw, 25 mm | 1 | M3 SS304 plain washer (3.2 × 7 × 0.5 mm) | 2 |

Separate comparison against `itration-2` CAD assembly notes (kept distinct from purchased quantities) is documented in [`fastener_reconciliation.md`](ATC/procurement/Component_Order/fastener_reconciliation.md).

---

## 9. Media, Exploded Views & Video

- [`cad_exploded_video.gif`](ATC/media/CAD/cad_exploded_video.gif) — Exploded CAD assembly animation (`19.70 MB`, embedded in [Section 1](#1-project-overview--objectives))
- [`cad_exploded_video.mp4`](ATC/media/CAD/cad_exploded_video.mp4) — Full-quality exploded CAD video walkthrough (`4.03 MB`)
- [`cad_exploded_view.jpeg`](ATC/media/CAD/cad_exploded_view.jpeg) — Static exploded assembly view
- [`complete_cad_assembly.jpeg`](ATC/media/CAD/complete_cad_assembly.jpeg) — Isometric full assembly CAD render
- [`carousel_and_tool_id_closeup.jpeg`](ATC/media/CAD/carousel_and_tool_id_closeup.jpeg) — Carousel and tool-ID switch station close-up
- [`gripper_latch_and_z_axis_closeup.jpeg`](ATC/media/CAD/gripper_latch_and_z_axis_closeup.jpeg) — Keyhole latch head, servo, and Z-axis close-up
- [`pcb_schematic_reference.jpeg`](ATC/media/PCB/pcb_schematic_reference.jpeg) & [`pcb_layout_reference.jpeg`](ATC/media/PCB/pcb_layout_reference.jpeg) — Custom 2-layer PCB schematic and layout

---

## 10. Testing & Validation Status

| Stage | Status | Evidence / Notes |
|---|---|---|
| **Completed Design Deliverables** | **COMPLETE (Fresh Gerbers Pending)** | Fusion 360 (`itration-2-f3z.f3z`), STEP (`itration-2-final.step`), merged DXF, Revision 2 STLs, clean `25`-footprint KiCad `tooltool` project, CAD/PCB media, and docs. Fresh Gerbers must be re-exported from the clean `tooltool.kicad_pcb`. |
| **Completed Software / Source Verification** | **COMPLETE (Static & Audit)** | Source-level audit of Rev 3 (`41,414 B`, `1,037` lines): `zMove()` top-hold fix, `IR_UNSET` + `VERIFY_IR`/`legacyIrPending` NVS guards, `TOOL_FROM_CODE` mapping, `HTML`/`index_html.h` byte parity, RV32 zero-padding `CalRecord` layout, and `0` trailing whitespace. Prior dev-board flash/boot logs exist for `HH4_GlyphC6.ino` and `hh4_tool_changer` (`COM7`). |
| **Physical Fabrication & Delivery** | **PENDING** | 3D-printed parts, laser-cut parts, and custom PCB are designed/pending fabrication (re-export Gerbers first). Electronic components received for bench checking. |
| **Physical Assembly, Flashing & Commissioning** | **PENDING** | Rev 3 compilation/flash (`arduino-cli` absent on audit host), KiCad ERC/DRC, `12 V` rail checks, mechanical assembly, unloaded `BENCH` calibration (`1/8` microstepping), and repeated end-to-end `INIT`/`PICK`/`RETURN`/`CHANGE` tool-change validation have **not yet been performed**. |

---

## 11. Known Limitations & Future Improvements

- **Open-Loop Actuation & Retention:** Both steppers (`28BYJ-48`, `NEMA 17`) run at constant pulse periods with no acceleration ramps or stall/skip detection, and the `MG90S` keyhole latch has no independent lock-confirmation switch.
- **No Hardware E-Stop:** `STOP` is software-only over USB Serial/WebSocket; a physical `12 V` power cutoff is required during operation.
- **Wi-Fi Link Policy & Session Locking:** `FAULT_ON_LINK_LOSS` is `false` (moves complete after disconnect), and USB Serial vs. WebSocket commands share `dispatch()` without a session lock — operate from one console during motion.
- **KiCad ERC/DRC & Gerber Export:** Run ERC/DRC on the clean synchronised `tooltool` project in KiCad 10 and export fresh Gerbers before PCB manufacturing.
- **CAD-vs-Purchase Fastener Note:** Confirm bolting vs. gluing for `M4×10` (`27` purchased vs. `33` drawn / `51` full-bolted CAD notes); see [`fastener_reconciliation.md`](ATC/procurement/Component_Order/fastener_reconciliation.md).
- **Optional Future Improvements:** Add acceleration profiles, closed-loop latch feedback switch, hardware E-stop relay, `RESET CAL` NVS erase command, and native USB-CDC console + `4 MB` flash config in the experimental ESP-IDF ports.

---

## 12. Repository Layout & Documentation Index

```text
TeamQuark-HH_4.0/
├── README.md                                 # Central submission navigation page
├── .gitignore                                # KiCad, OS, and IDE exclusions
├── LICENSE
└── ATC/
    ├── README.md                             # Concise ATC engineering index
    ├── docs/
    │   ├── Electronics/electronics_and_pcb_guide.md
    │   ├── Fabrication/3d_printing_revision_history.md
    │   ├── Mechanical_Design/mechanical_design_context.md
    │   └── Project_Management/
    │       ├── file_inventory.md
    │       ├── project_handoff_18.md
    │       └── remaining_files_and_evidence.md
    ├── firmware/
    │   ├── README.md                         # Firmware selector & guide
    │   ├── docs/                             # Architecture, GPIO, operation, safety, Rev 3 audit, ChatGPT report
    │   ├── verification/verification_status.md
    │   ├── HH4_WiFi_Console.zip              # Rev 3 snapshot archive
    │   └── FIRMWARE/
    │       ├── Arduino/HH4_WiFi_Console/     # ACTIVE Rev 3 (Wi-Fi + USB Serial)
    │       ├── Arduino/HH4_GlyphC6/          # Wired USB Serial reference
    │       ├── Archive/HH4_WiFi_Console_v1/  # Archived v1
    │       ├── Archive/HH4_WiFi_Console_v2/  # Archived v2
    │       └── ESP_IDF/                      # Experimental ports (hh4_tool_changer, hh4_wireless)
    ├── hardware/
    │   ├── Electronics/                      # Clean tooltool.{kicad_pro,kicad_sch,kicad_pcb}, .gitignore
    │   └── Mechanical/{Fusion360, STEP, Laser_Cutting/DXF, 3D_Printing/STL}/
    ├── media/{CAD, PCB}/                     # Exploded GIF & MP4, CAD stills, PCB references
    └── procurement/{Component_Order, Manufacturing_Costs}/
```

| Supporting Document | Purpose |
|---|---|
| [`ATC/README.md`](ATC/README.md) | Condensed ATC module index |
| [`mechanical_design_context.md`](ATC/docs/Mechanical_Design/mechanical_design_context.md) | CAD geometry, part list, merged DXF, and assembly guide |
| [`electronics_and_pcb_guide.md`](ATC/docs/Electronics/electronics_and_pcb_guide.md) | `12 V` electrical design, connectors, and bring-up checklist |
| [`3d_printing_revision_history.md`](ATC/docs/Fabrication/3d_printing_revision_history.md) | Revision 1 (`REJECTED`) vs Revision 2 (`CURRENT`) STLs |
| [`ATC/firmware/README.md`](ATC/firmware/README.md) | Firmware variant guide and commissioning recommendations |
| [`firmware_revision_audit.md`](ATC/firmware/docs/firmware_revision_audit.md) | Revision audit matrix (`v1` → `v2` → `v3`) |
| [`FIRMWARE_TECHNICAL_ANALYSIS_FOR_CHATGPT.md`](ATC/firmware/docs/FIRMWARE_TECHNICAL_ANALYSIS_FOR_CHATGPT.md) | Full self-contained line-by-line firmware technical report |
| [`verification_status.md`](ATC/firmware/verification/verification_status.md) | Dev-board evidence and pending physical tests |
| [`manufacturing_costs.md`](ATC/procurement/Manufacturing_Costs/manufacturing_costs.md) | Current manufacturing costs (`₹2,760.72`) vs superseded quotes |
| [`fastener_reconciliation.md`](ATC/procurement/Component_Order/fastener_reconciliation.md) | Confirmed fastener inventory vs CAD requirements |
| [`file_inventory.md`](ATC/docs/Project_Management/file_inventory.md) | Master repository file register |
| [`remaining_files_and_evidence.md`](ATC/docs/Project_Management/remaining_files_and_evidence.md) | Missing files, pending verification items, and optional artifacts |
| [`project_handoff_18.md`](ATC/docs/Project_Management/project_handoff_18.md) | Historical consolidated engineering handoff |
