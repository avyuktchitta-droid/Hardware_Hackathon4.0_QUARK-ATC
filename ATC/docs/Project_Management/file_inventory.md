# File Inventory — HH4 Automatic Tool Changer

**Project:** PCB Cupid Hardware Hackathon 4.0 — Problem Statement 07  
**Active Repository Root:** `ATC/` (referenced from root [`README.md`](../../README.md))  
**Current Revisions:** Laser DXF = `ATC_laser_cutting_merged.dxf` | 3D Printing = Revision 2 (2 STLs) | KiCad = Clean `25`-footprint `tooltool` (`70.20 × 57.75 mm`, 10-file `gerbers/` present) | Active Firmware = `Arduino/HH4_WiFi_Console/` (**Rev 3**) | Digital Twin = `ATC/digital-twin/` | FirmGen = 8 screenshots + 3 exported chats | Photos = 7 real photos (`ATC/media/project/`)

---

## 1. 3D-Printing STL Revision Register

| Active / Archived Path | Original Filename | Geometry / Cost Summary | Status | Notes |
|---|---|---|---|---|
| `ATC/hardware/Mechanical/3D_Printing/STL/ATC_revised_print_01_mechanical_parts.stl` | `T-T hogaya mera 1.stl` | 64,660 tris, 30 shells, 161.86 × 164.48 × 36.7 mm, 82.46 cm³; 79.54 g, ₹921.31 | **CURRENT** | Revision 2 Print 1 (frame/drive/tower/bracket/spacer/pad/foot parts) |
| `ATC/hardware/Mechanical/3D_Printing/STL/ATC_revised_print_02_head_and_tools.stl` | `T-T hogaya mera 2.stl` | 69,118 tris, 9 shells, 123.78 × 85.48 × 70.9 mm, 89.08 cm³; 85.40 g, ₹989.18 | **CURRENT** | Revision 2 Print 2 (`P15` head + 4 upright dummy tool holders) |
| *(Removed)* `PART-1-HH.stl` | `PART-1-HH.stl` | 22,314 tris, 7 shells, 41.95 cm³; 38.89 g, ₹450.40 | **REJECTED / REMOVED** | Revision 1 plate 1 (superseded) |
| *(Removed)* `PART-2-HH.stl` | `PART-2-HH.stl` | 22,518 tris, 8 shells, 41.62 cm³; 37.33 g, ₹432.36 | **REJECTED / REMOVED** | Revision 1 plate 2 (superseded) |
| *(Removed)* `PART-3-HH.stl` | `PART-3-HH.stl` | 25,180 tris, 11 shells, 42.40 cm³; 38.81 g, ₹449.49 | **REJECTED / REMOVED** | Revision 1 plate 3 (superseded) |
| *(Removed)* `PART-4-HH.stl` | `PART-4-HH.stl` | 17,530 tris, 9 shells, 45.60 cm³; 47.53 g, ₹550.46 | **REJECTED / REMOVED** | Revision 1 plate 4 (superseded) |
| *(Removed)* `PART-ALLL.stl` | `PART-ALLL.stl` | 87,542 tris, 359.8 × 361.2 × 64.0 mm, 171.57 cm³ | **SUPERSEDED / REMOVED** | Exact union of rejected Revision 1 `PART-1-HH`–`4-HH` |

---

## 2. Electronics & KiCad Register (Updated with Clean `tooltool`)

| Path | Category | Purpose / Key Specs | Status |
|---|---|---|---|
| `ATC/hardware/Electronics/tooltool.kicad_pro` | KiCad 10 Project | Clean project settings (`16,346 B`, `+12V` netclass pattern) | **CURRENT** |
| `ATC/hardware/Electronics/tooltool.kicad_sch` | KiCad 10 Schematic | `194,418 B` — `+12V` power net and `"Extra 12V"` caption on `J12` | **CURRENT** |
| `ATC/hardware/Electronics/tooltool.kicad_pcb` | KiCad 10 PCB | Clean `484,043 B` — **`25` ATC footprints**, `70.20 × 57.75 mm`, `133` segments, `52` vias, `1` zone, synchronised on `"+12V"` | **CURRENT** |
| `ATC/hardware/Electronics/.gitignore` | Config | Excludes `.history/`, `*-backups/`, `*.kicad_prl`, `*.lck` | **CURRENT** |
| `ATC/hardware/Electronics/gerbers/` | Gerbers & Drills (10 files) | `F_Cu`, `B_Cu`, `F_Mask`, `B_Mask`, `F_Silkscreen`, `B_Silkscreen`, `Edge_Cuts`, `job.gbrjob`, `PTH.drl`, `NPTH.drl` — geometry, `52` vias & drills match `70.20 × 57.75 mm` PCB *(exported `2026-12-17`: embedded `%TO.N,+24V*%` attr predates `+12V` rename)* | **CURRENT (Metadata Caveat)** |
| `ATC/media/PCB/pcb_step.step` | PCB 3D STEP | KiCad 10 electronic assembly STEP (`9.66 MB`, `tooltool_copper`/`pad`/`via`) | **CURRENT** |

