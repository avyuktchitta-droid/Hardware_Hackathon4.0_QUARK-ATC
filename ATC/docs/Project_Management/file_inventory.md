# File Inventory — HH4 Automatic Tool Changer

**Project:** PCB Cupid Hardware Hackathon 4.0 — Problem Statement 07  
**Active Repository Root:** `ATC/` (referenced from root [`README.md`](../../README.md))  
**Current Revisions:** Laser DXF = `ATC_laser_cutting_merged.dxf` | 3D Printing = Revision 2 (2 STLs) | KiCad = Clean `25`-footprint `tooltool` (`70.20 × 57.75 mm`, fresh Gerbers required) | Active Firmware = `Arduino/HH4_WiFi_Console/` (**Rev 3**)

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
| *(Pending fresh export)* | Gerbers & Drills | Fresh 10-file Gerber + drill export from clean `tooltool.kicad_pcb` pending *(old `2026-12-17` multi-board Gerbers and `1.89 MB` PCB removed)* | **PENDING** |

---

## 3. Firmware Register

| Path | Category | Purpose | Status |
|---|---|---|---|
| `ATC/firmware/FIRMWARE/Arduino/HH4_WiFi_Console/` | Firmware (Arduino-ESP32 + Web) | **ACTIVE Rev 3** (`41,414 B`, `1,037` L): `zMove()` top-hold fix, `IR_UNSET = -1`, CRC-32 NVS `SAVE CAL`, `VERIFY_IR`, `CAL completeness=` + HTML/JS console | **IMPLEMENTED IN SOFTWARE** / **SOURCE-AUDITED** |
| `ATC/firmware/FIRMWARE/Arduino/HH4_GlyphC6/` | Firmware (Arduino-ESP32) | Minimal wired USB Serial bench reference (`743` L), `COM7` flash log | **IMPLEMENTED IN SOFTWARE** / **TESTED ON DEVELOPMENT BOARD** |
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
| `ATC/media/PCB/` | Media (PCB) | `pcb_schematic_reference.jpeg` (`Extra 12V`), `pcb_layout_reference.jpeg` (`70.20 × 57.75 mm` clean PCB) | **CURRENT** |
| `ATC/docs/Mechanical_Design/mechanical_design_context.md` | Mechanical Docs | `itration-2` geometry, parts, fasteners, assembly sequence | **CURRENT** |
| `ATC/docs/Electronics/electronics_and_pcb_guide.md` | Electronics Docs | `12 V, 2 A` power, connector tables, verification plan | **CURRENT** |
| `ATC/docs/Fabrication/3d_printing_revision_history.md` | Fabrication Docs | Rev 1 (`REJECTED`) vs Rev 2 (`CURRENT`) log | **CURRENT** |
| `ATC/docs/Project_Management/project_handoff_18.md`, `remaining_files_and_evidence.md` | Project Management | Consolidated handoff & evidence tracker | **CURRENT** |
| `ATC/procurement/Component_Order/fastener_reconciliation.md` | Procurement | Authoritative 10-item purchased fasteners (`115` pcs) vs CAD notes | **CURRENT** |
| `ATC/procurement/Manufacturing_Costs/manufacturing_costs.md` | Procurement / Costs | Current manufacturing total: `₹2,760.72` (`₹1,910.49` Rev 2 print + `₹850.23` laser) | **CURRENT** |
| `README.md`, `ATC/README.md`, `ATC/firmware/README.md`, `.gitignore` | Root / Config | Central submission README, ATC index, firmware selector, git exclusions | **CURRENT** |

---

## 5. Removed / Excluded Items

- **Removed directories/files:** `In_progress/`, `ATC/firmware/FIRMWARE.zip`, `ATC/hardware/Mechanical/Fusion360/itration-2.obj`, superseded `3D_Printing/Archive/` STLs, old multi-board `KiCad/Archive/` PCB, old `Manufacturing/` Gerbers, and empty placeholder directories (`docs/*`, `my_firmware/`, `KiCad/{Libraries,PCB,Schematic}`, `media/{Assembly,Renders}`).
- **Excluded local KiCad temp files:** `.history/`, `tooltool-backups/`, `tooltool.kicad_prl`, `*.lck`, `sch_data.json`.
- **Not included / obsolete:** `working.mp4` (obsolete), first-round judging presentation (not required).
