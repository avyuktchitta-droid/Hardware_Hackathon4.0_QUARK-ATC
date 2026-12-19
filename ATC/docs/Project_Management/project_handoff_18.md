# HH4 / PS07 — Automatic Tool Changer
## Consolidated mechanical, electrical, PCB, firmware and build handoff

**Project:** PCB Cupid Hardware Hackathon 4.0 — Problem Statement 7  
**Team:** Quark — Avyukt, Tanya, Aditya and Daivik  
**Working CAD assembly:** Fusion 360 `itration-2`  
**Reference date:** 17 December 2026 source set  
**Order total supplied by team:** ₹4,901 components + ₹99 event delivery = **₹5,000**  
**Budget ceiling:** ₹5,000; **remaining budget: ₹0**

> **Final Submission Consolidation (`2026-12-19`):** Root [`README.md`](../../../README.md) is the central submission page (with the exploded CAD GIF [`cad_exploded_video.gif`](../../media/CAD/cad_exploded_video.gif), real physical prototype & team photos in [`../../media/project/`](../../media/project/), FirmGen evidence in [`../../firmgen_tasklist/`](../../firmgen_tasklist/) & [`../../firmgen_chat_export/`](../../firmgen_chat_export/), and interactive 3D twin in [`../../digital-twin/`](../../digital-twin/)). The power supply is **`12 V, 2 A`** (superseding the older `24 V` order-list entry). Active KiCad source in [`../../hardware/Electronics/`](../../hardware/Electronics/) is the **clean `25`-footprint, `70.20 × 57.75 mm` `tooltool` project** (`484,043 B` `.kicad_pcb`, `+12V` and `"Extra 12V"`), with matching-geometry 10-file Gerbers in `gerbers/` (stale `%TO.N,+24V*%` attr noted) and `pcb_step.step` (`9.66 MB`). Active firmware is **`HH4_WiFi_Console` Rev 3** (`41,414 B`, `1,037` lines). Exact purchased fastener quantities (`115` pcs, `10` line items) are recorded in [`../../procurement/Component_Order/fastener_reconciliation.md`](../../procurement/Component_Order/fastener_reconciliation.md). Soldered PCB bring-up, Rev 3 flashing/commissioning, end-to-end tool-change logs, and the **final 1–2 min live demo video** remain **PENDING**.
>
> **Purpose and status.** This is the consolidated construction and firmware handoff based on the supplied Fusion model context, current schematic/PCB screenshots, Gerber files, electronics guide, itemised purchase order, and received firmware. It distinguishes the current model from items that still need physical/electrical verification. It does not claim that the machine, PCB, or firmware has passed physical commissioning.
>
> **Source precedence used:** (1) explicit user corrections in the conversation, (2) latest detailed Fusion model context dated 17 Dec 2026 23:30 for mechanical geometry, (3) latest electronics/PCB guide and supplied revised 12 V schematic image for electrical design, (4) actual order list for purchased quantities. Conflicts are called out in Section 15 rather than silently guessed.

---

## 1. Project purpose and operating concept

Build a tabletop, four-position Automatic Tool Changer (ATC) demonstrator. A rotating magazine stores up to four lightweight dummy tools. The machine identifies the tool in each pocket, moves the requested tool to the change station, lowers a vertically guided head, captures the tool pull-stud with a servo-operated rotating keyhole latch, lifts the tool clear, and then deposits it into its original pocket or another empty pocket.

The demonstrator represents tool selection, transfer and return. The dummy tools are not powered cutting tools; machining itself is not part of the demonstration.

### 1.1 Final architecture

| Subsystem | Current implementation |
|---|---|
| Magazine | 140 mm diameter, four pockets, direct-drive rotary disc |
| Magazine motor | 28BYJ-48 geared stepper + supplied ULN2003 driver board |
| Magazine indexing | One upward-facing reflective IR sensor and four index openings in the disc |
| Logical home | Relative home: first valid opening detected during a startup scan is session pocket P1; no dedicated home marker |
| Tool identification | Three stationary lever microswitches read three-bit mechanical code disks on each holder |
| Empty-pocket detection | `000` from the same three-bit reader; no separate tool-presence IR sensor |
| Z lift | NEMA 17 (model context identifies 17HS4401) + A4988 + Scotch-yoke-style crank and slotted carriage |
| Z endpoints | Two limit switches: `Z_TOP`, `Z_BOTTOM` |
| Tool retention | MG90S rotates a 3 mm keyhole latch plate around the holder pull-stud |
| MCU | GLYPH C6 ESP32-C6 development board |
| PCB | Two-layer carrier/distribution PCB, board name `tool-new` in model/electronics documentation |
| Electrical rails in latest schematic guide | 12 V input for A4988 VMOT and MP1584 input; regulated 5 V for servo and ULN2003; 3.3 V logic; Glyph powered through USB-C |

**Sensor total: 5 limit switches + 1 IR sensor = 6.** The five limit switches are three ID bits plus two Z endpoints. The single IR sensor is for carousel index openings only. There is no separate home-marker sensor and no separate tool-presence IR sensor.

### 1.2 What the supplied animation depicts

The supplied `working.mp4` is 20.9167 seconds at 1280 × 706 and 24 fps. It depicts a transfer of T1 from pocket 1 to empty pocket 3:

1. Initial magazine: P1 contains T1, P2 contains T2, P3 is empty, and P4 contains T4.
2. The head aligns over T1 and lowers onto its pull-stud.
3. The MG90S rotates the keyhole latch plate to capture the pull-stud.
4. The NEMA 17 rotates the crank and raises the head/tool clear of the magazine.
5. The 28BYJ-48 rotates the magazine while the tool remains held above it; the empty P3 is brought to the change station.
6. The ID reader sees `000` at P3.
7. The head lowers with T1 held, the latch opens, and T1 is deposited into P3.
8. The head retracts. The resulting inventory is P1=EMPTY, P2=T2, P3=T1, P4=T4.

Tool use/machining is conceptual and not shown. Firmware should support a held/in-use state and later return to the original or another available empty pocket.

---

## 2. Coordinate system and current mechanical geometry

The latest Fusion model context states:

- Model coordinates: millimetres, Z up; base-plate top at model z=3.
- Magazine centre: `(20, 0)`.
- Tool-pocket centres: radius 55 mm about magazine centre.
- Change position under head: `(75, 0)`.
- Upright A02 front face: x=150; rails and head are in front of it (x<150).
- Fusion coordinate mapping: Fusion Y is model Z; Fusion Z is negative model Y.

### 2.1 Principal dimensions from the latest model context

| Feature | Latest model value |
|---|---:|
| Base A01 | 258 × 168 mm, 3 mm sheet |
| Upright A02 | 214 mm high, 3 mm sheet |
| Magazine disc A05 | Ø140 mm, 3 mm opaque black sheet |
| Tool pocket pitch radius | 55 mm |
| Tool sleeve OD | 14 mm |
| Tool sleeve guide holes | nominal r=7.25 mm on A08/A09; disc hole r=7.5 mm (confirm the meaning of radius in the CAD sketch) |
| Index-hole circle radius | 38 mm |
| Index-hole radius | 7 mm in model-context notation; confirm the CAD dimension is radius, not diameter |
| Tool ID disk radius / thickness | 16 mm / 3.5 mm |
| ID reader heights | approximately z=51, 64 and 77 mm |
| ID switch lever-tip radius from tool axis | 13.7 mm |
| Tool-tip bottom | z=27.5 mm |
| IR board trimmer-pot height below tool path | z=25.3 mm |
| Crank P12 radius in latest Fusion context | **39.5 mm** |
| Crank pin sleeve P13 | OD8 mm |
| A06 carriage slot | 8.4 × 64 mm |
| P15 head slot | 11 × 64 mm |
| Crank travel stop in model context | approximately −84° to +88° |
| Pull-stud latch plate | A07, 3 mm laser-cut plate |
| Head socket | radius 12.6 mm at change position `(75, 0)` |
| Latch pivot | approximately `(95, 0)` |

**Crank-radius precedence:** an earlier conversation message stated 52 mm. The later, detailed Fusion model context explicitly describes the final `itration-2` model as having a 39.5 mm crank radius and a −84°…+88° stop range. This handoff uses **39.5 mm as the current saved-model value**. Do not cut/print from an old 52 mm crank file. Recheck the live Fusion parameter and the current P12 STL before fabrication.

**Do not carry forward the old 102.4 mm stroke claim.** That value came from the superseded 52 mm / 10°–170° proposal. The latest geometry needs a CAD-measured endpoint-to-endpoint travel check: the crank-angle convention, slot length and guide geometry must be evaluated together. The model lists an 8.4 × 64 mm A06 slot, a 39.5 mm crank radius and a −84°…+88° crank sweep; verify the pin-centre path fits the slot with end clearance and that the resulting actual lift is enough to clear every tool. Do not infer the lift from the earlier 52 mm design.

---

## 3. Mechanical construction — part-by-part

### 3.1 Frame and base

| Part | Fabrication | Function / notes |
|---|---|---|
| A01 base plate, 258 × 168 | Laser cut, 3 mm | Main mounting plate; contains holes for motor spacers, IR post, ID tower, tilt pads, feet, PCB standoffs and upright/gussets. Two old holes at (160, ±46) are plugged/not cut in latest context. |
| A02 upright, 214 mm high | Laser cut, 3 mm | Vertical spine for rails, NEMA 17 and Z switches. Latest model has four 3.2 mm slots for rail-plate tabs. |
| A03/A04 gussets | Laser cut, 3 mm | Brace upright to base. |
| P25 ×2 upright brackets | 3D print | Join upright to base; two M4 fasteners per bracket. |
| P20 ×4 feet | 3D print | 8 mm feet under base; M4 nut captured from below. |
| P23 ×3 tilt pads | 3D print | Slim supports at radius 68.5 mm beneath disc rim to resist tipping while a tool is pulled. |

### 3.2 Four-pocket magazine