---

## 3. Firmware Register

| Path | Category | Purpose | Status |
|---|---|---|---|
| `ATC/firmware/FIRMWARE/Arduino/HH4_WiFi_Console/` | Firmware (Arduino-ESP32 + Web) | **ACTIVE Rev 3** (`41,414 B`, `1,037` L): `zMove()` top-hold fix, `IR_UNSET = -1`, CRC-32 NVS `SAVE CAL`, `VERIFY_IR`, `CAL completeness=` + HTML/JS console | **IMPLEMENTED IN SOFTWARE** / **SOURCE-AUDITED** |
| `ATC/firmware/FIRMWARE/Arduino/HH4_GlyphC6/` | Firmware (Arduino-ESP32) | Minimal wired USB Serial bench reference (`743` L), `COM7` flash log | **IMPLEMENTED IN SOFTWARE** / **TESTED ON DEVELOPMENT BOARD** |
| `ATC/firmware/FIRMWARE/Arduino/HH4_ContactIndex/` | Firmware (Arduino-ESP32) | Alternate no-IR contact-indexed variant (`30,156 B`, `764` L; moved from `ATC/HH4_ContactIndex/`); indexes via `GPIO 3/2/1` tool contacts only | **IMPLEMENTED IN SOFTWARE** *(alternate)* |
| `ATC/firmware/FIRMWARE/Archive/HH4_WiFi_Console_v2/` | Firmware Archive | Prior `911`-line Wi-Fi `.ino` (`36,161 B`) + v2 UI assets + `README.md` | **SUPERSEDED** |
| `ATC/firmware/FIRMWARE/Archive/HH4_WiFi_Console_v1/` | Firmware Archive | Initial `902`-line Wi-Fi `.ino` (`35,260 B`) + old `README.md` | **SUPERSEDED** |
| `ATC/firmware/FIRMWARE/ESP_IDF/hh4_tool_changer/` | Firmware (ESP-IDF v5.5) | 4-task RTOS + `GPTimer` + `UART_NUM_0` (`GPIO 16/17` NC on PCB, `2 MB` flash cfg) | **EXPERIMENTAL** |
| `ATC/firmware/FIRMWARE/ESP_IDF/hh4_wireless/` | Firmware (ESP-IDF v5.5 WIP) | SoftAP + `control_owner.c` + unserved `web/` draft | **WIP** |
| `ATC/firmware/HH4_WiFi_Console.zip` | Firmware Archive | `58.3 KB` Rev 3 snapshot backup | **CURRENT** (Backup) |
| `ATC/firmware/docs/*`, `ATC/firmware/verification/verification_status.md` | Firmware Docs | Revision audit matrix, architecture, GPIO, operation, safety, comparison, ChatGPT analysis, verification log | **CURRENT** |

---

## 4. CAD, Media, Costs & Project Documentation

