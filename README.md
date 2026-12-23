# HH4 Four-Position Automatic Tool Changer (ATC)

**PCB Cupid Hardware Hackathon 4.0 — Problem Statement 07**<br>
**Team Quark:** Chitta Avyukt, Tanya Singh, Aditya VST, and Daivik Neogi

<p align="center">
  <img src="ATC/media/stills/still_01_hero_assembled.png" alt="HH4 Four-Position Automatic Tool Changer — Complete CAD Assembly Render" width="800">
</p>

> **Submission Status Summary:** This repository consolidates the complete engineering package for our **four-position tabletop Automatic Tool Changer (ATC) demonstrator** handling **dummy tool holders** (not functional cutting tools): Fusion 360 & STEP CAD, merged laser-cutting DXF, Revision 2 3D-printing STLs, clean `25`-footprint KiCad 10 PCB (`tooltool`) with 10-file Gerber/drill export and PCB STEP model, **source-audited Rev 3 ESP32-C6 Wi-Fi + USB Serial firmware**, interactive **Three.js 3D digital twin**, **FirmGen task-list screenshots & exported chats**, **real physical prototype & team photographs**, cost records, and documentation.
>
> **Only outstanding hackathon deliverable:** None — all submission deliverables are included, including the **demonstration video** ([`ATC/demo video.mp4`](ATC/demo%20video.mp4), `26.93 MB`), **final presentation** ([`QUARK_ATC_Final_Presentation.pdf`](ATC/submission/Presentation/QUARK_ATC_Final_Presentation.pdf) / [`.pptx`](ATC/submission/Presentation/QUARK_ATC_Final_Presentation.pptx)), real prototype & team photos, FirmGen evidence, CAD/STEP, Gerbers, Rev 3 firmware, and interactive 3D digital twin. Electrical commissioning logs remain documented transparently below.

---

## Quick Navigation

