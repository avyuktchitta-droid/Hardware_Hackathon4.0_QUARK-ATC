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
| Clean Active KiCad Project (`tooltool`) & Gerbers | [`hardware/Electronics/`](../../hardware/Electronics/) | **`25` ATC footprints**, `70.20 × 57.75 mm`, `133` tracks, `52` vias (`+12V`, `"Extra 12V"`), 10-file `gerbers/` set (`DIFF=0` on vias/outline/drills; stale `%TO.N,+24V*%` attr noted), `pcb_step.step` (`9.66 MB`) |
| CAD, PCB & Project Media | [`media/`](../../media/) | `cad_exploded_video.gif` (`19.70 MB`), `cad_exploded_video.mp4`, `atc_explainer_1080p60.mp4`, `atc_showcase_1080p60.mp4`, `8` QHD `stills/`, PCB schematic/layout/front/back, and **`7` real photos** in `media/project/` incl. `group_photo.jpg` and bare `pcb.jpeg` |
| Interactive 3D Digital Twin | [`digital-twin/`](../../digital-twin/) | Vite 6 + TypeScript 5.7 + Three.js 0.172 web app + `public/models/atc.glb` (`7.51 MB`) + `README.md` |
| FirmGen Evidence | [`firmgen_tasklist/`](../../firmgen_tasklist/), [`firmgen_chat_export/`](../../firmgen_chat_export/) | `8` task-list & plan screenshots + `3` exported HTML chats (`187` messages total) |
| Active Rev 3 Firmware, Reference & Archives | [`firmware/FIRMWARE/`](../../firmware/FIRMWARE/), [`HH4_WiFi_Console.zip`](../../firmware/HH4_WiFi_Console.zip) | Single active Rev 3 (`41,414 B`, source-audited), wired reference `HH4_GlyphC6.ino`, archived `v1`/`v2`, experimental `ESP_IDF/` |
| Dev-Board Flash / Boot Logs | [`verification_status.md`](../../firmware/verification/verification_status.md) | `ESP32-C6FH4` (`COM7`) flash/boot evidence recorded in `.firmgen/verification/evidence.jsonl` |
| Authoritative Fastener Inventory | [`fastener_reconciliation.md`](../../procurement/Component_Order/fastener_reconciliation.md) | Exact 10-line purchased quantities (`115` pcs total; separate CAD comparison notes) |

---

## 2. Present — Requiring Verification

| Item | Location | What Needs Verification |
|---|---|---|
| **KiCad `tooltool` ERC/DRC & Footprint Check** | [`tooltool.kicad_pcb`](../../hardware/Electronics/tooltool.kicad_pcb) | Run KiCad 10 ERC/DRC (`kicad-cli` unavailable here). Confirm embedded `MyCustoms` footprints (`GD002-Glyph-C6`, `MP1584_fp`, `a4988`) match physical module pad orders. Schematic, PCB, and `.kicad_pro` are synchronised on `+12V`. |
| **Gerber `+24V` Net Attribute Metadata** | [`hardware/Electronics/gerbers/`](../../hardware/Electronics/gerbers/) | Exported `2026-12-17` before the `+12V` rename (`%TO.N,+24V*%` appears `7×` in `F_Cu`, `6×` in `B_Cu`). Physical geometry/outline/drills/vias match `tooltool.kicad_pcb`; optionally re-export from KiCad 10 after ERC/DRC for clean `+12V` metadata. |
| **Digital Twin Metadata Alignment** | [`digital-twin/src/atcData.ts`](../../digital-twin/src/atcData.ts) | Displays earlier `tool-new` / `70.25 × 116.1 mm` PCB text and `HH4_GlyphC6.ino` reference; documented honestly in `digital-twin/README.md`. |
| **Merged DXF `A02` Slot Fit** | [`ATC_laser_cutting_merged.dxf`](../../hardware/Mechanical/Laser_Cutting/DXF/ATC_laser_cutting_merged.dxf) | Physically verify `3.2 mm` rail-tab slots and `Ø140 mm` disc opacity (`A05`). |
| **`HH4_WiFi_Console` (`Rev 3`) Compilation & Runtime** | [`Arduino/HH4_WiFi_Console/`](../../firmware/FIRMWARE/Arduino/HH4_WiFi_Console/) | Compile/flash Rev 3 (`1,037` lines, `USB CDC On Boot = Enabled`), test `SAVE CAL` + reboot `LOADED` / `CAL completeness=`, and verify `FAULT_ON_LINK_LOSS` policy before powered `AUTO` runs. |
| **`hh4_tool_changer` `STATUS` Responsiveness** | [`ESP_IDF/hh4_tool_changer/`](../../firmware/FIRMWARE/ESP_IDF/hh4_tool_changer/) | Only relevant if ESP-IDF is chosen over Arduino `.ino` (`UART_NUM_0` `GPIO 16/17` NC on PCB, `2 MB` flash config). |
| **Assembly Fastener Fit (`M4×10` gap)** | [`fastener_reconciliation.md`](../../procurement/Component_Order/fastener_reconciliation.md) | Confirm bolting vs. gluing for optional rail/lip joints (`27` M4×10 purchased vs. `33` drawn / `51` full-bolted CAD notes) and verify `M4×25` thread type during assembly. |