| Part | Fabrication / component | Function |
|---|---|---|
| 28BYJ-48 | Purchased kit | Direct-drive magazine motor; motor hangs by mounting ears from A10. |
| A10 motor plate | Laser cut, 3 mm | Mounts 28BYJ-48; sits approximately z=19.6–22.6 on four P01 spacers. |
| P01 ×4 spacers | 3D print | OD10 spacer tubes on four base holes; M4×10 fastening arrangement per CAD. |
| P03 hub | 3D print | D-bore matched to 28BYJ output shaft; flange/nose and three pegs transfer rotation to A08/A09; pegs are glued into the spider plates. Do not over-torque this printed/glued interface. |
| A08/A09 spider plates | Laser cut, 3 mm | Identical stacked plates under A05; four guide holes support the tool sleeves. |
| A05 disc | Laser cut, Ø140 × 3 mm, opaque black | Four tool pockets at radius 55 mm; four index openings at radius 38 mm and the angular pattern in the CAD. Must be opaque for reflective IR contrast. |
| P22 ×4 light caps | 3D print, black PLA | Glued over the top of the index openings to reduce ambient-light interference while leaving the underside path detectable by the sensor. Confirm they do not obstruct the hole or change the sensor response. |
| P23 ×3 tilt pads | 3D print | Support disc rim against tilt; three pads are specified in latest model context. |

The index holes are described as four openings associated with the four pocket positions, with the first at a 45° phase in the disc layout. Confirm their exact angular centres from A05 before cutting. The sensor detects an opening as reduced/no reflection. The holes must pass over the fixed sensor at the correct pickup/index position.

**Bearing note:** the actual order contains one 628ZZ bearing. The latest detailed Fusion model context describes a direct-drive hub, spider plates and three rim tilt pads; it does not clearly assign a 628ZZ bearing or define a two-bearing stack. Therefore this handoff does **not** assume two 628ZZ bearings are required. Treat the one ordered bearing as unallocated until its seat/function is confirmed in the live CAD. Do not buy another bearing merely because an older conceptual handoff listed two.

### 3.3 Tool holders and three-bit code disks

Each tool is a single printed dummy-holder part (P05-T1…T4) merging the tool tip, sleeve, seat, slim core, identification disks, top collar and pull-stud.

- T1: flat end-mill-shaped dummy tip.
- T2: drill-point-shaped dummy tip.
- T3: ball-nose-shaped dummy tip.
- T4: 90° chamfer-mill-shaped dummy tip.
- Sleeve OD: 14 mm; it slides through the disc/spider guide holes.
- Slim core radius: 6 mm; the ID reader should not touch this core.
- Code disks: radius 16 mm, thickness 3.5 mm, located at three heights approximately z=51/64/77 mm.
- The head socket centres on the holder collar; the latch captures the pull-stud.
- Keep tool tips above the IR board/trimmer clearance. Latest model places tool-tip bottoms at z=27.5 mm and the IR trimmer at z=25.3 mm. Do not lengthen the tips without moving/rechecking the IR board.

### 3.4 Mandatory tool-ID bit assignment

**User-confirmed mapping; this overrides the older T1/T3 code assignment in the Fusion context and any old animation labels.** Bit order is `SW1 SW2 SW3` = `B2 B1 B0`, where SW1/B2 is the upper switch, SW2/B1 the middle switch, and SW3/B0 the lower switch.

| SW1 upper (z≈77) | SW2 middle (z≈64) | SW3 lower (z≈51) | Code | Meaning |
|---:|---:|---:|---|---|
| 0 | 0 | 0 | `000` | Empty pocket |
| 1 | 0 | 0 | `100` | T1 |
| 0 | 1 | 0 | `010` | T2 |
| 0 | 0 | 1 | `001` | T3 |
| 0 | 1 | 1 | `011` | T4 |
| 1 | 0 | 1 | `101` | Invalid / ID fault |
| 1 | 1 | 0 | `110` | Invalid / ID fault |
| 1 | 1 | 1 | `111` | Invalid / ID fault |

**CAD/STL action required:** the latest model context currently lists T1=`001`, T2=`010`, T3=`100`, T4=`011`. That conflicts with the user-confirmed mapping above. Before printing the final tool STLs, swap the bit-disk patterns for T1 and T3 (or revise the labels so the physical code disks yield exactly the table above). T2 and T4 remain the same. Do not build firmware around the old model table.

The three D2F-L lever microswitches are stationary at z≈51/64/77. The free lever tip sits approximately 13.7 mm from the tool axis; a radius-16 code disk should actuate the lever (=1), while no disk should leave it unactuated (=0). Check the actual purchased `LIMIT SWITCH` item against the CAD's D2F-L lever geometry; the order description alone does not prove it has the same lever form, force or dimensions. Use ramped disk edges and make sure the levers do not snag during vertical tool extraction.

### 3.5 Tool-ID tower

- P09: tower base holding the lower/S0 switch; bolts to base using two M4 fasteners in slotted holes.
- P09b/P09c/P09d: stacked printed layers for the middle and upper switches; pinned/bolted using M4 nut slots.
- Switch heights: low S0/B0 around z=51; middle S1/B1 around z=64; upper S2/B2 around z=77.
- The reader sits at the fixed change station and reads the tool currently aligned there; switches are not duplicated at every carousel pocket.

### 3.6 Carousel IR index sensor

- One reflective IR module is mounted below A05, facing upward.
- It detects the four openings in the opaque disc as they pass above it.
- P10 is the printed mounting post. The model places it under the board's own Ø3 mounting hole, using a Y-foot on two existing base holes; one M3×6 self-tapper holds the board.
- The model shows the IR LEDs straight; **bend both LEDs 90° upward** so they face the disc. Verify the actual board geometry and orientation before bending; do not crack the leads or short them.
- Model context says the real board's hole is about 7 mm from the header end and centred; measure the actual board before finalising P10.
- Adjust the module's onboard trimmer for stable solid-disc vs opening detection. Determine the electrical active polarity experimentally.
- The one IR sensor is used for index detection. It does not independently verify tool presence; `000` from the three ID switches means the pocket is empty.

### 3.7 Z axis: NEMA 17 + Scotch-yoke-style crank carriage

| Part | Fabrication / component | Function |
|---|---|---|
| NEMA 17, model context identifies 17HS4401 | Purchased | Mounted behind A02; turns crank P12. Verify exact purchased motor label, phase current, coil pairs, shaft diameter and flat before machining/printing P12. |
| P12 crank | 3D print | Current Fusion radius 39.5 mm; D-bore matches measured NEMA shaft and M3 set-screw/nut slot. Stop tab limits crank to about −84°…+88°. |
| Crank pin | M4×25 + nut per model context | Travels in carriage slot; use P13 sleeve. Verify actual ordered M4×25 screw type/length and nut engagement. |
| P13 pin sleeve | 3D print, OD8 | Smooth sliding surface for the crank pin in A06 slot. |
| A06 carriage | Laser cut, 3 mm | Vertical plate; edges slide in two rail channels; carries head P15 and Z flag P17. Slot 8.4 × 64 mm in latest context. |
| A11/A12 rail plates | Laser cut, 3 mm | Backplates for two guide channels; two tabs each engage A02 slots. A12 has Z-switch-pin openings and NEMA screw-head notches. |
| A13a–A13d lip strips | Laser cut, 3 mm | Channel lips/side walls; glued and bolted to rail plates where specified. Outer strips 12 mm; inner strips 10 mm (+Y) and 5 mm (−Y) with top ear. |
| P14 ×4 rail brackets | 3D print | Join rails to upright; model uses upright bolts from behind into bracket bosses and two bolts per bracket through rail plate. |
| P17 Z flag | 3D print | Fixed to moving carriage; actuates Z_TOP and Z_BOTTOM. |
| P18a/P18b clamps | 3D print | Hold the two Z endpoint switches against A12/upright. |
| Z_TOP / Z_BOTTOM switches | Purchased, 2 of 5 | Limit the carriage travel. Switch roles must be wired consistently with firmware. |

The mechanism is Scotch-yoke style: the motor rotates a crank pin, the pin slides horizontally in the carriage's elongated slot, and the carriage is constrained by the two vertical rails. The pin's vertical component moves the carriage up/down. The NEMA motor does not directly act as a linear actuator; the crank and guide geometry define the travel.

**Z geometry must be measured from the current CAD before firmware calibration.** The latest model gives r=39.5 mm, an approximately −84°…+88° sweep, an 8.4×64 mm carriage slot and an 11×64 mm slot in the head/socket plate. Confirm the crank pin centre path against the 64 mm slot and its end clearances. Measure actual top-to-bottom carriage travel from the Fusion motion study or assembled mechanism. Set firmware `Z_TRAVEL_STEPS` from the measured travel, not from the old 52 mm proposal. Maintain physical stops outside the commanded arc; firmware must stop on the endpoint switches before the crank reaches a hard stop.

A previous conceptual 52 mm crank / 10°–170° proposal implied about 102.4 mm travel; that is **not** the current saved-model parameter and must not be used to set firmware constants. The latest context also reports one 0.03 mm crank-tip/−Y rail contact at one angle. Resolve this interference in CAD or carefully revise the relevant clearance before fabrication; do not assume sanding is harmless without checking the resulting rail strength/alignment.

#### Z-axis torque and safety gate

Do not use a generic “NEMA 17” holding-torque number as proof that the mechanism will lift. Measure:

`F_required = m_moving × g + F_guide_friction + F_acceleration`

At the worst crank angle, approximate crank torque from the actual geometry and measured load; include friction at pin/slot and guide channels. Apply at least a 1.5× design margin, then compare against the **motor's dynamic torque at the chosen step rate and actual A4988 phase-current setting**, not only its holding torque. Confirm motor model/current and A4988 carrier sense-resistor value before setting Vref. If torque or temperature is inadequate, reduce moving mass/friction/speed or revisit design before running. Do not invent a torque rating from the NEMA frame size.

The Scotch yoke can back-drive under gravity when motor power is removed. Provide a manual support/prop or other safe mechanical support while assembling, adjusting or servicing. Keep fingers clear of the crank, slot and rail pinch zones. Do not rely on powered holding torque as a safety support.

### 3.8 Head and rotating pull-stud latch

| Part | Function |
|---|---|
| P15 head | Printed moving head, approx. 29 g in model estimate; attaches to A06. Includes socket plate (3 mm), collar socket, latch cavity, 4 mm top plate, servo cradle and rear wall. |
| MG90S + single-arm horn | Servo actuator mounted in P15; rotates A07 latch plate. |
| A07 keyhole latch | 3 mm laser-cut plate, rotates around pivot near `(95,0)`; the keyhole opening aligns with the pull-stud head when open and rotates so the narrower region captures the stud neck/under-head when closed. |
| Tool collar/pull-stud | Integral to each printed dummy tool; collar locates in the head socket (radius 12.6 mm), pull-stud is captured by A07. |

