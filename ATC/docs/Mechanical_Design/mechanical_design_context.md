# ATC Demonstrator: Model Context

Automatic Tool Changer (ATC) demonstrator for **PCB Cupid Hardware Hackathon 4.0, Problem Statement 7** (16–19 Dec 2026, Coimbatore).
Fusion design: **`itration-2`** (saved after every change). Files: `C:\Users\Aditya\Documents\ATC_reader_shots\`.

This file describes the **final model** as of 17 Dec 2026, 23:30: what every part is, what it does, how the machine works, and what is still open.

---

## 1. What the machine does

A rotating **magazine** holds 4 dummy tools. The machine:

1. **Turns the magazine** (28BYJ-48 stepper, direct drive) until the wanted tool is at the **change position** under the head.
2. **Checks the magazine position** with an **IR reflective sensor** that looks up through 4 **index holes** in the black disc.
3. **Reads which tool it is** with 3 microswitches (**ID reader**) that feel the tool's **code disks** (3-bit code).
4. **Lowers the head** with a NEMA 17 + **crank**. A pin on the crank rides in a slot in the **carriage plate** (Scotch-yoke style), so turning the crank moves the carriage up and down along two **guide rails**.
5. **Latches the tool**: an MG90S servo turns a **keyhole latch plate** in the head that closes around the tool's **pull stud**.
6. **Lifts the tool out** of the magazine (the tool slides up out of its guide holes), and can put it back the same way.
7. **Z limit switches** (Z_BOTTOM, Z_TOP), triggered by a **Z flag** on the carriage, mark the ends of the head's travel.

A control **PCB ("tool-new")** sits on standoffs on the base.

---

## 2. Coordinates used in this file

- **Model mm, z up.** Base plate top = **z 3**. Origin is on the base plate.
- Magazine centre = **(20, 0)**. Tools sit on a **radius-55** circle around it.
- **Change position** (tool under the head) = **(75, 0)**.
- Upright (A02) front face = **x 150**; the rails and head are in front of it (x < 150).
- In Fusion itself, Y is up (Fusion Y = model z, Fusion Z = −model y).

---

## 3. Sub-assemblies and what each part does

### 3.1 Frame (static)
| Part | Type | What it does |
|---|---|---|
| **A01** Base plate 258 × 168 | Laser 3 mm | Everything bolts to it. Holes for motor-plate spacers, IR post, ID tower, tilt pads, feet, PCB standoffs, upright gussets. 2 old holes at (160, ±46) are plugged, **not cut**. |
| **A02** Upright plate (214 tall) | Laser 3 mm | Vertical spine. Carries the rails, NEMA 17, Z switches. **Now has 4 slots** (3.2 mm) for the rail-plate tabs. |
| **A03 / A04** Gussets | Laser 3 mm | Brace the upright to the base. |
| **P25** Upright brackets ×2 | Print | L-brackets joining upright and base (2 M4 each). |
| **P20** Feet ×4 | Print | 8 mm feet under the base (M4 nut from below). |
| **P23** Tilt pads ×3 | Print | Slim posts at r 68.5 under the disc rim, so the disc can't tip when a tool is pulled. |

### 3.2 Magazine (rotates on the 28BYJ shaft)
| Part | Type | What it does |
|---|---|---|
| **28BYJ-48** | Buy | Magazine motor, direct drive (no gears). Hangs from A10 by its ears. |
| **A10** Motor plate | Laser 3 mm | Holds the 28BYJ (2 M3 screws + nuts). Sits at z 19.6–22.6 on 4 spacers. |
| **P01** Motor plate spacers ×4 | Print | OD10 tubes on the 4 old bracket holes. M4×10 from under the base into the bottom, M4×10 from the top through A10 into the top (self-threading, 3.5 mm pilot). |
| **P03** Motor hub | Print | D-bore on the 28BYJ shaft; flange + nose + 3 pegs **glued** into A08/A09. Transfers torque to the plates. |
| **A08 / A09** Spider plates (identical) | Laser 3 mm | Stacked under the disc (z 34.5–40.5). Their 4 holes (r 7.25) **guide the tool sleeves**. |
| **A05** Magazine disc D140 | Laser 3 mm, **opaque black** | Holds the 4 tools (r 7.5 holes at r 55) and has 4 **index holes** (r 7 at r 38, at 45°) for the IR sensor. Must be opaque for the sensor. |
| Disc bolts | Assembly | Disc + A08 + A09, nuts under A09 *(earlier CAD note cited M4×16; not a procurement requirement — verify fit from purchased stock during assembly)*. |
| **P22** Light caps ×4 | Print (black PLA) | Glued over the index holes on top of the disc to block ambient light. |

### 3.3 Tools ×4 (P05-T1…T4)
Each tool is **one printed part**: tool tip + sleeve + seat + slim core + code disks + top collar + **pull stud** (all merged).

- **Tip** (bottom at z 27.5): T1 flat end mill, T2 drill point, T3 ball nose, T4 90° chamfer mill. They can't go lower: the IR board's trimmer pot (z 25.3) sits under the tool path.
- **Sleeve** OD 14 slides in the A08/A09 + disc holes (the guide).
- **Slim core** r 6 (the readers never touch the body, only the r 16 disks).
- **Code disks** (r 16, 3.5 mm thick) only where the bit = 1, at the 3 reader heights z ≈ 51 / 64 / 77:
  - T1 = **001**, T2 = **010**, T3 = **100**, T4 = **011** (bit order B2 B1 B0, B0 = lowest).
- **Top collar + pull stud**: the collar centres in the head's socket (r 12.6), and the latch grabs the stud.

### 3.4 Tool ID reader (static, next to the change position)
| Part | What it does |
|---|---|
| **3 × D2F-L lever microswitches** (S0/S1/S2) | Levers at z ≈ 51 / 64 / 77. The free lever tip sits **13.7 mm** from the tool axis, so only a **r 16 disk (= 1)** presses it. No disk = 0. |
| **P09** Tower base | Print. Raises and holds the S0 switch. Lightened: column 12 mm wide, ear undersides trimmed. Bolts to the base with 2 M4 in slotted holes. |
| **P09b / P09c / P09d** | Print. Stacked layers holding S1 and S2, pinned and bolted (M4 nut slots). |

### 3.5 Magazine index sensor (static)
| Part | What it does |
|---|---|
| **IR sensor module** (your `IRsensors` model, linked file) | Reflective IR pair. Looks up at the disc and sees an **index hole** passing (no reflection), which tells the controller where the magazine is. |
| **P10** IR post | Print, 1.95 cm³. A single post under the board's own **Ø3 mounting hole** on a Y-foot that bolts to the 2 existing base holes (same M4 bolts/nuts). Board held by **one M3×6 self-tapper**. |
| **Assembly note** | The model shows the LEDs straight. **Bend both LEDs 90° up** so they face the disc. Check the hole position on the real board (model: 7 mm from header end, centred). |

### 3.6 Z axis: crank, carriage, rails
| Part | Type | What it does |
|---|---|---|
| **NEMA 17** (17HS4401) | Buy | Behind the upright; drives the crank. |
| **P12** Crank r 39.5 | Print | D-bore on the NEMA shaft + M3 set screw (nut slot). Carries the crank pin. Travel limited to about −84°…+88° (stop tab). |
| Crank pin: **M4×25 + nut** + **P13** pin sleeve OD 8 | Buy + print | Rides in the **8.4 × 64 slot** in A06. Turning the crank moves the carriage up and down. |
| **A06** Carriage plate | Laser 3 mm | Vertical plate; its two edges slide in the rail channels. Carries the head and the Z flag. |
| **A11 / A12** Rail plates | Laser 3 mm | Back of each rail channel. **2 tabs each** into A02 slots. A12 has openings for the Z-switch pins and 2 notches for the NEMA screw heads. |
| **A13a–d** Lip strips | Laser 3 mm | Form the channel sides (carriage edge runs between them). Bolted with **M4×10 + nut** (holes only where nothing moves past) **and glued**. A13a/c outer 12 mm, A13b inner +Y 10 mm, A13d inner −Y 5 mm + top ear. |
| **P14** Rail brackets ×4 | Print | Join each rail plate to the upright: upright bolt from **behind** threads into the bracket's boss (z 74 and 188); 2 M4×10 per bracket through the rail plate into the bracket. |
| **P17** Z flag | Print | On the carriage; trips the Z switches. |
| **Z_BOTTOM / Z_TOP** D2F switches + **P18a / P18b** clamp blocks | Buy + print | Ends of Z travel. Each switch is clamped between its P18 block (bolted to the upright with 2 M4) and the A12 rail plate. |

### 3.7 Head (moves with the carriage)
| Part | Type | What it does |
|---|---|---|
| **P15** Head | Print (largest print, ~29 g) | Stack: 3 mm **socket plate** (socket hole r 12.6 at (75, 0) + your **11 × 64 slot**, centred), a **latch cavity**, a 4 mm top plate, the **servo cradle**, and the back wall bolted to A06. Your Extrude3/Extrude4 cuts are in it. |
| **MG90S** servo + single-arm horn | Buy | Turns the latch. |
| **A07** Keyhole latch plate | Laser 3 mm | Turns in the cavity about (95, 0). Its keyhole closes around the tool's pull stud to grab it, and opens to release. |

### 3.8 Electronics
| Part | What it does |
|---|---|
| **PCB "tool-new"** | Controller, on 2 M3 standoffs (8 mm) on the base. |
| Connections | 28BYJ (magazine), NEMA 17 (Z), MG90S (latch), IR sensor (index), 3 × D2F (tool ID), 2 × D2F (Z limits). |

---

## 4. Fabrication files (latest)

> **DXF Revision Note:** The two originally separate laser-cutting sheets were merged into **one consolidated DXF file** (`ATC_laser_cutting_merged.dxf`). There is no missing second DXF; this single file is the authoritative current laser-cutting source.

| File | Contents | Status |
|---|---|---|
| [`ATC_laser_cutting_merged.dxf`](../../hardware/Mechanical/Laser_Cutting/DXF/ATC_laser_cutting_merged.dxf) | Consolidated laser-cutting drawing containing the components from original Sheets 1 and 2 (`A01`–`A07` and `A08`–`A13a–d`, 16 parts total; `CUT`-layer extent `566.80 × 321.84 mm`, 3 mm sheet) | **CURRENT** |
| `ATC_revised_print_01_mechanical_parts.stl`, `ATC_revised_print_02_head_and_tools.stl` | Revision 2 two-plate 3D-printing STL set (164.94 g, ₹1,910.49) | **CURRENT** |
| Layers | Cut layer **CUT** only (`ENTITIES`: 208 lines, 109 circles, 55 arcs). Legacy `BLOCKS` section retains an unreferenced `LABELS_DO_NOT_CUT` block from original Sheet 2. | Reference |
| Material | **A05 disc in opaque black acrylic** (cut separately if the sheet isn't black). | Note |

**Historical Laser-Cutting Context (SUPERSEDED):** Earlier design notes listed two separate DXF exports — `ATC_laser_sheet1_3mm.dxf` (`A01`–`A07`, 390 × 320 mm, with updated `A02` rail slots) and `ATC_laser_sheet2_3mm.dxf` (`A08`–`A13`, 317 × 184 mm). Both sheets were merged into [`ATC_laser_cutting_merged.dxf`](../../hardware/Mechanical/Laser_Cutting/DXF/ATC_laser_cutting_merged.dxf).

**Historical STL Context (SUPERSEDED):** `ATC_STL_files_v5.zip` (36 split STLs + README) and Revision 1 (`PART-1-HH.stl`–`PART-4-HH.stl`) are superseded by Revision 2 above.

**Print settings:** PLA, 0.2 mm layers, **2 walls, 15% infill**. Lay each part flat; files are in assembly orientation.
**Weight estimate (SUPERSEDED by Revision 2 quote):** Early model-context shape estimate was about 100 g (₹1,200) at 2 walls / 15% or 138 g (₹1,660) at 3 walls / 20%. Current Revision 2 3D-printing specification (`ATC_revised_print_01_mechanical_parts.stl` + `ATC_revised_print_02_head_and_tools.stl`) is **164.94 g (₹1,910.49)**; see [`../Fabrication/3d_printing_revision_history.md`](../Fabrication/3d_printing_revision_history.md) and [`../../procurement/Manufacturing_Costs/manufacturing_costs.md`](../../procurement/Manufacturing_Costs/manufacturing_costs.md).

---

## 5. Fasteners (needed by the current design vs. confirmed stock)

> **Authoritative Purchased Fasteners (10 items, 115 pcs total):** See [`../../procurement/Component_Order/fastener_reconciliation.md`](../../procurement/Component_Order/fastener_reconciliation.md). Exact purchased counts are kept strictly separate from the `itration-2` CAD estimates below.

| Fastener | CAD Context Estimate | Purchased Qty | Notes |
|---|---:|---:|---|
| M4 bolt, 10 mm | **51** *(33 drawn)* | **27** | 33 drawn in CAD + 8 rail-bracket + 10 lip-strip (not drawn). CAD-vs-purchase gap (`27` vs `33` drawn / `51` full-bolted); confirm gluing vs. bolting during assembly. |
| M4 SS304 hex nut | **37** | **38** | 23 drawn + 4 under A09 + 10 for lips (**+1 spare**). |
| M4 × 30 mm SS304 hex-head bolt | **2** | **2** | **Match**. |
| M4 screw, 25 mm | **3** *(1 crank + 2 self-tap noted)* | **9** | **+6 spare**; verify thread type vs. self-tapping note. |
| M3 × 6 mm SS304 Phillips pan-head screw | **13** | **14** | Motor ears, IR board, NEMA, etc. (**+1 spare**). |
| M3 screw, 25 mm | *(not listed)* | **1** | **+1 spare** on hand. |
| M3, 8 mm standoff | **2** | **2** | PCB mounting (**Match**). |
| M3 SS304 plain washer (3.2 × 7 × 0.5 mm) | *(not listed)* | **2** | **+2 spare** on hand. |
| M2 × 6 mm SS304 Phillips pan-head screw | **10** *(5× D2F-L)* | **10** | 3 tool-ID + 2 Z-endpoint switches (**Match**). |
| M2 SS304 hex nut | **10** *(5× D2F-L)* | **10** | 3 tool-ID + 2 Z-endpoint switches (**Match**). |
| Glue | — | — | Lip strips onto rail plates; P03 hub pegs into A08/A09; P22 caps onto disc. |

> **Historical CAD Note:** Earlier model text mentioned `M4×16` for the disc + spider stack (`A05`/`A08`/`A09`); per owner confirmation, `4 × M4×16` is **not** a procurement requirement and is excluded from missing-item lists. Verify disc/spider bolt length directly during physical assembly.

---

## 6. Assembly order (suggested)

1. Base: feet (P20), upright A02 + gussets A03/A04 + brackets P25.
2. Rails: glue + bolt the lips (A13) to the rail plates (A11/A12), slide the tabs into A02, fit the brackets (P14), and bolt from behind the upright.
3. Z switches with P18a/P18b against A12. NEMA 17 behind the upright, then the crank P12 + pin.
4. Carriage A06 into the rail channels (pin in its slot), then the head P15 with the MG90S + latch A07 + Z flag P17.
5. Magazine: 4 spacers (P01) + motor plate A10 + 28BYJ, then hub P03 glued into A08/A09, disc A05 bolted on top (verify bolt length from purchased stock), light caps P22, tilt pads P23.
6. ID tower P09 + b/c/d with the 3 D2F switches. IR post P10 + IR board (**bend the LEDs up**).
7. Tools in the disc holes. PCB on its standoffs. Wiring.

---

## 7. Known limits / open items

- **Lip-strip and bracket-to-plate fasteners** (18 bolts, 10 nuts) are **not drawn in CAD** yet; only their holes are.
- **Crank tip touches the −Y rail plate by 0.03 mm** at one crank angle (same as the old printed rail). Sand or accept.
- **Tool tips can't be longer**: the IR board's trimmer pot is under the tool path. Longer tips need the IR sensor moved.
- **Head P15** is the biggest print left; the latch sweeps almost all of it. Making it lighter means turning its plates into laser layers (not done).
- **IR LEDs** must be bent up by hand; the hole position comes from the imported model. Check on the real board.
- **Hub P03** is glued into acrylic; don't over-torque the magazine.
- **Clearances checked:** static clash check, crank sweep −84°…+88°, magazine rotation. All clear except the 0.03 mm crank touch.
