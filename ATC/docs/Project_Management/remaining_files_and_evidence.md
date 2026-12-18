# Remaining Files, Verification Items, and Evidence Report

**Project:** HH4 Automatic Tool Changer (Problem Statement 07 — Team Quark)  
**Purpose:** Accurate audit of what is present, what requires verification, what is genuinely missing, and what is optional.

---

## 1. Present and Integrity-Verified

| Artifact | Location | Verification Basis |
|---|---|---|
| Native Fusion 360 Archive, MTL & STEP (`itration-2`) | [`hardware/Mechanical/Fusion360/`](../../hardware/Mechanical/Fusion360/), [`STEP/`](../../hardware/Mechanical/STEP/) | `itration-2-f3z.f3z` (`22.43 MB`), `itration-2.mtl`, `itration-2-final.step` (`26.98 MB`) |
| Consolidated Laser-Cutting DXF (16 parts `A01`–`A13a–d`) | [`ATC_laser_cutting_merged.dxf`](../../hardware/Mechanical/Laser_Cutting/DXF/ATC_laser_cutting_merged.dxf) | Parsed `CUT` layer (`566.80 × 321.84 mm`) |
| Current Revision 2 3D-Printing STLs (2 plates) | [`hardware/Mechanical/3D_Printing/STL/`](../../hardware/Mechanical/3D_Printing/STL/) | Binary STL headers, triangles, and volumes verified (`82.46 cm³` + `89.08 cm³`) |
| Clean Active KiCad Project (`tooltool`) | [`hardware/Electronics/`](../../hardware/Electronics/) | **`25` ATC footprints**, `70.20 × 57.75 mm`, `133` tracks, `52` vias, `1` zone (`+12V`, `"Extra 12V"`) |
| CAD & PCB Reference Media | [`media/CAD/`](../../media/CAD/), [`media/PCB/`](../../media/PCB/) | `cad_exploded_video.gif` (`19.70 MB`), `cad_exploded_video.mp4`, 4 CAD JPEGs, `pcb_schematic_reference.jpeg`, `pcb_layout_reference.jpeg` |
| Active Rev 3 Firmware, Reference & Archives | [`firmware/FIRMWARE/`](../../firmware/FIRMWARE/), [`HH4_WiFi_Console.zip`](../../firmware/HH4_WiFi_Console.zip) | Single active Rev 3 (`41,414 B`, source-audited), wired reference `HH4_GlyphC6.ino`, archived `v1`/`v2`, experimental `ESP_IDF/` |
| Dev-Board Flash / Boot Logs | [`verification_status.md`](../../firmware/verification/verification_status.md) | `ESP32-C6FH4` (`COM7`) flash/boot evidence recorded in `.firmgen/verification/evidence.jsonl` |
| Authoritative Fastener Inventory | [`fastener_reconciliation.md`](../../procurement/Component_Order/fastener_reconciliation.md) | Exact 10-line purchased quantities (`115` pcs total; separate CAD comparison notes) |

---

## 2. Present — Requiring Verification

| Item | Location | What Needs Verification |
|---|---|---|
| **KiCad `tooltool` ERC/DRC & Footprint Check** | [`tooltool.kicad_pcb`](../../hardware/Electronics/tooltool.kicad_pcb) | Run KiCad 10 ERC/DRC (`kicad-cli` unavailable here). Confirm embedded `MyCustoms` footprints (`GD002-Glyph-C6`, `MP1584_fp`, `a4988`) match physical module pad orders. Schematic, PCB, and `.kicad_pro` are synchronised on `+12V`. |
| **Revision 2 Tool Holders (`Print 2`)** | [`ATC_revised_print_02_head_and_tools.stl`](../../hardware/Mechanical/3D_Printing/STL/ATC_revised_print_02_head_and_tools.stl) | Verify in slicer/CAD and physically once printed that the 4 upright dummy holders match `T1=100, T2=010, T3=001, T4=011`. |
| **Merged DXF `A02` Slot Fit** | [`ATC_laser_cutting_merged.dxf`](../../hardware/Mechanical/Laser_Cutting/DXF/ATC_laser_cutting_merged.dxf) | Physically verify `3.2 mm` rail-tab slots and `Ø140 mm` disc opacity (`A05`). |
| **`HH4_WiFi_Console` (`Rev 3`) Compilation & Runtime** | [`Arduino/HH4_WiFi_Console/`](../../firmware/FIRMWARE/Arduino/HH4_WiFi_Console/) | Compile/flash Rev 3 (`1,037` lines, `USB CDC On Boot = Enabled`), test `SAVE CAL` + reboot `LOADED` / `CAL completeness=`, and verify `FAULT_ON_LINK_LOSS` policy before powered `AUTO` runs. |
| **`hh4_tool_changer` `STATUS` Responsiveness** | [`ESP_IDF/hh4_tool_changer/`](../../firmware/FIRMWARE/ESP_IDF/hh4_tool_changer/) | Only relevant if ESP-IDF is chosen over Arduino `.ino` (`UART_NUM_0` `GPIO 16/17` NC on PCB, `2 MB` flash config). |
| **Assembly Fastener Fit (`M4×10` gap)** | [`fastener_reconciliation.md`](../../procurement/Component_Order/fastener_reconciliation.md) | Confirm bolting vs. gluing for optional rail/lip joints (`27` M4×10 purchased vs. `33` drawn / `51` full-bolted CAD notes) and verify `M4×25` thread type during assembly. |

---

## 3. Missing and Genuinely Required

| # | Missing Item | Why Needed | Subsystem | Blocks What? |
|---:|---|---|---|---|
| 1 | **Fresh Gerber & Excellon Drill Export (10 files)** | Archived `2026-12-17` Gerbers came from the superseded `1.89 MB` multi-board PCB (`397` PTH, `70.25 × 116.135 mm`). Export fresh Gerbers from the clean `70.20 × 57.75 mm` `tooltool.kicad_pcb` after ERC/DRC. | Electronics / PCB | **PCB Fabrication** |
| 2 | **Physical `12 V, 2 A` Power Rail & PCB Electrical Test Logs** | Continuity, `12 V` / `5 V` / `3.3 V` regulation under load, `A4988` `Vref`, and switch/IR HIGH-LOW voltage logs (`electronics_and_pcb_guide.md` §10). | Electronics | **Testing & Safe Integration** |
| 3 | **Measured Calibration & Commissioning Logs** | Actual `SET IR`, `SET MAG`, `SET ZDIR`, `SET Z` (`1/8` microstepping), and `SET LATCH` values plus `BENCH`/`AUTO` tool-change cycle logs. | Firmware / Integration | **Testing & Final Validation** |
| 4 | **Revision 1 STL Rejection Rationale** | Brief note explaining why `PART-1-HH`–`4-HH` were rejected for [`3d_printing_revision_history.md`](../Fabrication/3d_printing_revision_history.md). | Fabrication Docs | **Documentation only** |
| 5 | **Standalone `MyCustoms.pretty` Footprint Library** *(optional portability)* | Footprints (`GD002-Glyph-C6`, `MP1584_fp`, `a4988`) are embedded in `tooltool.kicad_pcb`, but external library files are not stored separately. | Electronics | Documentation / library reuse |

---

## 4. Optional (Useful After Physical Build)

- KiCad schematic/PCB PDF exports for non-KiCad viewers.
- Real assembly photographs and live tool-change demonstration video (never use obsolete `working.mp4`).
- ESP-IDF wireless HTTP/WebSocket server *(only if switching away from active Arduino `HH4_WiFi_Console` Rev 3)*.