Operating principle: the large part of the keyhole opening provides clearance for the mushroom-shaped pull-stud head to enter/exit. Once the holder is seated, the servo rotates the plate so a narrower retaining section moves under the wider head/around the neck, preventing the holder from dropping out during lift. On deposit, the head lowers into the pocket, the servo rotates the plate back to the release orientation, and the head rises away.

The latch plate should carry the holder load mechanically through its plate/pull-stud geometry; the servo horn should position the latch, not act as the sole tensile load path. Verify plate thickness, pull-stud neck/head dimensions, engagement overlap, pivot retention, servo linkage travel and clearance at both angles. Calibrate open/closed pulse widths to avoid servo stall at mechanical stops. The servo has no independent position-feedback output in this wiring; firmware only knows the commanded latch state. Physically test retention with dummy tools before powered cycling.

---

## 4. Startup, carousel relative-home and inventory scan

### 4.1 Why relative home is used

There is no dedicated home-marker feature. The four carousel openings are equivalent index references. At every safe startup, the controller finds the first valid index opening and declares it logical P1 for that session. Physical pocket identity does not need to persist across power cycles; the tool identity is attached to each holder and can be rediscovered by scanning.

This solves the empty-pocket ambiguity: `000` means empty, but the carousel index is detected from holes in the disc itself and remains independent of whether a tool is installed.

### 4.2 Required scan interlocks

Before scanning:

- Operator confirms the head is empty and the latch is in its safe/open condition. The system cannot automatically prove a tool is not held after an unexpected power loss.
- `Z_TOP` must be stably active; if not, home the Z axis upward in a bounded, guarded move.
- `Z_BOTTOM` must be inactive at the top; both Z switches active at once is a fault unless the switch geometry specifically allows that state (current design does not assume it does).
- Carousel is stationary before each ID sample.
- The IR sensor active polarity and index-hole detection window have been calibrated.

### 4.3 Robust one-revolution scan algorithm

1. Read Z switches and require a safe raised carriage. Inhibit magazine motion unless `Z_TOP` is active.
2. Determine whether the IR is currently over an opening. To avoid treating a partial opening as a complete index, move slowly until the sensor first sees the solid-disc state (opening cleared), then seek the next opening transition.
3. Rotate slowly in the chosen scan direction until the next valid opening is detected. Capture the leading edge, continue only enough to determine the trailing edge/active window, and estimate the opening centre. Stop/settle at the calibrated centre. This becomes logical **P1** for the current session.
4. Read the three ID switches after settling; convert electrical levels to logical pressed bits; store `100`, `010`, `001`, `011`, or `000`.
5. Move in the same direction to the next opening. Require the previous opening to clear before counting a new one. Centre the new opening, read the code, and store as P2.
6. Repeat for P3 and P4.
7. Continue to the next detected opening. It must be the first opening again, with an interval consistent with one pocket pitch. Stop at its centre and establish the known logical P1 position.
8. Validate that four index intervals are approximately equal, no pocket event was missed/doubled, and the complete loop closes within a calibrated tolerance. Build the inventory map only if checks pass.
9. If a code is `101`, `110` or `111`, a switch is unstable, an interval is implausible, or the fourth-to-first closure fails, invalidate the map and enter `FAULT`.

The first opening found is a **session-relative** logical P1. It can be any physical pocket. This is intentional. After power loss, brownout, manual carousel movement or missed-step suspicion, discard the old map and repeat the scan; do not assume the previous logical P1 still refers to the same physical pocket.

### 4.4 IR edge and pocket-centre details

The IR module is a reflective sensor, not a shaft encoder. It gives a discrete opening window as each hole passes. Use the stepper's commanded step count to determine the centre of the window, with sensor edges as the reference. Calibrate:

- active electrical level for hole vs solid disc;
- sensor-to-disc gap and optical alignment;
- opening width in motor steps;
- pocket-to-pocket pitch in motor steps;
- same-direction backlash/settling offset;
- acceptable variation between the four pitch intervals.

Always approach and centre pockets in the same direction where possible. Do not use long blocking debounce delays while the hole is moving past the sensor; sample/edge-detect fast enough to avoid missing the opening. After the magazine stops, require a stable index state and stable ID-switch readings. A single IR sensor does not provide continuous angular feedback and cannot directly measure a missed step between openings; it verifies discrete index events.

### 4.5 Inventory data model

```text
pocket[4] = {P1, P2, P3, P4}
Each entry:
    logical_index          // 0..3 for session-relative pocket
    calibrated_step_centre // motor steps from logical P1
    tool_id                 // EMPTY, T1, T2, T3, T4, INVALID

held_tool = NONE | T1 | T2 | T3 | T4 | UNKNOWN
return_pocket = NONE | P1..P4
map_valid = true/false
```

During a valid scan:

- `100` -> T1
- `010` -> T2
- `001` -> T3
- `011` -> T4
- `000` -> EMPTY
- `101`, `110`, `111` -> fault

Reject duplicate tool IDs unless the project specification explicitly permits duplicate physical holders. A code reader cannot always distinguish a missing/stuck switch from a valid code; stable repeated reads, full scan consistency and operator inspection reduce but do not eliminate this limitation.

---

## 5. Complete tool-change workflow

### 5.1 PICK(Tx)

Preconditions: `map_valid`, head empty, `Z_TOP` active, carousel index centred at selected pocket, ID reader equals requested Tx, latch can be commanded OPEN.

1. Find exactly one pocket mapped to requested Tx. If none or duplicates, reject request.
2. Move magazine to that pocket using calibrated index counts and verify the IR index window. Keep the head at Z_TOP throughout magazine motion.
3. Stop and settle. Read the three-bit code again; require the requested Tx.
4. Command latch OPEN. Wait the calibrated servo settle time.
5. Lower Z at a safe speed until `Z_BOTTOM` activates within the calibrated step-count/time window. Require `Z_TOP` to release during descent.
6. With the pull-stud seated in the head's receiving geometry, command latch CLOSED. Wait for servo movement to finish. There is no latch feedback input; do not claim electronic confirmation of closure.
7. Raise Z until `Z_TOP` activates within the expected travel window. Require `Z_BOTTOM` to release during ascent.
8. Read the ID reader at the same pocket; it should now be `000` because the holder has been lifted clear. Update that pocket to EMPTY and set `held_tool=Tx`, `return_pocket=original pocket`.
9. Keep the tool in the head in a logical `HELD/IN_USE` state. Actual machining is outside this demonstrator.

If the pocket still reads Tx after raising, the holder may not have been extracted; stop and inspect. If the reader becomes `000`, this confirms the holder is no longer actuating the pocket reader, **not** that the latch has securely captured it. Physical latch retention testing is required.

### 5.2 STORE / RETURN

Destination may be the original `return_pocket` or any known EMPTY pocket. Never choose a pocket not confirmed empty by a stable `000` read.

1. Require `held_tool` known, `Z_TOP` active and latch CLOSED/holding by operator-calibrated state.
2. Select destination: original pocket if returning to source; otherwise choose a verified EMPTY pocket.
3. Rotate magazine to destination while tool is raised; verify index event and read `000` again.
4. Command latch CLOSED (retain tool while moving to destination); lower Z until `Z_BOTTOM` is reached, with expected transition from Z_TOP.
5. Once the holder sleeve is supported/aligned in the magazine guides, command latch OPEN to release pull-stud.
6. Raise Z to Z_TOP. Read the three-bit code at destination; require the expected code for `held_tool`.
7. Update inventory map, clear `held_tool`, and clear or update `return_pocket`.

### 5.3 CHANGE(Tx)

If the requested tool is already held, do nothing. If another tool is held, first return/store it safely, then run PICK(Tx). Do not rotate the magazine while Z_TOP is not confirmed.

### 5.4 Failure cases and safe behaviour

- Unknown held-tool state after reset/power loss: stop, require operator visual inspection; do not home/rotate blindly.
- Z_TOP missing during magazine command: inhibit carousel and fault.
- Z_BOTTOM not reached before travel/time limit: stop step pulses, disable/hold as mechanically safe, fault; do not push through a hard stop.
- Both Z endpoints active unexpectedly: fault.
- Invalid ID code or unstable switch readings: do not pick/store.
- Duplicate tool codes during scan: fault.
- Missing IR edge, excessive hole width, unequal pocket pitch or failed loop closure: invalidate map and fault.
- Pocket not empty at destination: do not lower/release.
- Tool not absent after pickup: suspect failed extraction; stop.
- Expected tool code not restored after storage: suspect mis-seating or latch release failure; stop.
- Servo commanded state is not measured feedback. Never infer successful retention from PWM command alone.
- Stepper pulse counts are open-loop; the index IR gives discrete position reference and Z switches give endpoints, not continuous feedback.

---

## 6. Laser cutting and 3D printing

### 6.1 Latest fabrication file register

| File | Contents / status |
|---|---|
| `ATC_laser_cutting_merged.dxf` | **CURRENT.** Consolidated 3 mm laser-cutting drawing merging original Sheets 1 and 2 (`A01`–`A07` and `A08`–`A13a–d`, 16 parts; `CUT`-layer extent `566.80 × 321.84 mm`). Earlier `ATC_laser_sheet1_3mm.dxf` and `ATC_laser_sheet2_3mm.dxf` are superseded historical names; no second DXF is required. |
| `ATC_STL_files_v5.zip` | *(Superseded)* 36 STL files (copies already split) plus README. Replaced by Revision 2 two-plate STL set (`ATC_revised_print_01_mechanical_parts.stl`, `ATC_revised_print_02_head_and_tools.stl`); Revision 1 (`PART-1-HH.stl`–`PART-4-HH.stl`) was **REJECTED**. |
| `CUT` layer | Cut geometry only (`ENTITIES`: 208 lines, 109 circles, 55 arcs). |
| `LABELS_DO_NOT_CUT` layer | Legacy `BLOCKS` section retains an unreferenced Sheet 2 label block; not in active cut entities. |

> **DXF & STL Revision Note:** The single consolidated DXF (`ATC_laser_cutting_merged.dxf`) is the authoritative current laser-cutting source containing all 16 parts (`A01`–`A13a–d`); no second DXF is missing. For 3D printing, Revision 2 (`ATC_revised_print_01_mechanical_parts.stl` and `ATC_revised_print_02_head_and_tools.stl`) is the current STL set; consolidating onto two print plates does not change the mechanical assembly architecture. Physical cutting, printing, and assembly remain unverified.