| Path | Category | Purpose | Status |
|---|---|---|---|
| `ATC/hardware/Mechanical/Fusion360/itration-2-f3z.f3z` & `itration-2.mtl` | Native CAD Source | Fusion 360 archive (`22.43 MB`) + material file | **CURRENT** |
| `ATC/hardware/Mechanical/STEP/itration-2-final.step` | Neutral CAD (STEP) | Complete STEP export (`26.98 MB`) | **CURRENT** |
| `ATC/hardware/Mechanical/Laser_Cutting/DXF/ATC_laser_cutting_merged.dxf` | Mechanical CAD (DXF) | Single consolidated 3 mm DXF (`566.80 × 321.84 mm`, 16 parts `A01`–`A13a–d`) | **CURRENT** |
| `ATC/media/CAD/` | Media (CAD) | `complete_cad_assembly.jpeg`, `cad_exploded_view.jpeg`, **`cad_exploded_video.gif` (`19.70 MB`)**, `cad_exploded_video.mp4` (`4.03 MB`), `carousel_and_tool_id_closeup.jpeg`, `gripper_latch_and_z_axis_closeup.jpeg` | **CURRENT** |
| `ATC/media/stills/` | Media (QHD Renders) | `still_01_hero_assembled.png` through `still_08_tool_lift_action.png` (`2560×1440`, `26.42 MB` total) | **CURRENT** |
| `ATC/media/atc_explainer_1080p60.mp4`, `atc_showcase_1080p60.mp4` | Media (CAD Videos) | `54 s` (`36.14 MB`) animated walkthrough & `30 s` (`20.88 MB`) cinematic render showcase *(not substitutes for live hardware demo)* | **CURRENT** |
| `ATC/media/PCB/` | Media (PCB) | `pcb_schematic_reference.jpeg` (`Extra 12V`), `pcb_layout_reference.jpeg`, `pcb_front.jpeg`, `pcb_back.jpeg`, `pcb_step.step` (`9.66 MB`) | **CURRENT** |
| `ATC/media/project/` | Real Project & Team Photos | `group_photo.jpg`, `assembly.jpeg`, `carousel.jpeg`, `latching_lock.jpeg`, `limit_switch.jpeg`, `pcb.jpeg` (bare green `tooltool` PCB), `scotch_yoke.jpeg` | **CURRENT** |
| `ATC/digital-twin/` | Interactive 3D Digital Twin | Vite 6 + TypeScript 5.7 + Three.js 0.172 web app, `public/models/atc.glb` (`7.51 MB`), `README.md` (`node_modules/` & `dist/` gitignored) | **CURRENT (Sim Only)** |
| `ATC/firmgen_tasklist/` | FirmGen Evidence | `8` screenshots (`image.png`, `image (1).png`–`image (7).png`): `13/16 done` task list + wireless console task plan | **CURRENT** |
| `ATC/firmgen_chat_export/` | FirmGen Evidence | `3` exported HTML chats (`187` msgs total): `chat-0a6a344c-*.html`, `chat-1dbad83e-*.html`, `chat-8970747b-*.html` | **CURRENT** |
| `ATC/docs/Mechanical_Design/mechanical_design_context.md` | Mechanical Docs | `itration-2` geometry, parts, fasteners, assembly sequence | **CURRENT** |
| `ATC/docs/Electronics/electronics_and_pcb_guide.md` | Electronics Docs | `12 V, 2 A` power, connector tables, verification plan | **CURRENT** |
| `ATC/docs/Fabrication/3d_printing_revision_history.md` | Fabrication Docs | Rev 1 (`REJECTED`) vs Rev 2 (`CURRENT`) log | **CURRENT** |
| `ATC/docs/Project_Management/project_handoff_18.md`, `remaining_files_and_evidence.md` | Project Management | Consolidated handoff & evidence tracker | **CURRENT** |
| `ATC/procurement/Component_Order/fastener_reconciliation.md` | Procurement | Authoritative 10-item purchased fasteners (`115` pcs) vs CAD notes | **CURRENT** |
| `ATC/procurement/Manufacturing_Costs/manufacturing_costs.md` | Procurement / Costs | Current manufacturing total: `₹2,760.72` (`₹1,910.49` Rev 2 print + `₹850.23` laser) | **CURRENT** |
| `README.md`, `ATC/README.md`, `ATC/firmware/README.md`, `.gitignore` | Root / Config | Central submission README, ATC index, firmware selector, git exclusions | **CURRENT** |

---

## 5. Removed / Excluded Items

- **Removed directories/files:** `In_progress/`, `ATC/firmware/FIRMWARE.zip`, `ATC/hardware/Mechanical/Fusion360/itration-2.obj`, `ATC/media/imgs/` (`22` redundant `720p` duplicates/video frame grabs), superseded `3D_Printing/Archive/` STLs, old multi-board `KiCad/Archive/` PCB, and empty placeholder directories.
- **Excluded via `.gitignore`:** `.history/`, `*-backups/`, `*.kicad_prl`, `*.lck`, `**/.firmgen/docs/api/`, `ATC/digital-twin/node_modules/`, `ATC/digital-twin/dist/`, `ATC/digital-twin/.vite/`.
- **Not included / obsolete:** `working.mp4` (obsolete), first-round judging presentation (not required), final 1–2 min live hardware demonstration video (**PENDING**).