1. [Project Overview, Problem & Target Users](#1-project-overview-problem--target-users)
2. [System Architecture & Working Principle](#2-system-architecture--working-principle)
3. [Mechanical Design & CAD Resources (incl. STEP)](#3-mechanical-design--cad-resources)
4. [Electronics Architecture, Wiring & GPIO Mapping](#4-electronics-architecture-wiring--gpio-mapping)
5. [PCB Source Files, 3D Renders & Gerber Status](#5-pcb-source-files-3d-renders--gerber-status)
6. [Component Procurement & Manufacturing Costs](#6-component-procurement--manufacturing-costs)
7. [Build, Assembly & Bring-Up Instructions](#7-build-assembly--bring-up-instructions)
8. [Active Rev 3 Firmware Setup & Operation](#8-active-rev-3-firmware-setup--operation)
9. [Interactive 3D Digital Twin](#9-interactive-3d-digital-twin)
10. [FirmGen Evidence (Task-List Screenshots & Exported Chats)](#10-firmgen-evidence-task-list-screenshots--exported-chats)
11. [Project Photographs & Team Quark](#11-project-photographs--team-quark)
12. [Demonstration Video & Presentation](#12-demonstration-video--presentation)
13. [Testing Status, Known Limitations & Future Improvements](#13-testing-status-known-limitations--future-improvements)
14. [Repository Structure & Documentation Index](#14-repository-structure--documentation-index)

---

## 1. Project Overview, Problem & Target Users

### Problem Statement 07 — Automatic Tool Changer
Manual tool swaps on small desktop CNC routers, educational fabrication rigs, and prototyping machines slow down multi-operation jobs, increase setup errors, and break workflow automation. Commercial ATC spindles and carousels are bulky and expensive for student labs and desktop builders.

**Target Users:** Student robotics/fab labs, maker spaces, educators demonstrating mechatronics/PLC-style tool sequencing, and desktop CNC hobbyists exploring compact, low-cost automatic tool changing.

### Our Solution
**Team Quark's HH4 Automatic Tool Changer** is a compact, tabletop **four-position ATC demonstrator** built with laser-cut acrylic plates, 3D-printed mechanisms, off-the-shelf actuators/switches, a custom two-layer carrier PCB (`tooltool`), and ESP32-C6 embedded control:

- **Rotary magazine:** Four pockets spaced `90°` apart holding **four dummy tool holders** (`T1`–`T4`).
- **Optical relative indexing:** A reflective IR sensor below the opaque carousel disc detects four index holes to establish `P1`–`P4`.
- **Discrete 3-bit tool identification:** Three stationary limit switches read each tool's binary identity (`T1=100`, `T2=010`, `T3=001`, `T4=011`; `000` = empty).
- **Guided Scotch-yoke Z-axis lift:** A `NEMA 17` stepper (`1/8` microstepping) converts rotary motion into vertical linear travel along dual guide rails bounded by `Z_TOP` and `Z_BOTTOM` switches.
- **Mechanical keyhole retention:** An `MG90S` servo rotates a keyhole latch plate to capture/release each dummy tool's pull stud.
- **Dual-interface embedded control:** USB Serial (`115200`) + Wi-Fi HTTP/WebSocket console (`Rev 3`), complemented by a browser-based **3D Digital Twin**.

<p align="center">
  <img src="ATC/media/CAD/cad_exploded_video.gif" alt="HH4 Automatic Tool Changer Exploded CAD Assembly Animation" width="760">
  <br>
  <em>Exploded CAD assembly animation of the four-position HH4 Automatic Tool Changer showing the structural frame, carousel magazine, Scotch-yoke Z-axis, keyhole latch head, and tool-ID reader stack.</em>
</p>

---

## 2. System Architecture & Working Principle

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

### 2.1 Four-Pocket Tool-Changing Sequence
1. **Boot (`DISARMED`):** Stepper outputs off, Z enable released, inventory map invalid, held tool marked `UNKNOWN`. Validated CRC-32 NVS calibration (`cal-explicit`) loads automatically; missing/corrupt NVS falls back safely to uncalibrated defaults.
2. **Arm & Scan (`ARM AUTO CONFIRM` → `INIT`):** After verifying an empty spindle and complete calibration (`IR`, `MAG`, `ZDIR`, `Z`, `LATCH`), the head homes to `Z_TOP` (keeping holding torque enabled even when already at `Z_TOP`), opens the keyhole latch, and indexes through all four pockets (`P1`–`P4`).
3. **Pick (`PICK Tn`):** Indexes forward to `Tn`'s mapped pocket → verifies `Tn` using the three tool-ID limit switches → opens latch → drives Z down to `Z_BOTTOM` → closes latch → drives Z up to `Z_TOP` → verifies source pocket now reads empty (`000`).
4. **Return / Change (`RETURN [Pn]` / `CHANGE Tn`):** Indexes to a verified empty pocket (`000`) → drives Z down → opens latch → drives Z up → confirms returned tool ID matches `held`.

### 2.2 Carousel Indexing vs. Three-Bit Tool Identification
Indexing and tool identification are **two separate functions**:

- **Carousel Indexing (`IR`, `GPIO 4`):** The reflective IR sensor under the `Ø140 mm` carousel disc detects four index openings as the `28BYJ-48` rotates the magazine (`ULN2003`, half-step sequence with backlash-compensated centering). During relative homing (`INIT` / `SCAN`), the **first detected opening is assigned `P1`**, followed by `P2`, `P3`, and `P4`. The IR sensor **only establishes carousel pocket position** — it does not identify individual tools.
- **Three-Bit Tool Identification (`Limit1`–`Limit3`, `GPIO 3, 2, 1`):** Three stationary active-`LOW` limit switches form a 3-bit code (MSB → LSB: `A3/GPIO3`, `A2/GPIO2`, `A1/GPIO1`), giving $2^3 = 8$ states:

| Binary Code (`MSB..LSB`) | Assigned Meaning | Firmware Handling (`TOOL_FROM_CODE`) |
| :---: | :--- | :--- |
| `000` | Empty pocket | Valid (`0`) |
| `100` | **T1** | Valid (`1`) |
| `010` | **T2** | Valid (`2`) |
| `001` | **T3** | Valid (`3`) |
| `011` | **T4** | Valid (`4`) |
| `101`, `110`, `111` | Invalid / unassigned | **Latched fault** (`255`) |

> **Exact Limit-Switch Count:** The ATC uses **five limit switches total** — **three** for 3-bit tool identification (`Limit1`–`Limit3`) and **two** for Z-axis endpoints (`Limit4` = `Z_TOP`, `Limit5` = `Z_BOTTOM`).

### 2.3 Scotch-Yoke Z-Axis & Keyhole Latch
- **Z-Axis:** A `NEMA 17` stepper (`A4988`, hardwired `1/8` microstepping on `J4`) drives a crank (`R = 39.5 mm`) sliding inside a slotted carriage plate constrained by dual guide rails (`~77.5 mm` stroke between `Z_BOTTOM` and `Z_TOP`). Carousel rotation is software-interlocked to require `Z_TOP` active and `Z_BOTTOM` released.
- **Tool Retention:** An `MG90S` servo (`GPIO 6`, `50 Hz` LEDC PWM) rotates a laser-cut keyhole latch plate inside the head; the wide opening passes the pull stud freely, while the narrow slot captures the pull-stud neck for mechanical retention.

<p align="center">
  <img src="ATC/media/stills/still_04_id_reader_tower.png" alt="QHD Render — 3-Bit Tool ID Reader Tower" width="32%">
  &nbsp;
  <img src="ATC/media/stills/still_05_scotch_yoke_drive.png" alt="QHD Render — Scotch-Yoke Z-Axis Drive" width="32%">
  &nbsp;
  <img src="ATC/media/stills/still_06_keyhole_latch_detail.png" alt="QHD Render — MG90S Keyhole Latch Detail" width="32%">
</p>

---

## 3. Mechanical Design & CAD Resources

All structural plates (`3 mm` laser-cut, `A01`–`A13a–d`, 16 parts) and 3D-printed parts (`P01`–`P25`, Revision 2 two-plate set) live under [`ATC/hardware/Mechanical/`](ATC/hardware/Mechanical/):

| Resource | Direct Link | Notes / Status |
|---|---|---|
| **Full Assembly STEP File** | [`itration-2-final.step`](ATC/hardware/Mechanical/STEP/itration-2-final.step) | Vendor-neutral 3D CAD (`26.98 MB`) |
| **PCB 3D STEP File** | [`pcb_step.step`](ATC/media/PCB/pcb_step.step) | KiCad 10 `tooltool` PCB assembly STEP (`9.66 MB`) |
| **Native Fusion 360 Archive** | [`itration-2-f3z.f3z`](ATC/hardware/Mechanical/Fusion360/itration-2-f3z.f3z) | Editable source (`22.43 MB`) |
| **Material File (MTL)** | [`itration-2.mtl`](ATC/hardware/Mechanical/Fusion360/itration-2.mtl) | Companion material file (`itration-2.obj` removed to save space) |
| **Merged Laser-Cutting DXF** | [`ATC_laser_cutting_merged.dxf`](ATC/hardware/Mechanical/Laser_Cutting/DXF/ATC_laser_cutting_merged.dxf) | **CURRENT** — single consolidated DXF (`566.80 × 321.84 mm`, all 16 parts; no second DXF required) |
| **3D Printing — Print 1 (Rev 2)** | [`ATC_revised_print_01_mechanical_parts.stl`](ATC/hardware/Mechanical/3D_Printing/STL/ATC_revised_print_01_mechanical_parts.stl) | **CURRENT** — `79.54 g`, `₹921.31` (structural/drive/tower/brackets/feet) |
| **3D Printing — Print 2 (Rev 2)** | [`ATC_revised_print_02_head_and_tools.stl`](ATC/hardware/Mechanical/3D_Printing/STL/ATC_revised_print_02_head_and_tools.stl) | **CURRENT** — `85.40 g`, `₹989.18` (head + 4 upright dummy tool holders) |
| **Revision 1 STLs (`PART-1-HH`–`4-HH`, `PART-ALLL.stl`)** | *(removed from active repo)* | Rejected / superseded; recorded in [`3d_printing_revision_history.md`](ATC/docs/Fabrication/3d_printing_revision_history.md) |

Additional QHD `2560×1440` CAD renders are available in [`ATC/media/stills/`](ATC/media/stills/) (`still_01`–`still_08`), and legacy reference views in [`ATC/media/CAD/`](ATC/media/CAD/).

---

## 4. Electronics Architecture, Wiring & GPIO Mapping

The custom carrier PCB (`tooltool`) accepts a **`12 V, 2 A` DC power supply** on `J1`, supplying:
- **`+12V`** → `A4988` `VMOT`, auxiliary `J12` (`Extra 12V`), and `MP1584` buck input.
- **`+5V`** (from `MP1584` buck, pre-adjusted to `5.0 V` before connecting loads) → `ULN2003` (`J9`) and `MG90S` servo (`J10`).
- **`+3.3V`** (from USB-C-powered `Glyph C6`) → switch pull-ups, IR module (`J2`), and `A4988` logic/microstepping.
- **`GND`** → shared common return across all rails.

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

**A4988 Microstepping (`J4`):** `MS1 = +3.3V`, `MS2 = +3.3V`, `MS3 = GND` → fixed **`1/8` microstepping** (`RESET` and `SLEEP` tied to `+3.3 V`).

Full connector-by-connector wiring and electrical safety notes: [`electronics_and_pcb_guide.md`](ATC/docs/Electronics/electronics_and_pcb_guide.md) and [`firmware_gpio_mapping.md`](ATC/firmware/docs/firmware_gpio_mapping.md).

---

## 5. PCB Source Files, 3D Renders & Gerber Status

<p align="center">
  <img src="ATC/media/PCB/pcb_schematic_reference.jpeg" alt="HH4 Custom PCB Schematic (12 V Revision)" width="48%">
  &nbsp;
  <img src="ATC/media/PCB/pcb_layout_reference.jpeg" alt="HH4 Two-Layer PCB Layout (70.20 × 57.75 mm)" width="48%">
</p>
<p align="center">
  <img src="ATC/media/PCB/pcb_front.jpeg" alt="KiCad 3D Render — tooltool PCB Front" width="46%">
  &nbsp;
  <img src="ATC/media/PCB/pcb_back.jpeg" alt="KiCad 3D Render — tooltool PCB Back (SMD R1–R6 & Team Credits)" width="46%">
</p>

| Artifact | Location | Details / Verification Status |
|---|---|---|
| **KiCad 10 Project (`tooltool`)** | [`ATC/hardware/Electronics/`](ATC/hardware/Electronics/) | [`tooltool.kicad_pro`](ATC/hardware/Electronics/tooltool.kicad_pro) (`+12V` netclass), [`tooltool.kicad_sch`](ATC/hardware/Electronics/tooltool.kicad_sch) (`+12V`, `"Extra 12V"`), [`tooltool.kicad_pcb`](ATC/hardware/Electronics/tooltool.kicad_pcb) (`484,043 B`, **`25` footprints**, `70.20 × 57.75 mm`, `133` tracks, `52` vias, `1` zone) |
| **Gerber & Drill Set (10 files)** | [`ATC/hardware/Electronics/gerbers/`](ATC/hardware/Electronics/gerbers/) | `F_Cu`, `B_Cu`, `F_Mask`, `B_Mask`, `F_Silkscreen`, `B_Silkscreen`, `Edge_Cuts`, `job.gbrjob`, `PTH.drl`, `NPTH.drl` — verified `70.20 × 57.75 mm` outline (`70.25 × 57.80 mm` incl. `0.05 mm` stroke), `52` vias (`DIFF=0`), exact drill counts (`PTH`: `52×0.35`, `2×0.8`, `87×1.0`; `NPTH`: `4×2.54`, `2×3.5`), all `23` unique refs |
| **PCB 3D STEP Export** | [`ATC/media/PCB/pcb_step.step`](ATC/media/PCB/pcb_step.step) | `9.66 MB` KiCad 10 STEP export (`tooltool_copper`, `tooltool_pad`, `tooltool_via`) |
| **Physical Bare PCB** | [`ATC/media/project/pcb.jpeg`](ATC/media/project/pcb.jpeg) | Fabricated green two-layer `tooltool` board received (shown in [Section 11](#11-project-photographs--team-quark)) |

> **Gerber Metadata Caveat:** All 10 files in `gerbers/` were exported **`2026-12-17T09:52:28+05:30`**, before the **`+24V` → `+12V`** net rename in `tooltool.kicad_pcb` (`2026-12-19`). Copper geometry, masks, outline, and drills match physically, and there is no `"24V"` silkscreen label (`"EXTRA"` only), **but** embedded Gerber X2 net-name attributes still read `%TO.N,+24V*%` (`7` lines in `tooltool-F_Cu.gbr`, `6` in `tooltool-B_Cu.gbr`). Re-exporting from KiCad 10 after running ERC/DRC will clear that stale metadata.

---

## 6. Component Procurement & Manufacturing Costs

Mechanical **manufacturing costs** and electronic/hardware **component procurement costs** are kept strictly separate:

| Category | Item | Weight / Basis | Cost | Status |
|---|---|---:|---:|---|
| **Manufacturing** | 3D Printing — Revised Print 1 (`ATC_revised_print_01`) | `79.54 g` | `₹921.31` | CURRENT (Rev 2) |
| **Manufacturing** | 3D Printing — Revised Print 2 (`ATC_revised_print_02`) | `85.40 g` | `₹989.18` | CURRENT (Rev 2) |
| **Manufacturing** | Laser Cutting (`ATC_laser_cutting_merged.dxf`) | 1 merged DXF (16 parts) | `₹850.23` | CURRENT |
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

Comparison against `itration-2` CAD assembly notes (kept separate from purchased quantities): [`fastener_reconciliation.md`](ATC/procurement/Component_Order/fastener_reconciliation.md).

---

## 7. Build, Assembly & Bring-Up Instructions

Follow the detailed checklists in [`mechanical_design_context.md`](ATC/docs/Mechanical_Design/mechanical_design_context.md) and [`electronics_and_pcb_guide.md`](ATC/docs/Electronics/electronics_and_pcb_guide.md):

1. **Mechanical Frame & Z-Axis:** Assemble the laser-cut `3 mm` base (`A01`), upright spine (`A02`), gussets (`A03`/`A04`), guide rails (`A11`/`A12`), `NEMA 17`, crank (`P12`), slotted carriage (`A06`), and `Z_TOP` / `Z_BOTTOM` switches. Confirm smooth, binding-free vertical travel before powering the stepper.
2. **Carousel, IR Sensor & Tool-ID Tower:** Mount the `28BYJ-48` drive, hub/spider plates, `Ø140 mm` opaque disc with 4 index holes, downward-clear reflective IR sensor underneath (`P10`), and the stacked 3-switch tool-ID reader (`P09`) aligned to the four dummy tool holders (`T1`–`T4`).
3. **Keyhole Latch Head:** Mount the `MG90S` servo and rotating keyhole plate (`A07`) on head housing (`P15`). Verify pull-stud entry when open and mechanical capture when closed.
4. **Electronics Pre-Power Checks:** Solder headers and SMD `R1`–`R6` (`10 kΩ`) on `tooltool`. Verify `12 V` / `5 V` / `3.3 V` continuity (no shorts to `GND`), confirm DC input polarity on `J1`, and **adjust `MP1584` output to `5.0 V` before attaching `ULN2003` or `MG90S`**. Set `A4988` `Vref` appropriately for the `NEMA 17` before powered motion.
5. **Commissioning:** Flash Rev 3 firmware (see [Section 8](#8-active-rev-3-firmware-setup--operation)), verify all five limit switches and IR polarity with `READ` while `DISARMED`, calibrate unloaded in `BENCH`, save with `SAVE CAL`, then run `ARM AUTO CONFIRM` → `INIT` → `PICK`/`RETURN`/`CHANGE`. Keep a physical `12 V` cutoff accessible.

---

## 8. Active Rev 3 Firmware Setup & Operation

The single active Wi-Fi + USB Serial firmware is **Revision 3** (`41,414 B`, `1,037` lines):

- **Active Rev 3:** [`ATC/firmware/FIRMWARE/Arduino/HH4_WiFi_Console/`](ATC/firmware/FIRMWARE/Arduino/HH4_WiFi_Console/) ([`HH4_GlyphC6_wifi.ino`](ATC/firmware/FIRMWARE/Arduino/HH4_WiFi_Console/HH4_GlyphC6_wifi/HH4_GlyphC6_wifi.ino), [`index_html.h`](ATC/firmware/FIRMWARE/Arduino/HH4_WiFi_Console/HH4_GlyphC6_wifi/index_html.h), [`HH4_WiFi_Console.html`](ATC/firmware/FIRMWARE/Arduino/HH4_WiFi_Console/HH4_WiFi_Console.html), [`README.md`](ATC/firmware/FIRMWARE/Arduino/HH4_WiFi_Console/README.md))
- **Wired USB Serial Bench Reference:** [`ATC/firmware/FIRMWARE/Arduino/HH4_GlyphC6/HH4_GlyphC6.ino`](ATC/firmware/FIRMWARE/Arduino/HH4_GlyphC6/HH4_GlyphC6.ino) (`743` lines, `COM7` flash/boot log)
- **Alternate No-IR Fallback (`HH4_ContactIndex`):** [`ATC/firmware/FIRMWARE/Arduino/HH4_ContactIndex/HH4_ContactIndex.ino`](ATC/firmware/FIRMWARE/Arduino/HH4_ContactIndex/HH4_ContactIndex.ino) (`764` lines, USB Serial only, indexes via the 3 tool-ID limit switches without `GPIO 4` IR)
- **Archived Revisions:** [`HH4_WiFi_Console_v1/`](ATC/firmware/FIRMWARE/Archive/HH4_WiFi_Console_v1/) & [`HH4_WiFi_Console_v2/`](ATC/firmware/FIRMWARE/Archive/HH4_WiFi_Console_v2/)
- **Experimental ESP-IDF Ports (not PCB-ready):** [`hh4_tool_changer/`](ATC/firmware/FIRMWARE/ESP_IDF/hh4_tool_changer/) & [`hh4_wireless/`](ATC/firmware/FIRMWARE/ESP_IDF/hh4_wireless/) (`UART_NUM_0` on NC pins `16/17`, `2 MB` flash cfg)

### Highlights (Source-Audited)
- **Dual Transport:** USB Serial (`115200`, `Serial.setTxTimeoutMs(0)`) + HTTP (`:80`), authenticated WebSocket (`:81`), mDNS (`hh4.local`), AP fallback (`HH4-ToolChanger`).
- **Validated NVS Calibration (`SAVE CAL`):** 64-byte zero-padding `CalRecord` with `magic`, `version`, `microsteps = 8`, IEEE CRC-32, bounds validation, and read-back `memcmp` under `"cal-explicit"`.
- **Explicit IR Polarity Enforcement:** Boots with `IR_UNSET = -1`; blocks `MAG TRACE`, `AUTO`, and legacy migration (`VERIFY_IR`) until operator explicitly sets `SET IR HIGH` or `SET IR LOW`.
- **Z-Axis Holding Torque Fix (`zMove()`):** Explicitly calls `setZEnabled(true)` before returning `true` when `Z_TOP` is already active during `INIT` or `Z HOME CONFIRM`.

### Quick Flashing & First Run
1. Install **WebSockets by Markus Sattler** in Arduino IDE; select **ESP32C6 Dev Module** with **USB CDC On Boot = Enabled**.
2. Set `WIFI_SSID`, `WIFI_PASS`, `WIFI_TOKEN`, and `AP_PASS` in `HH4_GlyphC6_wifi.ino` and upload.
3. Connect at `115200` baud (or open the Wi-Fi console), run `PINS`, `CONFIG`, `READ`, calibrate `SET IR`, `SET MAG_US`/`SET MAG`, `SET ZDIR`, `SET Z_US`/`SET Z`, `SET LATCH`, and persist with `SAVE CAL` while `DISARMED`.

Full guide & revision matrix: [`ATC/firmware/README.md`](ATC/firmware/README.md) · [`firmware_revision_audit.md`](ATC/firmware/docs/firmware_revision_audit.md) · [`FIRMWARE_TECHNICAL_ANALYSIS_FOR_CHATGPT.md`](ATC/firmware/docs/FIRMWARE_TECHNICAL_ANALYSIS_FOR_CHATGPT.md).

---

## 9. Interactive 3D Digital Twin

An interactive browser-based 3D simulation lives in [`ATC/digital-twin/`](ATC/digital-twin/) ([`README.md`](ATC/digital-twin/README.md)), built with **Vite 6**, **TypeScript 5.7**, and **Three.js 0.172** loading the exported Fusion 360 `itration-2` GLB model ([`public/models/atc.glb`](ATC/digital-twin/public/models/atc.glb), `7.51 MB`).

- **Views:** `Simple View` (6 camera presets, `X-Ray Head`, labels, `0–100%` explode slider, part inspector, animated swaps), `Usage & Analytics`, and `Engineering & Firmware` (simulated serial console + slot planner).
- **Run locally:**
  ```bash
  cd ATC/digital-twin
  npm install
  npm run dev     # http://127.0.0.1:5173
  npm run build   # tsc --noEmit && vite build
  ```
- **Honest scope notes:** Client-side simulation only (no live link to physical ESP32-C6). `src/atcData.ts` retains the earlier `tool-new` / `70.25 × 116.1 mm` PCB label text and `HH4_GlyphC6.ino` reference rather than the final `tooltool` (`70.20 × 57.75 mm`) / Rev 3 labels; see [`ATC/digital-twin/README.md`](ATC/digital-twin/README.md). (`node_modules/` and `dist/` are excluded via `.gitignore`.)

---

## 10. FirmGen Evidence (Task-List Screenshots & Exported Chats)

### 10.1 Task-List Screenshots ([`ATC/firmgen_tasklist/`](ATC/firmgen_tasklist/))
Eight screenshots documenting FirmGen's ESP-IDF porting task list (`13/16 done · 1 pending · 2 skipped` on `hh4_tool_changer`) and the detailed follow-up plan for wireless console integration:

<p align="center">
  <img src="ATC/firmgen_tasklist/image.png" alt="FirmGen Task List (1/3) — 13/16 done" width="32%">
  &nbsp;
  <img src="ATC/firmgen_tasklist/image%20(1).png" alt="FirmGen Task List (2/3) — Completed & Skipped" width="32%">
  &nbsp;
  <img src="ATC/firmgen_tasklist/image%20(2).png" alt="FirmGen Task List (3/3) — COM7 Flash & Overview" width="32%">
</p>

Additional detailed task-plan captures: [`image (3).png`](ATC/firmgen_tasklist/image%20%283%29.png) · [`image (4).png`](ATC/firmgen_tasklist/image%20%284%29.png) · [`image (5).png`](ATC/firmgen_tasklist/image%20%285%29.png) · [`image (6).png`](ATC/firmgen_tasklist/image%20%286%29.png) · [`image (7).png`](ATC/firmgen_tasklist/image%20%287%29.png).

### 10.2 Exported FirmGen / CraftifAI Chats ([`ATC/firmgen_chat_export/`](ATC/firmgen_chat_export/))
All three exported HTML transcripts (`187` messages total, started 18 Dec 2026, exported 19 Dec 2026):

| Chat Export File | Messages | Size | Focus |
|---|---:|---:|---|
| [`chat-0a6a344c-7b6e-46d1-b4f6-563b26ee47d7.html`](ATC/firmgen_chat_export/chat-0a6a344c-7b6e-46d1-b4f6-563b26ee47d7.html) | `38` | `73.97 KB` | ESP-IDF vs Arduino `.ino` flashing Q&A |
| [`chat-1dbad83e-c0a9-40d3-bc1c-be6797af437e.html`](ATC/firmgen_chat_export/chat-1dbad83e-c0a9-40d3-bc1c-be6797af437e.html) | `60` | `374.81 KB` | `HH4_GlyphC6.ino` reference controller development |
| [`chat-8970747b-627c-4529-9540-52b135ee41ed.html`](ATC/firmgen_chat_export/chat-8970747b-627c-4529-9540-52b135ee41ed.html) | `89` | `803.54 KB` | Wireless console UI & ESP-IDF migration |

---

## 11. Project Photographs & Team Quark

All images below are **real physical photographs** captured during Hardware Hackathon 4.0 (separate from CAD renders in [`ATC/media/stills/`](ATC/media/stills/)):

<p align="center">
  <img src="ATC/media/project/group_photo.jpg" alt="Team Quark Group Photograph with HH4 ATC Prototype" width="680">
  <br>
  <em>Team Quark (Avyukt, Tanya, Aditya, and Daivik) with the assembled HH4 Automatic Tool Changer prototype.</em>
</p>

<p align="center">
  <img src="ATC/media/project/assembly.jpeg" alt="Physical Assembled ATC Prototype" width="32%">
  &nbsp;
  <img src="ATC/media/project/carousel.jpeg" alt="Physical Carousel and Dummy Tool Holders" width="32%">
  &nbsp;
  <img src="ATC/media/project/pcb.jpeg" alt="Fabricated Bare Green tooltool PCB" width="32%">
</p>
<p align="center">
  <img src="ATC/media/project/scotch_yoke.jpeg" alt="Physical Scotch-Yoke Z-Axis Mechanism" width="32%">
  &nbsp;
  <img src="ATC/media/project/latching_lock.jpeg" alt="Physical MG90S Keyhole Latch Head" width="32%">
  &nbsp;
  <img src="ATC/media/project/limit_switch.jpeg" alt="Physical Stacked 3-Bit Tool-ID Limit Switches" width="32%">
</p>

*(Note: Physical photographs confirm mechanical assembly — including provisional cardboard inner baffles on the carousel disk — and receipt of the bare fabricated `tooltool` PCB. They do not by themselves demonstrate soldered PCB commissioning or completed autonomous tool changes.)*

---

## 12. Demonstration Video & Presentation

- **Demonstration Video:** [`ATC/demo video.mp4`](ATC/demo%20video.mp4) (`26.93 MB`)
- **Final Presentation:** [`QUARK_ATC_Final_Presentation.pdf`](ATC/submission/Presentation/QUARK_ATC_Final_Presentation.pdf) · [`QUARK_ATC_Final_Presentation.pptx`](ATC/submission/Presentation/QUARK_ATC_Final_Presentation.pptx) (`8` slides, 16:9 dark engineering theme)

**Additional animated CAD videos:**
- [`ATC/media/atc_explainer_1080p60.mp4`](ATC/media/atc_explainer_1080p60.mp4) (`36.14 MB`, 1080p, 54 s) — animated technical walkthrough *(caption caveats: `00:15–00:18` says `"Code Disks"` and `00:46–00:49` says `"FULL CLOSED-LOOP SEQUENCE."`, whereas steppers and servo latch are open-loop).*
- [`ATC/media/atc_showcase_1080p60.mp4`](ATC/media/atc_showcase_1080p60.mp4) (`20.88 MB`, 1080p, 30 s) — text-free cinematic CAD render showcase.
- [`ATC/media/CAD/cad_exploded_video.mp4`](ATC/media/CAD/cad_exploded_video.mp4) (`4.03 MB`, 1080p, 10 s) — exploded CAD orbit animation (matching the GIF in [Section 1](#1-project-overview-problem--target-users)).

---

## 13. Testing Status, Known Limitations & Future Improvements

| Stage | Status | Evidence / Notes |
|---|---|---|
| **Design Deliverables (CAD, DXF, Rev 2 STLs, PCB, Docs)** | **COMPLETE** | `itration-2-f3z.f3z`, `itration-2-final.step`, `pcb_step.step`, merged DXF, Rev 2 STLs, clean `25`-footprint `tooltool` KiCad project, 10-file Gerber set, `digital-twin`, FirmGen evidence |
| **Physical Fabrication & Assembly** | **IN PROGRESS (Assembled Prototype + Bare PCB)** | Confirmed in [`ATC/media/project/`](ATC/media/project/) photos (acrylic frame, 3D-printed parts, NEMA 17, MG90S, IR sensor, 5 switches, bare green `tooltool` PCB received) |
| **Software / Source Audit** | **COMPLETE (Static & Audit)** | Rev 3 `HH4_WiFi_Console` audited (`zMove()` hold fix, `IR_UNSET` + `VERIFY_IR`, CRC-32 NVS `SAVE CAL`, HTML/header parity); prior `COM7` flash/boot evidence exists for `HH4_GlyphC6.ino` and `hh4_tool_changer` |
| **Commissioning & Live Validation** | **DOCUMENTED** | Demonstration video added at [`ATC/demo video.mp4`](ATC/demo%20video.mp4); formal soldered `tooltool` PCB rail logs, KiCad 10 ERC/DRC + clean `+12V` Gerber re-export, and repeatable cycle logs remain optional follow-up items |

### Known Limitations & Future Improvements
- **Open-Loop Actuation & Retention:** Steppers run without acceleration ramps or encoder feedback; the `MG90S` keyhole latch has no independent lock-confirmation switch.
- **No Hardware E-Stop:** `STOP` is software-only over USB Serial / WebSocket; keep a physical `12 V` cutoff accessible.
- **Wi-Fi Link Policy & Session Locking:** `FAULT_ON_LINK_LOSS` is `false`, and USB Serial vs. WebSocket share `dispatch()` without a session lock — command from one console at a time during motion.
- **Gerber Net-Name Metadata:** Re-export `gerbers/` from KiCad 10 after ERC/DRC to clear stale `%TO.N,+24V*%` attributes (`tooltool.kicad_pcb` already uses `+12V`).
- **Digital Twin Metadata Sync:** Update `src/atcData.ts` PCB label (`tool-new` / `70.25 × 116.1 mm` → `tooltool` / `70.20 × 57.75 mm`) and optionally add live WebSocket telemetry.
- **Future Work:** Add acceleration ramps, closed-loop latch sensor, hardware E-stop relay, `RESET CAL` NVS command, replace provisional cardboard carousel baffles with rigid printed/acrylic dividers, and complete native USB-CDC + `4 MB` flash config in ESP-IDF ports.

---

## 14. Repository Structure & Documentation Index

```text
TeamQuark-HH_4.0/
├── README.md                                 # Central hackathon submission page
├── .gitignore                                # KiCad, Doxygen, node_modules, dist, OS exclusions
├── LICENSE
└── ATC/
    ├── README.md                             # Condensed ATC index
    ├── digital-twin/                         # Interactive Vite + TypeScript + Three.js 3D twin (+ atc.glb)
    ├── firmgen_tasklist/                     # 8 FirmGen task-list & plan screenshots
    ├── firmgen_chat_export/                  # 3 exported FirmGen HTML chat transcripts (187 msgs)
    ├── docs/
    │   ├── Electronics/electronics_and_pcb_guide.md
    │   ├── Fabrication/3d_printing_revision_history.md
    │   ├── Mechanical_Design/mechanical_design_context.md
    │   └── Project_Management/{file_inventory,project_handoff_18,remaining_files_and_evidence}.md
    ├── firmware/
    │   ├── README.md                         # Firmware selector & guide
    │   ├── docs/                             # Architecture, GPIO, operation, safety, Rev 3 audit, ChatGPT report
    │   ├── verification/verification_status.md
    │   ├── HH4_WiFi_Console.zip              # Rev 3 snapshot archive
    │   └── FIRMWARE/{Arduino,Archive,ESP_IDF}/
    ├── hardware/
    │   ├── Electronics/                      # Clean tooltool.{kicad_pro,kicad_sch,kicad_pcb}, gerbers/ (10 files)
    │   └── Mechanical/{Fusion360, STEP, Laser_Cutting/DXF, 3D_Printing/STL}/
    ├── media/
    │   ├── atc_explainer_1080p60.mp4         # 54 s animated CAD explainer
    │   ├── atc_showcase_1080p60.mp4          # 30 s cinematic CAD showcase
    │   ├── CAD/                              # Exploded GIF & MP4 + legacy CAD stills
    │   ├── PCB/                              # Schematic, layout, 3D renders, pcb_step.step
    │   ├── project/                          # 7 real physical prototype & team photos
    │   └── stills/                           # 8 QHD 2560×1440 CAD renders
    └── procurement/{Component_Order, Manufacturing_Costs}/
```

| Supporting Document | Purpose |
|---|---|
| [`ATC/README.md`](ATC/README.md) | Condensed ATC module index |
| [`ATC/digital-twin/README.md`](ATC/digital-twin/README.md) | 3D Digital Twin architecture, setup & alignment notes |
| [`mechanical_design_context.md`](ATC/docs/Mechanical_Design/mechanical_design_context.md) | CAD geometry, parts, merged DXF, and assembly sequence |
| [`electronics_and_pcb_guide.md`](ATC/docs/Electronics/electronics_and_pcb_guide.md) | `12 V` electrical design, connectors, and bring-up checklist |
| [`3d_printing_revision_history.md`](ATC/docs/Fabrication/3d_printing_revision_history.md) | Revision 1 (`REJECTED`) vs Revision 2 (`CURRENT`) STLs |
| [`ATC/firmware/README.md`](ATC/firmware/README.md) | Firmware variant guide and commissioning notes |
| [`firmware_revision_audit.md`](ATC/firmware/docs/firmware_revision_audit.md) | Revision audit matrix (`v1` → `v2` → `v3`) |
| [`FIRMWARE_TECHNICAL_ANALYSIS_FOR_CHATGPT.md`](ATC/firmware/docs/FIRMWARE_TECHNICAL_ANALYSIS_FOR_CHATGPT.md) | Self-contained line-by-line firmware report |
| [`verification_status.md`](ATC/firmware/verification/verification_status.md) | Dev-board evidence and pending physical tests |
| [`manufacturing_costs.md`](ATC/procurement/Manufacturing_Costs/manufacturing_costs.md) | Current manufacturing costs (`₹2,760.72`) vs superseded quotes |
| [`fastener_reconciliation.md`](ATC/procurement/Component_Order/fastener_reconciliation.md) | Authoritative purchased fasteners (`115` pcs) vs CAD notes |
| [`file_inventory.md`](ATC/docs/Project_Management/file_inventory.md) | Master repository file register |
| [`remaining_files_and_evidence.md`](ATC/docs/Project_Management/remaining_files_and_evidence.md) | Present, pending-verification, and missing submission items |
| [`project_handoff_18.md`](ATC/docs/Project_Management/project_handoff_18.md) | Historical consolidated engineering handoff |