### 6.2 Material and print recommendations

- Laser-cut structural plates: 3 mm sheet as specified by the model context.
- A05 magazine disc: opaque black acrylic, 3 mm; if main sheet stock is not black, cut A05 separately.
- Printed parts: model-context starting settings are PLA, 0.2 mm layer height, 2 walls and 15% infill; lay parts flat in the supplied assembly orientation.
- P22 light caps: black PLA.
- Early model-context shape estimate (SUPERSEDED): about 100 g (₹1,200) or 138 g (₹1,660). Current Revision 2 3D-printing specification is **164.94 g / ₹1,910.49** (`79.54 g / ₹921.31` for `ATC_revised_print_01_mechanical_parts.stl` + `85.40 g / ₹989.18` for `ATC_revised_print_02_head_and_tools.stl`), separate from the ₹5,000 component order. See [`../../procurement/Manufacturing_Costs/manufacturing_costs.md`](../../procurement/Manufacturing_Costs/manufacturing_costs.md).
- Mechanically loaded parts (P12 crank, P03 hub, P13 sleeve, P14 brackets, P15 head, P20 feet, P25 upright brackets and tool pull-studs) require inspection and load testing. Do not assume the general 2-wall/15% setting is strong enough merely because it appears in the model-context print note.

### 6.3 Fabrication checks before release

1. Confirm `itration-2` is the source used to export all current DXFs/STLs.
2. Update T1/T3 code-disk geometry to the user-approved code mapping in Section 3.4 before printing.
3. Confirm crank P12 radius 39.5 mm and current stop angles in the live Fusion model; remove stale 52 mm geometry.
4. Resolve the 0.03 mm crank-tip/−Y rail interference reported in the model context.
5. Verify P13 pin sleeve, A06 slot and P15 slot dimensions and travel envelope; confirm real Z stroke is enough to clear the tallest tool.
6. Check the IR board/trimmer clearance below the tool tips.
7. Confirm A05 opacity and index opening geometry.
8. Print small fit coupons for motor D-bore, bearing/shaft seats if any, tool sleeve guides, rail channels, latch pivot and servo horn interface before full production.
9. Confirm fastener heads/nuts do not protrude into any moving path.

---

## 7. Electronics and power architecture

### 7.1 Latest schematic architecture

The supplied updated schematic/guide specifies **12 V input**, despite the purchased order listing a 24 V adapter. The latest supplied schematic image labels J1, the A4988 VMOT rail and J12 as `+12V`; this is the intended electrical configuration used here.

```text
12 V DC adapter
   ├── A4988 VMOT (NEMA 17 motor supply)
   └── MP1584 input (adjusted to 5.0 V)
          ├── ULN2003 + 28BYJ-48 motor module
          └── MG90S servo

Glyph ESP32-C6: powered separately through USB-C
Glyph 3.3 V: logic pull-ups, A4988 VDD, and IR module only if module supports 3.3 V
All signal/power grounds: common reference
```

**Critical purchase mismatch:** the current order includes a **24 V, 2 A adapter**, while the revised schematic/guide specifies **12 V**. Do not connect the ordered 24 V adapter to the 12 V-design PCB without an explicit electrical redesign and verification. Although the MP1584 IC is commonly specified up to 28 V, the complete buck module's capacitors and other components may have lower ratings and 24 V leaves little transient margin. Obtain a suitable 12 V supply from the lab/another approved source or revise and verify the power design before powering the PCB. The current order list does not include a 12 V adapter.

### 7.2 Rails and modules

| Rail | Source | Loads |
|---|---|---|
| +12 V | External adapter at J1 | A4988 VMOT and MP1584 input; J12 extra 12 V output (leave unused unless needed and rated) |
| +5 V | MP1584 output, set and measured to 5.0 V | ULN2003 module and MG90S servo |
| +3.3 V | Glyph onboard regulator | A4988 logic VDD/MS pins, five switch pull-ups, IR logic if module supports 3.3 V |
| GND | Shared common ground | MCU reference and all driver/sensor returns |
| USB 5 V | USB-C cable | Glyph C6 board power in supplied schematic |

The 12 V input, buck output, A4988, ULN2003, servo and sensors share signal reference ground with the USB-powered Glyph. The PCB does **not** feed the MP1584 5 V output into the Glyph USB/5 V header in the supplied schematic. Do not back-feed the Glyph through the 5 V rail while USB is connected. Never apply 12 V/24 V to a 5 V/3.3 V pin or GPIO.

The MP1584 module's input range, module capacitor ratings, thermal performance and output current must be verified from the exact module. Set 5.0 V before connecting the servo/ULN2003. Measure rail droop and temperature with both motors/servo operating. The adapter's input current rating alone does not prove the buck can supply the required 5 V peak current.

### 7.3 Board and Gerber details

The supplied Gerber archive contains a two-layer board set:

- top and bottom copper;
- top and bottom solder mask;
- top and bottom silkscreen;
- edge-cuts layer;
- plated and non-plated drill files;
- Gerber job file.

The electronics guide reports nominal PCB size 70.25 × 116.135 mm and 1.6 mm thickness. Treat this as the documented target; confirm the actual Gerber Edge.Cuts and drill output at the PCB fabricator before manufacture. The screenshots/Gerbers alone do not prove trace-width current capacity, ERC/DRC status, connector pad orientation or physical module fit.

The PCB is a **carrier/distribution board**: it hosts/connects the Glyph C6, MP1584 module, A4988 carrier and connectors. ULN2003 is an external module connected by J9. It is not a custom bare-chip implementation of the MCU, buck or motor drivers.

### 7.4 Power protection and sequencing

The supplied schematic does not visibly establish a fuse, reverse-polarity protection or a physical master disconnect. Provide an appropriately rated external fuse and DC disconnect or revise the PCB. Confirm adapter polarity and DC jack centre/sleeve with a multimeter. Do not use the extra J12 12 V output unless the load, connector, trace, polarity and current rating have been checked.

The Glyph is USB powered while the motor rail is externally powered. Plan safe power-up/down order and verify the A4988 is disabled while the MCU is unpowered. The EN pull-up to 3.3 V is not by itself a complete protection against back-powering through GPIO signals when one supply is absent. The Z axis can back-drive under gravity if motor power is removed; support the carriage mechanically during setup/service.

---

## 8. Electronics: MCU GPIO and connector mapping

### 8.1 GPIO map from the supplied electronics guide

GPIO numbers below are the GPIO values to use in firmware. Board silkscreen aliases and physical header numbering are listed for reference; physically verify the exact Glyph C6 revision and PCB footprint before soldering/inserting.

| Function | Net / board alias | GPIO | Physical pin in supplied guide |
|---|---|---:|---:|
| ULN2003 IN1 | D18 | 18 | 20 |
| ULN2003 IN2 | D19 | 19 | 21 |
| ULN2003 IN3 | D20 | 20 | 22 |
| ULN2003 IN4 | SCK | 21 | 23 |
| A4988 STEP | MO/MOSI | 22 | 24 |
| A4988 DIR | MI/MISO | 23 | 25 |
| A4988 EN (active low) | D7 | 7 | 8 |
| MG90S PWM | D6 | 6 | 7 |
| ID bit SW1 / B2 / upper | A3 / Limit1 | 3 | 3 |
| ID bit SW2 / B1 / middle | A2 / Limit2 | 2 | 4 |
| ID bit SW3 / B0 / lower | A1 / Limit3 | 1 | 5 |
| Z endpoint 1 | A0 / Limit4 | 0 | 6 |
| Z endpoint 2 | D14 / Limit5 | 14 | 18 |
| Carousel IR index | SDA / Data_IR | 4 | 2 |

**Role assignment in this handoff:** Limit1=ID upper/MSB, Limit2=ID middle, Limit3=ID lower/LSB, Limit4=Z_TOP, Limit5=Z_BOTTOM. If physical harness labels differ, correct firmware constants/wire labels together before use.

Additional expansion pins are Ex1=GPIO9/D9, Ex2=GPIO15/D15, Ex3=GPIO5/SCL, Ex4=GPIO8/D8. Do not use these casually: GPIO8/GPIO9 are boot-strapping/boot-mode-sensitive on ESP32-C6 and the board guide flags these expansion pins for startup compatibility review. They are not needed by the current design.

The electronics guide flags GPIO4 startup/strapping behaviour, GPIO14's possible onboard-LED connection, and GPIO0's possible battery-measurement configuration. Confirm actual board revision and test these input levels at boot. GPIO aliases SDA/SCL/SCK/MOSI/MISO refer to the same GPIOs; do not assume the corresponding default I²C/SPI buses remain available when those pins are used for IR/motor control.

### 8.2 Connector-by-connector netlist

#### J1 — DC input

| Pin | Net |
|---:|---|
| 1 | +12 V |
| 2 | GND |

Connect the panel DC jack only after verifying its pinout and the adapter polarity with a multimeter.

#### J2 — IR module

| Pin | Net |
|---:|---|
| 1 | Data_IR → GPIO4 |
| 2 | GND |
| 3 | +3.3 V |

Verify the actual IR module's supply range, output topology, pin order, output voltage, detection distance, hole/solid polarity and startup state. Test at 3.3 V if supported. If the module needs 5 V, its output must be made ESP32-safe with a correctly calculated interface; do not feed a 5 V signal directly into GPIO4. Do not build the divider option until the actual module output topology is known.

#### J5–J7 and J13 — five-switch harness (Limit1–Limit5)

| Connector | Signal / GPIO | Other pin |
|---|---|---|
| J5 | Limit1 / GPIO3 | GND |
| J6 | Limit2 / GPIO2 | GND |
| J7 | Limit3 / GPIO1 | GND |
| J8 | Limit4 / GPIO0 | GND |
| J13 | Limit5 / GPIO14 | GND |

Each input has a 10 kΩ pull-up to 3.3 V. The intended switch wiring is NO to signal and COM to GND; NC remains unused. With this circuit, open/unpressed reads HIGH; pressed reads LOW. Firmware converts LOW into logical pressed=1. Debounce all five inputs. A broken/unplugged wire reads like an unpressed switch, so the circuit alone does not detect open-wire faults.