---

## 3. Missing and Genuinely Required

| # | Missing Item | Why Needed | Subsystem | Blocks What? |
|---:|---|---|---|---|
| 1 | **Final 1–2 Minute Live Hardware Demonstration Video** | Required hackathon submission deliverable showing physical prototype, homing, 3-bit ID, Scotch-yoke Z-axis, latch, and tool-change sequence. *(Only missing submission deliverable!)* | Submission / Demo | **Final Judging Submission** |
| 2 | **Physical `12 V, 2 A` Power Rail & Soldered PCB Test Logs** | Continuity, `12 V` / `5 V` / `3.3 V` regulation under load, `A4988` `Vref`, and switch/IR HIGH-LOW voltage logs (`electronics_and_pcb_guide.md` §10). | Electronics | **Testing & Safe Integration** |
| 3 | **Measured Calibration & Commissioning Logs** | Actual `SET IR`, `SET MAG`, `SET ZDIR`, `SET Z` (`1/8` microstepping), and `SET LATCH` values plus `BENCH`/`AUTO` tool-change cycle logs. | Firmware / Integration | **Testing & Final Validation** |
| 4 | **Clean `+12V` Gerber Re-Export (optional)** | Clears stale `%TO.N,+24V*%` net-name attributes from `2026-12-17` `F_Cu`/`B_Cu` headers after KiCad 10 ERC/DRC. | Electronics / PCB | Metadata hygiene only |
| 5 | **Revision 1 STL Rejection Rationale** | Brief note explaining why `PART-1-HH`–`4-HH` were rejected for [`3d_printing_revision_history.md`](../Fabrication/3d_printing_revision_history.md). | Fabrication Docs | **Documentation only** |
| 6 | **Standalone `MyCustoms.pretty` Footprint Library** *(optional portability)* | Footprints (`GD002-Glyph-C6`, `MP1584_fp`, `a4988`) are embedded in `tooltool.kicad_pcb`, but external library files are not stored separately. | Electronics | Documentation / library reuse |

---

## 4. Optional (Useful After Physical Build)

- KiCad schematic/PCB PDF exports for non-KiCad viewers.
- Screen recording of the Rev 3 Wi-Fi Web Console running live on the ESP32-C6.
- Replace provisional cardboard inner carousel baffles with rigid 3D-printed/acrylic dividers.
- ESP-IDF wireless HTTP/WebSocket server *(only if switching away from active Arduino `HH4_WiFi_Console` Rev 3)*.