Physical switch assignments: Limit1=upper ID bit, Limit2=middle ID bit, Limit3=lower ID bit, Limit4=Z_TOP, Limit5=Z_BOTTOM. Verify the real purchased switches have compatible lever geometry and normally-open contacts.

#### J9 — ULN2003 harness

| Pin | Net / external connection |
|---:|---|
| 1 | +5 V |
| 2 | IN1 ← GPIO18 |
| 3 | IN2 ← GPIO19 |
| 4 | IN3 ← GPIO20 |
| 5 | IN4 ← GPIO21 |
| 6 | GND |

The 28BYJ-48 plugs into the supplied ULN2003 board. Confirm the physical ULN2003 board's connector order and 5 V motor version. MCU pins are logic/control only; motor coil current is supplied by the 5 V rail through ULN2003.

#### J10 — MG90S latch servo

| Pin | Net |
|---:|---|
| 1 | PWM ← GPIO6 |
| 2 | +5 V |
| 3 | GND |

Verify actual servo wire order against numbered pads before insertion. Use the 5 V buck rail. Confirm the C6 3.3 V PWM level is accepted by the actual servo. Calibrate pulse widths/angles without forcing the latch into mechanical stops.

#### J11 — NEMA 17 coils

| J11 pin | Net |
|---:|---|
| 1 | 2B |
| 2 | 2A |
| 3 | 1A |
| 4 | 1B |

With all power removed, use a multimeter to identify the two coil pairs. Connect one coil pair to 1A/1B and the other to 2A/2B. If rotation direction is wrong, change DIR logic or swap a coil pair only while unpowered. Never connect/disconnect the motor while A4988 is powered.

#### J4 — A4988 module socket

The electronics guide's intended carrier connections are:

| J4 pin | A4988 signal | Connection |
|---:|---|---|
| 1 | EN | GPIO7, active LOW; 10 kΩ pull-up to 3.3 V |
| 2 | MS1 | 3.3 V |
| 3 | MS2 | 3.3 V |
| 4 | MS3 | GND |
| 5 | RESET | 3.3 V |
| 6 | SLEEP | 3.3 V |
| 7 | STEP | GPIO22 |
| 8 | DIR | GPIO23 |
| 9 | Logic GND | GND |
| 10 | VDD | 3.3 V |
| 11 | 1B | J11 pin 4 |
| 12 | 1A | J11 pin 3 |
| 13 | 2A | J11 pin 2 |
| 14 | 2B | J11 pin 1 |
| 15 | Motor GND | GND |
| 16 | VMOT | +12 V |

MS1=HIGH, MS2=HIGH, MS3=LOW selects 1/8 microstepping on a standard A4988. Verify physical module pad numbering, orientation and socket mapping before applying power; screenshots cannot prove the carrier is inserted correctly. Use the actual A4988 carrier's sense-resistor value and current-limit formula before adjusting Vref. The guide references `I_limit = Vref / (8 × Rsense)` for a compatible standard carrier; verify the clone/module design first. Start low and measure heating/motion.

#### C3 — A4988 motor supply capacitor

One 220 µF, 50 V electrolytic is shown across VMOT and motor GND, close to the A4988 carrier. Positive to +12 V, negative to GND. Verify polarity and physical placement. This reduces supply transients; it does not replace correct power layout or protection.

#### J12 — extra supply output

| Pin | Net |
|---:|---|
| 1 | +12 V |
| 2 | GND |

Leave unused unless a defined load is approved and connector/trace/wire ratings are checked. The older screenshot label “Extra 24V” is superseded by the latest 12 V schematic/guide; update all old silkscreen/net labels.

#### J3 — expansion

Ex1=GPIO9, Ex2=GPIO15, Ex3=GPIO5, Ex4=GPIO8. The header does not provide a dedicated power/ground pair and several pins have boot-state constraints. Leave unused for this project.

---

## 9. Firmware development specification & received implementation

> **Received Firmware Reconciliation:** Four firmware families (plus superseded `HH4_WiFi_Console_v1` in `Archive/`) are present in [`../../firmware/FIRMWARE/`](../../firmware/FIRMWARE/) and audited in [`../../firmware/docs/firmware_revision_audit.md`](../../firmware/docs/firmware_revision_audit.md):
> - **Wired Bench Reference (`Arduino/HH4_GlyphC6`):** [`HH4_GlyphC6.ino`](../../firmware/FIRMWARE/Arduino/HH4_GlyphC6/HH4_GlyphC6.ino) (Arduino-ESP32 3.x, USB Serial `115200`, `743` lines; `irActive = -1` forces explicit `SET IR`; flashed to `COM7`).
> - **Arduino Wi-Fi Console (`Rev 2`, Schematic-Aligned):** [`HH4_GlyphC6_wifi.ino`](../../firmware/FIRMWARE/Arduino/HH4_WiFi_Console/HH4_GlyphC6_wifi/HH4_GlyphC6_wifi.ino) (`911` lines; adds HTTP `:80`, WebSocket `:81`, mDNS `hh4.local`, `index_html.h`, explicit `tooltool` `J2/J4/J5–J10/J13` net annotations, `Z_MICROSTEP_DIVISOR = 8`, and `DEFAULT_INDEX_ACTIVE_LEVEL = HIGH`; RAM calibration still lost on reboot).
> - **ESP-IDF Port (`hh4_tool_changer`):** Layered 4-task FreeRTOS + `GPTimer` ISR + `10 Hz` `hh4.v1` JSON telemetry (`UART_NUM_0` on `GPIO 16/17` — note `GPIO 16/17` are NC on the `tooltool` PCB; `STATUS` response unverified on `COM7`).
> - **ESP-IDF Wireless (`hh4_wireless`, WIP):** Adds WPA2 SoftAP and `control_owner.c`, without an HTTP/WebSocket server yet.
> - **Complete Audit:** See [`../../firmware/docs/FIRMWARE_TECHNICAL_ANALYSIS_FOR_CHATGPT.md`](../../firmware/docs/FIRMWARE_TECHNICAL_ANALYSIS_FOR_CHATGPT.md) and [`../../firmware/verification/verification_status.md`](../../firmware/verification/verification_status.md).

### 9.1 Firmware platform and design principles

Use Arduino-ESP32 or ESP-IDF for ESP32-C6. Firmware should be a deterministic state machine with non-blocking or bounded motion primitives. FreeRTOS tasks are optional; a single cooperative state machine is adequate for this demonstrator if step pulses and sensor sampling remain responsive.

No Wi-Fi/Zigbee functionality is required for the basic demonstration. Use USB serial for commands and diagnostics, but the cable must support data (not power-only). The Glyph is powered through USB-C in the supplied schematic.

Separate code into:

```text
hardware_pins.h       // GPIO and active-level mapping
config.h              // calibrated steps, speeds, limits, servo pulses
inputs.cpp             // debouncing, ID bits, IR event detection
carousel.cpp           // 28BYJ/ULN2003 step sequence, indexing, scan
z_axis.cpp              // A4988 STEP/DIR/EN, endpoint limits, homing
latch.cpp               // MG90S PWM, OPEN/CLOSED calibrated commands
inventory.cpp           // four logical pockets, duplicate/empty checks
state_machine.cpp       // INIT, SCAN, PICK, STORE, CHANGE, FAULT
serial_console.cpp      // command parser and logging
main.cpp                // boot and state-machine scheduler
```

### 9.2 Firmware pin constants

```c
// Magazine motor / ULN2003
constexpr int PIN_MAG_IN1 = 18;
constexpr int PIN_MAG_IN2 = 19;
constexpr int PIN_MAG_IN3 = 20;
constexpr int PIN_MAG_IN4 = 21;

// Z motor / A4988
constexpr int PIN_Z_STEP = 22;
constexpr int PIN_Z_DIR  = 23;
constexpr int PIN_Z_EN   = 7;    // active LOW

// Latch servo
constexpr int PIN_LATCH_PWM = 6;

// Tool ID, most significant to least significant
constexpr int PIN_ID_SW1 = 3;    // upper switch, bit 2
constexpr int PIN_ID_SW2 = 2;    // middle switch, bit 1
constexpr int PIN_ID_SW3 = 1;    // lower switch, bit 0

// Z endpoints
constexpr int PIN_Z_TOP    = 0;
constexpr int PIN_Z_BOTTOM = 14;

// Carousel index
constexpr int PIN_INDEX_IR = 4;
```

Verify board-specific GPIO availability/boot behaviour before assigning firmware. `GPIO0`, `GPIO4` and `GPIO14` require the checks stated in Section 8.1. Do not use J3 expansion pins to work around pin conflicts without a hardware boot-state review.

### 9.3 Input logic and ID decoder

Switch circuit: external 10 kΩ pull-up to 3.3 V; switch NO contact to signal and COM to GND. Therefore:

- electrical HIGH = switch open = logical bit 0;
- electrical LOW = switch pressed = logical bit 1.

```c
bool sw1 = (digitalRead(PIN_ID_SW1) == LOW); // B2 / upper
bool sw2 = (digitalRead(PIN_ID_SW2) == LOW); // B1 / middle
bool sw3 = (digitalRead(PIN_ID_SW3) == LOW); // B0 / lower
uint8_t code = (sw1 << 2) | (sw2 << 1) | sw3;

switch (code) {
  case 0b000: return EMPTY;
  case 0b100: return T1;
  case 0b010: return T2;
  case 0b001: return T3;
  case 0b011: return T4;
  default:    return ID_FAULT; // 101, 110, 111
}
```

Debounce after carousel settles: sample multiple times over a calibrated window and require stable agreement. Do not perform slow blocking debounce while the IR opening is passing the sensor. Check switch state while rotating only if the mechanical reader is designed for continuous contact; the intended read point is a centred, stationary pocket.

### 9.4 IR index input

The IR module is a reflective sensor that detects an opening passing underneath the opaque disc. Its output polarity is not assumed. During commissioning, record the electrical state over solid disc and over an opening. Define `INDEX_ACTIVE_LEVEL` from measurement. Calibrate sensor gap, trimmer, hole width and speed.

The control logic must detect a **new opening event**, not repeatedly interpret a sustained active level as several pockets:

```text
seek next index:
    if currently in an opening:
        move slowly until opening clears (inactive)
    move in scan direction until opening becomes active
    record leading-edge step count
    continue only enough to detect the trailing edge
    derive opening centre from measured active-window width
    move/settle to calibrated centre using same-direction approach
    require stable index state
```

Calibrate actual 28BYJ step count per revolution and pocket pitch from hardware. Do not hardcode a nominal “4096 steps/revolution” as fact; gear trains and half/full-step sequences vary. Record steps between the four openings and the fourth-to-first closure. Use slow acceleration/deceleration and do not stall against mechanical end stops.

### 9.5 Motion control primitives

**28BYJ-48:** use the ULN2003 module and a step sequence verified against the actual motor/board wire order. Start at low speed with an acceleration ramp. Keep the motor energised while holding an index if required; check temperature. This is open-loop between index holes. The IR sensor provides discrete pocket reference, not continuous shaft feedback.

**A4988/NEMA 17:** issue STEP pulses with appropriate high/low pulse width and DIR setup time; use the selected 1/8 microstep configuration only if physical MS pins match the schematic. A4988 EN is active LOW. Keep it disabled at boot, then enable only for a planned motion. Current-limit setting must be based on actual motor phase current and the actual carrier sense resistor. Do not use the NEMA holding-torque label as dynamic torque proof.

**Z homing:** the two Z switches mark the top and bottom endpoints. With the tool/head state confirmed safe, move slowly toward Z_TOP within a bounded maximum step/time count. Stop immediately on stable Z_TOP. Use Z_BOTTOM only as the lower endpoint and interlock. Because the motor is a stepper, position between endpoints is estimated by commanded steps, not continuously measured. On a missing expected transition, stop and fault.

**Servo latch:** use hardware-timed PWM (servo-compatible pulse period, typically around 50 Hz after confirming the MG90S). Store calibrated `LATCH_OPEN_US` and `LATCH_CLOSED_US`; do not assume generic angles. Begin with small movements and adjust the linkage. Never command through a mechanical stop or hold the servo stalled.

### 9.6 State machine

Suggested states:

```text
BOOT_SAFE
OPERATOR_CHECK
Z_HOMING
CAROUSEL_CLEARING
CAROUSEL_FIND_FIRST_INDEX
CAROUSEL_SCAN_P1
CAROUSEL_SCAN_P2
CAROUSEL_SCAN_P3
CAROUSEL_SCAN_P4
CAROUSEL_VERIFY_LOOP
READY
MOVE_TO_TOOL
LOWER_TO_TOOL
LATCH_CLOSE
RAISE_TOOL
HELD_IN_USE
MOVE_TO_DESTINATION
LOWER_TO_DESTINATION
LATCH_OPEN
RAISE_EMPTY
VERIFY_DESTINATION
FAULT
```

### 9.7 Initialisation / inventory scan pseudocode

```text
BOOT:
    disable A4988; stop magazine pulses
    held_tool = UNKNOWN
    map_valid = false
    require operator confirmation: head empty, no tool held, latch safe
    read Z_TOP and Z_BOTTOM; reject impossible combination
    if Z_TOP not active:
        seek Z_TOP slowly with maximum-step and timeout guard
    require Z_TOP stable and Z_BOTTOM inactive

    clear/normalise IR state:
        if IR currently indicates opening, rotate until solid-disc state
    find next opening leading edge
    centre first opening
    logical pocket = P1
    read stable three-bit code; map to EMPTY/T1/T2/T3/T4 or fault

    for logical pocket P2, P3, P4:
        move in same direction
        require previous opening to clear
        find next opening and centre it
        check step interval against calibrated pocket pitch
        read stable ID code and store

    continue to next opening (closure check):
        must be logical P1 after one complete revolution
        check total steps and pitch consistency
        centre P1

    check duplicate IDs and invalid codes
    if all checks pass:
        map_valid = true
        state = READY
    else:
        map_valid = false
        state = FAULT
```

At startup the logical P1 is simply the first complete, centred opening discovered. It is not a fixed physical pocket number and is not saved across power cycles. On reset, brownout, manual movement or a missed index, discard the map and rescan only after confirming the held-tool state physically.

### 9.8 PICK / STORE / CHANGE pseudocode

```text
PICK(Tx):
    require READY, map_valid, held_tool == NONE, Z_TOP active
    find exactly one pocket whose inventory code is Tx
    move carousel to that pocket; require a fresh IR index event
    require stable ID == Tx
    command latch OPEN and wait calibrated settle
    lower Z until Z_BOTTOM active, bounded by z_max_steps/time
    require Z_TOP released during descent
    command latch CLOSED; wait servo settle
    raise Z until Z_TOP active, bounded by z_max_steps/time
    require Z_BOTTOM released during ascent
    read pocket again; require ID == EMPTY
    update pocket = EMPTY
    held_tool = Tx
    return_pocket = source pocket
    state = HELD_IN_USE

STORE(destination):
    require held_tool known, Z_TOP active, map_valid
    destination must be return_pocket or a pocket verified EMPTY
    rotate magazine to destination while head is fully raised
    require index event and stable destination ID == EMPTY
    lower Z until Z_BOTTOM active
    command latch OPEN; wait settle
    raise Z until Z_TOP active
    read ID at destination; require code == code_for(held_tool)
    update inventory; held_tool = NONE; clear return_pocket
    state = READY

RETURN:
    STORE(return_pocket)

CHANGE(Tx):
    if held_tool != NONE:
        STORE(return_pocket or selected verified empty pocket)
    PICK(Tx)
```

The actual tool-use duration is outside this demonstrator. `HELD_IN_USE` represents a tool being retained by the head between pickup and return.

### 9.9 Fault handling

- Never rotate the magazine unless Z_TOP is stable.
- Never lower unless carousel index and selected ID are stable.
- Never open latch unless the tool is supported by its pocket/head as appropriate.
- Never assume servo commanded angle means latch actually moved.
- Never assume tool disappearance from the pocket proves positive retention.
- If ID is invalid/unstable, do not pick or store.
- If carousel index misses or pitch/loop check fails, invalidate inventory.
- If Z endpoint does not change within calibrated movement bounds, stop and fault.
- If destination is not empty, do not lower/release.
- After any unexpected reset, treat `held_tool` as UNKNOWN and require operator inspection.
- `STOP` is a software stop, not a safety-rated emergency stop. Provide a physical power disconnect.

### 9.10 Serial command interface

Suggested commands for bench/demo control:

| Command | Function |
|---|---|
| `INIT` | Operator-confirmed safe homing and inventory scan |
| `SCAN` | Re-scan only when head empty and Z_TOP safe |
| `LIST` | Print P1–P4 inventory, index offsets and map-valid status |
| `PICK T1`…`PICK T4` | Retrieve selected tool |
| `RETURN` | Return held tool to original pocket |
| `STORE P1`…`STORE P4` | Deposit held tool into a verified empty pocket |
| `CHANGE T1`…`CHANGE T4` | Store held tool then pick requested tool |
| `STATUS` | Print state, switch inputs, IR state, counts and held-tool state |
| `STOP` | Stop commanded motion and enter safe fault/hold handling |

Log timestamps, state changes, commanded step counts, index intervals, raw and decoded ID bits, Z switch transitions, servo command state and fault cause.

---

## 10. PCB layout review and fabrication checklist

The Gerber archive supplied as `hehehegerbers.zip` contains a two-layer Gerber set, solder masks, silkscreens, edge-cuts, PTH and NPTH drill files, and a Gerber job file. The electronics guide records 70.25 × 116.135 mm and 1.6 mm board thickness. The screenshot shows the Glyph carrier footprint, MP1584 region, A4988 module socket, connectors, SMD pull-ups and routed copper.

Before ordering/using the board:

1. Open the real KiCad `.kicad_sch` and `.kicad_pcb` sources; the Gerber archive/screenshot does not contain the editable schematic/PCB project or full netlist.
2. Run ERC and PCB DRC; resolve all critical errors; refill copper zones; confirm 12 V, 5 V, 3.3 V and GND nets.
3. Verify the Glyph C6, MP1584 and A4988 footprints 1:1 against the exact physical modules, pin orientation and pad numbering.
4. Check J4 carrier orientation/pin numbering. A reversed or offset carrier can connect supply voltage to logic/outputs.
5. Confirm connector pin 1, wire polarity, keyed orientation, motor coil order and servo connector order.
6. Check trace widths, vias, copper thickness, clearances and connector ratings for measured currents, especially 12 V/VMOT and 5 V servo/ULN2003 paths.
7. Check the A4988 VMOT capacitor position and polarity; fit C3 near the module.
8. Ensure screw heads/standoffs cannot short exposed copper. Confirm board mounting hole and USB connector access.
9. Ensure there is clearance for MP1584 trimmer, A4988 heatsink/current-limit potentiometer, connectors and cable bend radius.
10. Correct any old `+24V`/“Extra 24V” text or net labels to `+12V` in the actual PCB/silkscreen; the latest supplied schematic image and guide use 12 V.
11. Confirm the 3.3 V supply and GPIO voltage at J2; add a suitable level interface if the actual IR module output exceeds 3.3 V.
12. Confirm fusing, reverse-polarity protection and physical disconnect are provided on-board or externally; they are not visibly established in the screenshots.

The screenshots alone cannot prove ERC/DRC passed, copper current capacity is sufficient, connector pin numbers match the modules, or the PCB physically fits every part.

---

## 11. Assembly sequence

1. **Base and upright:** fit P20 feet; mount A02 upright to A01 with A03/A04 gussets and P25 brackets.
2. **Rail channels:** assemble A13 lip strips to A11/A12 rail plates using the designed combination of fasteners and compatible adhesive. Insert rail tabs into A02 slots; install P14 brackets. Check channel parallelism and carriage sliding friction before attaching motor.
3. **Z endpoints:** install P18a/P18b and Z_TOP/Z_BOTTOM switches; confirm P17 flag triggers each switch at the intended ends without overtravel.
4. **NEMA/crank:** mount NEMA 17 behind A02; fit P12 to measured motor shaft and secure its set screw; install M4 crank pin and P13 sleeve. Check full crank sweep and slot clearance by hand with power disconnected.
5. **Carriage/head:** slide A06 into rails; fit P15 head, servo cradle, MG90S, A07 latch and P17 flag. Confirm keyhole opening/closing orientation and clear pull-stud capture.
6. **Magazine motor:** install four P01 spacers, A10 motor plate and 28BYJ-48; fit P03 D-bore hub to motor shaft; align/glue three hub pegs into A08/A09 spider plates per CAD.
7. **Disc and supports:** mount A05 disc and nuts using suitable fasteners from the purchased stock (verify fit during assembly); fit P22 caps and three P23 tilt pads. Confirm disc runs flat without rubbing or excessive tilt.
8. **Sensors:** install P09 ID tower and three switches at the three code-disk heights. Install P10 IR post and module; orient/bend LEDs as specified and align to index-hole track.
9. **Tools:** install four P05 holders, check sleeve sliding fit and ensure code disks match the corrected T1–T4 mapping.
10. **Electronics:** mount `tool-new` PCB on two 8 mm M3 standoffs; fit modules only after checking footprint orientation; route wires clear of moving carriage, crank and disc.
11. **Hand-cycle:** with all power disconnected, move the crank through its permitted travel and rotate the magazine through a full revolution. Check collisions, reader contact, latch travel and wiring strain.

---

## 12. Procurement and ordered-component reconciliation

### 12.1 Order as supplied by the team

The following list is transcribed from the actual order pasted in the conversation. The sum of the 33 displayed line totals is ₹4,901; event delivery is ₹99; total is ₹5,000. The purchase consumes the entire stated budget.

| Ordered item | Qty | Line total |
|---|---:|---:|
| 28BYJ-48 Stepper Motor Kit with ULN2003 Driver | 1 | ₹299 |
| NEMA 17 Stepper Motor | 1 | ₹999 |
| A4988 Stepper Motor Driver Module with Heat Sink | 1 | ₹149 |
| MG90S Metal Gear Micro Servo Motor | 1 | ₹299 |
| GLYPH C6 ESP32-C6 Development Board | 1 | ₹649 |
| LIMIT SWITCH | 5 | ₹145 |
| IR sensor | 1 | ₹99 |
| 24 V 2 A DC Power Adapter | 1 | ₹499 |
| Panel-Mount DC Jack | 1 | ₹49 |
| Header pins-Female | 2 | ₹48 |
| 10 kΩ 0805 SMD Resistor pack | 1 | ₹19 |
| 220 µF 50 V Through-Hole Capacitor | 1 | ₹29 |
| MP1584 buck converter module | 1 | ₹199 |
| Female-to-Female Jumper Wire pack | 1 | ₹59 |
| Red DC Hookup Wire, 1 m | 1 | ₹20 |
| 628ZZ bearing | 1 | ₹129 |
| Male-to-Female Jumper Wire pack | 1 | ₹59 |
| Soldering Flux | 1 | ₹99 |
| M4 Screw, 25 mm | 9 | ₹90 |
| M4×30 mm Hex Head Bolt | 2 | ₹58 |
| M4 Hex Nut | 38 | ₹228 |
| M3×6 mm Phillips Pan Head Screw | 14 | ₹84 |
| M3 Screw, 25 mm | 1 | ₹10 |
| White Nylon Cable Tie | 4 | ₹20 |
| Header pins-male | 3 | ₹72 |
| FR4 Zero-board perfboard, 4.5 × 5 cm | 1 | ₹29 |
| Purple DC Hookup Wire, 1 m | 1 | ₹20 |
| M2×6 mm Phillips Pan Head Screw | 10 | ₹60 |
| M2 Hex Nut | 10 | ₹40 |
| M3 Standoff, 8 mm | 2 | ₹32 |
| M4 Bolt, 10 mm | 27 | ₹270 |
| M3 Plain Washer | 2 | ₹8 |
| M3 Hex Nut | 8 | ₹32 |
| **Components subtotal** | | **₹4,901** |
| Event delivery | | ₹99 |
| **Order total** | | **₹5,000** |

### 12.2 Count reconciliation against latest CAD/electronics design

| Item | Required by current design | Ordered | Status / note |
|---|---:|---:|---|
| 28BYJ-48 + ULN2003 kit | 1 | 1 | Present |
| NEMA 17 | 1 | 1 | Present; confirm exact motor is 17HS4401 or record actual label/current |
| A4988 carrier | 1 | 1 | Present; verify exact carrier and sense resistor |
| MG90S | 1 | 1 | Present |
| Glyph C6 | 1 | 1 | Present; verify board revision/pinout |
| Limit switches | 5 | 5 | Correct count: 3 ID + 2 Z endpoints; verify physical lever style against D2F-L CAD |
| IR module | 1 | 1 | Correct count: index only |
| 12 V DC adapter | 1 | **0** | **Critical mismatch:** order contains 24 V, while latest electronics guide/schematic specifies 12 V |
| Panel DC jack | 1 | 1 | Present; verify polarity/pinout |
| 10 kΩ resistor pack | 1 | 1 | Ten resistors; schematic shows five switch pull-ups plus A4988 EN pull-up (confirm component placement/count on actual PCB) |
| 220 µF / 50 V capacitor | 1 | 1 | Present for A4988 VMOT bulk capacitor C3 |
| MP1584 module | 1 | 1 | Present; verify module rating and 5 V load capability |
| 628ZZ bearing | Not clearly assigned in latest model context | 1 | Do not assume a second is needed; current model describes three tilt pads and a direct-drive hub. Confirm if this bearing has a current CAD seat/function. |
| M3 8 mm standoffs | 2 | **2** *(purchased)* | Match for PCB mounting |
| M3×6 screws | 13 noted in model context | **14** *(purchased)* | **+1 spare** |
| M3 screw, 25 mm | Not separately listed | **1** *(purchased)* | **+1 spare** on hand |
| M3 plain washer (3.2 × 7 × 0.5 mm) | Not separately listed | **2** *(purchased)* | **+2 spare** on hand |
| M4 nuts | 37 noted | **38** *(purchased)* | **+1 spare** |
| M4×10 bolts | 51 full-design count *(33 drawn)* | **27** *(purchased)* | **CAD discrepancy:** `27` purchased vs. `33` drawn (`-6`) / `51` full-bolted (`-24`); confirm bolting vs. gluing during assembly |
| M4×30 bolts | 2 | **2** *(purchased)* | Match |
| M4×25 screws | 3 noted (`1` crank pin + `2` self-tap noted) | **9** *(purchased)* | **+6 spare**; verify thread type vs. self-tapping note |
| M2×6 screws & M2 nuts | 10 each *(for 5 × D2F-L switches)* | **10 each** *(purchased)* | Match (`10 × M2×6 mm` + `10 × M2 hex nuts`) |
| Adhesive | Required for rail lips, P03 hub pegs and P22 caps in CAD notes | Not in order | Obtain compatible adhesive from lab or revise joints mechanically |
| 3 mm laser sheet | Required, 1 consolidated DXF (`ATC_laser_cutting_merged.dxf`, plus separate opaque-black A05 if needed) | Not in component order | Tracked separately under manufacturing costs (**₹850.23** laser-cutting quote) |
| PLA filament / 3D printing | Required for Revision 2 STL plates (`164.94 g`) | Not in component order | Tracked separately under manufacturing costs (**₹1,910.49** Revision 2 quote) |
| USB-C data cable | Required for programming/serial logging | Not in order list | Obtain from lab/team; power-only cable is insufficient |
| Solder wire/iron | Required for PCB assembly | Flux ordered only | Confirm lab supplies |

### 12.3 Fastener discrepancy reconciliation and design options

> **Authoritative Purchased Fasteners (10 items, 115 pcs total):** See [`../../procurement/Component_Order/fastener_reconciliation.md`](../../procurement/Component_Order/fastener_reconciliation.md):
> `9` × M4 25 mm screw, `2` × M4×30 SS304 hex-head bolt, `38` × M4 SS304 hex nut, `14` × M3×6 SS304 Phillips pan-head screw, `1` × M3 25 mm screw, `10` × M2×6 SS304 Phillips pan-head screw, `10` × M2 SS304 hex nut, `27` × M4 10 mm bolt, `2` × M3 8 mm standoff, `2` × M3 SS304 plain washer (3.2 × 7 × 0.5 mm).

Separate `itration-2` CAD context notes (reported separately without modifying the confirmed purchased list above):

- M4×10: 51 total (33 drawn in CAD + 8 rail-bracket bolts + 10 lip-strip bolts not yet drawn) vs. **27 purchased**.
- M4 nuts: 37 noted vs. **38 purchased** (`+1` spare).
- M4×30: 2 noted vs. **2 purchased** (match).
- M4×25: 1 crank pin + 2 self-tapping noted (`3` total) vs. **9 purchased** (`+6` spare; verify thread type).
- M3×6: 13 noted vs. **14 purchased** (`+1` spare).
- M3 25 mm screw: **1 purchased** (not separately listed in CAD notes).
- M3 8 mm standoffs: 2 noted vs. **2 purchased** (match).
- M3 plain washer (3.2 × 7 × 0.5 mm): **2 purchased** (not separately listed in CAD notes).
- M2×6 screws & M2 nuts: 10 each noted (5 × D2F-L) vs. **10 each purchased** (match).

> Earlier model notes mentioned `4 × M4×16` for the disc/spider stack; per owner instruction, those are **not** a procurement requirement and are not treated as missing. Adhesive is absent from the component order and should be sourced separately if needed.

### 12.4 Fabrication cost is not included in the order total

The ₹5,000 order includes ₹4,901 components and ₹99 event delivery. Mechanical manufacturing expenditure is tracked separately in [`../../procurement/Manufacturing_Costs/manufacturing_costs.md`](../../procurement/Manufacturing_Costs/manufacturing_costs.md): Revision 2 3D printing is **₹1,910.49** (164.94 g across two plates) and laser cutting is **₹850.23**, for a combined current manufacturing expenditure of **₹2,760.72** (Revision 1's rejected four-part ₹1,882.71 / ₹2,732.94 figures are superseded; earlier ₹1,200 / ₹1,660 shape estimates are also superseded). PCB manufacturing charges, soldering consumables and any additional fasteners/adhesive are not itemised in the component order. Confirm funding/sourcing for all non-order items separately from the ₹5,000 component budget.

---

## 13. Commissioning and test plan

### 13.1 Mechanical-only checks (power disconnected)

- Confirm A01/A02/upright/gusset rigidity and base flatness.
- Verify A11/A12 rails are parallel and A06 carriage slides without binding through the full intended stroke.
- Rotate P12 manually through the permitted arc; confirm the pin sleeve stays inside the slot and does not touch A13/rail plates. Resolve the reported 0.03 mm contact.
- Verify Z_TOP and Z_BOTTOM flags actuate at the intended positions and do not overtravel.
- Verify tool sleeve enters/exits each pocket freely without wobble or sticking.
- Rotate the magazine through 360°; confirm no tools/head/ID tower/IR post/tilt pads collide.
- Check code disks depress only the intended switches, without snagging.
- Check open and closed latch positions with a dummy pull-stud; ensure plate captures underneath head and releases completely.
- Support the carriage physically during any power-off setup; the crank may back-drive.

### 13.2 Electronics-only checks

1. Confirm the correct **12 V** adapter or lab supply before connecting J1. Do not use the ordered 24 V adapter on the current 12 V design.
2. Verify adapter polarity and no-load voltage.
3. With 5 V loads disconnected, set MP1584 to 5.0 V and measure output.
4. Test buck output under expected servo + ULN2003 load and observe voltage droop/temperature.
5. Power Glyph through USB-C data cable; verify 3.3 V and serial communication.
6. Test all five switches individually: open=HIGH, pressed=LOW.
7. Verify ID codes physically against the required truth table, including all four holders and empty slot.
8. Verify IR output over solid disc and index hole; tune trimmer and confirm no false triggers.
9. Test servo unloaded, then latch mechanism without a tool; calibrate endpoints.
10. Identify NEMA coil pairs, set A4988 current limit from actual carrier/motor data, then test slowly with Z mechanically supported.
11. Test 28BYJ/ULN2003 sequence at low speed and confirm direction, index detection and motor temperature.

### 13.3 Integrated tests

- Startup from different carousel angular positions; each scan should find four openings and build a correct session-relative map.
- Repeat scan with one pocket empty, then with a different random arrangement.
- Confirm P1 is relative to the first detected opening, not fixed physical pocket.
- Verify index intervals for all four pockets and closure back to P1.
- Pick each tool in non-sequential order.
- Deposit into original pocket and into another empty pocket.
- Confirm the ID reader shows `000` after a holder is lifted and the correct code after it is deposited.
- Verify magazine rotation is impossible while Z_TOP is inactive.
- Test invalid codes, duplicate IDs, unstable switch, missing IR event, jammed movement and reset during a held-tool state; machine must fault safely.
- Perform at least 20 complete pickup/return cycles and record success rate, alignment, repeatability, servo temperature, motor/driver temperature, supply droop and faults before claiming reliability.

### 13.4 Acceptance criteria

The demonstrator is ready only when:

- four-pocket relative scan completes reliably from arbitrary starting angles;
- exact tool identities are read with the approved mapping;
- empty pockets are detected as `000`;
- requested tool is picked and held without dropping;
- magazine moves only with the head safely raised;
- destination pocket is checked empty before release;
- tool is deposited and re-identified correctly;
- Z endpoints stop the carriage within mechanical limits;
- no collisions, cable snags or unstable power/reset events occur during repeated cycles.

---

## 14. Known limitations and explicit non-claims

- One index IR sensor provides discrete pocket references; the carousel does not have continuous encoder feedback.
- The first detected opening becomes logical P1 only for the current power/session. The physical identity of P1 is not persistent.
- Three-bit `000` represents an empty pocket, but a failed/unpressed ID switch can sometimes mimic a valid/empty state; debounce and scan checks do not provide full redundant diagnostics.
- The two Z switches provide endpoints only. Position between endpoints is inferred from step counts, not measured continuously.
- MG90S PWM is a commanded position; no servo feedback confirms latch plate position.
- A pocket becoming empty after lift does not prove the latch retained the tool. Retention must be physically tested.
- No cutting spindle, machining load, tool rotation, coolant or production CNC safety functions are included.
- The 17HS4401 motor rating, A4988 carrier resistor, MP1584 module capability, purchased switch mechanical form, IR module electrical behaviour, adapter voltage, and all clearances must be verified on real parts.
- The current component order is at the full ₹5,000 limit and does not include all fabrication/fastener/adhesive dependencies documented above.

---

## 15. Conflict register — decisions used in this handoff

| Topic | Conflicting information | Decision used here |
|---|---|---|
| Tool code T1/T3 | Latest Fusion context lists T1=001, T3=100; user explicitly corrected T1=100, T3=001 | Use user-confirmed `T1=100, T2=010, T3=001, T4=011`; update T1/T3 code disks in CAD/STLs |
| Crank radius | Earlier message said 52 mm; latest detailed Fusion context (17 Dec, 23:30) says P12 r=39.5 mm | Use 39.5 mm as latest saved CAD parameter; check live Fusion/P12 STL; discard old 52 mm stroke claim |
| Power input | Purchase order contains 24 V, 2 A adapter; latest electronics guide and supplied revised schematic use +12 V | Current PCB design is treated as 12 V. Do not connect the ordered 24 V adapter until power design is deliberately revised and verified; obtain suitable 12 V source |
| Carousel home | Earlier design discussions considered a home marker; user clarified first IR opening becomes home | Use relative home: first detected index opening = logical P1; scan four equal openings; no dedicated home marker |
| Tool presence | Earlier design had separate presence IR; user changed to three-bit ID | Use `000` as empty; only one IR for index |
| Bearing count | Earlier conceptual handoff said two 628ZZ; latest Fusion model context describes P23 tilt pads and does not clearly assign 628ZZ | Do not assume two bearings; one is in order but its current CAD function is unconfirmed |
| Z travel | Earlier 52 mm proposal implied 102.4 mm; current model says r39.5, −84°…+88°, 64 mm slot | Measure current CAD/assembled stroke; do not carry forward 102.4 mm |
| Latch | Earlier discussions proposed U-fork; current model uses A07 rotating keyhole plate | Use MG90S-operated rotating keyhole latch plate around pull-stud |
| IR function | Previous variants used IR for presence/home; current model and electronics guide show index IR | Use IR only for four disc index openings |

---

## 16. Team ownership suggestion and immediate priorities

Suggested parallel work split (adjust to the team's actual allocation):

- **Mechanical/CAD:** freeze `itration-2`; update T1/T3 code disks; resolve P12/slot travel and 0.03 mm clash; release current DXFs/STLs; reconcile M4 fasteners.
- **Electronics/PCB:** resolve 24 V purchased adapter vs 12 V schematic; confirm physical module footprints/pad order; run KiCad ERC/DRC; verify 5 V buck current and protection; test five switch inputs and IR input.
- **Firmware:** implement active-low switch decoding; IR opening state machine; relative scan and map; NEMA endpoint motion; MG90S latch sequencing; PICK/STORE/CHANGE and fault states.
- **Integration:** bench-test motors independently; assemble frame and rails; calibrate index pitch, ID switch heights, Z endpoints and servo latch; run repeated transfers.

### Immediate blockers, in priority order

1. **Power:** obtain/verify a 12 V supply compatible with the latest PCB. The ordered supply is 24 V and is not approved for this revision.
2. **CAD coding:** swap T1/T3 mechanical code-disk pattern to match the explicit mapping.
3. **Z geometry:** verify the 39.5 mm current crank, permitted arc and 64 mm slot together; measure actual stroke and confirm clearance.
4. **Fasteners/materials:** authoritative purchased fasteners (`10` items, `115` pcs) are listed in [`fastener_reconciliation.md`](../../procurement/Component_Order/fastener_reconciliation.md) (no `4 × M4×16` procurement requirement); confirm `M4×10` bolting-vs-gluing plan (`27` purchased vs `33` drawn / `51` full-bolted CAD notes), adhesive, and PCB consumables.
5. **Switch/IR validation:** confirm purchased switch type and IR module voltage/polarity/range.
6. **Power/PCB tests:** buck load, A4988 current setting, rail heating/droop, boot-safe GPIO states and protection/disconnect.

---

## 17. Source files and provenance

- `ATC_model_context.md` (organised as [`mechanical_design_context.md`](../Mechanical_Design/mechanical_design_context.md)) — detailed `itration-2` mechanical model context, part register, coordinate system, assembly sequence, fastener count, and open CAD items.
- `ATC_Electronics_and_PCB_Guide.md` (organised as [`electronics_and_pcb_guide.md`](../Electronics/electronics_and_pcb_guide.md)) — revised 12 V electrical architecture, GPIO and connector mapping, PCB review checks, power sequencing, and test plan.
- [`pcb_schematic_reference.jpeg`](../../media/PCB/pcb_schematic_reference.jpeg) & [`pcb_layout_reference.jpeg`](../../media/PCB/pcb_layout_reference.jpeg) — schematic and routed two-layer PCB layout screenshots.
- [`tooltool`](../../hardware/Electronics/) — clean authoritative KiCad 10 project (`25` footprints, `70.20 × 57.75 mm`, synchronised on `+12V`); fresh Gerbers pending export.
- [`ATC_laser_cutting_merged.dxf`](../../hardware/Mechanical/Laser_Cutting/DXF/ATC_laser_cutting_merged.dxf) — single consolidated 3 mm laser-cutting DXF (`A01`–`A13a–d`).
- [`ATC_revised_print_01_mechanical_parts.stl`](../../hardware/Mechanical/3D_Printing/STL/ATC_revised_print_01_mechanical_parts.stl) & [`ATC_revised_print_02_head_and_tools.stl`](../../hardware/Mechanical/3D_Printing/STL/ATC_revised_print_02_head_and_tools.stl) — Revision 2 3D-printing STLs (`164.94 g`, `₹1,910.49`); Revision 1 archived under `Archive/`.
- [`FIRMWARE/`](../../firmware/FIRMWARE/) — Arduino and ESP-IDF firmware sources + verification logs (see [`../../firmware/README.md`](../../firmware/README.md)).
- [`media/CAD/`](../../media/CAD/) — exploded CAD animation (`cad_exploded_video.gif`), walkthrough video (`cad_exploded_video.mp4`), and assembly/close-up renders (`working.mp4` is obsolete and excluded).
- Team's pasted order list — 33 line items, ₹4,901 components, ₹99 delivery, ₹5,000 total (separate from ₹2,760.72 manufacturing costs).

Native Fusion 360 archive (`itration-2-f3z.f3z`), neutral STEP export (`itration-2-final.step`), and `itration-2.mtl` are present under [`../../hardware/Mechanical/`](../../hardware/Mechanical/) (`itration-2.obj` was removed). Physical fabrication receipt, fresh Gerber export, assembly, Rev 3 firmware flashing, and end-to-end testing remain **PENDING** (see [`remaining_files_and_evidence.md`](remaining_files_and_evidence.md)).
