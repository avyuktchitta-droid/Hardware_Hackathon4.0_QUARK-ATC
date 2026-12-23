# Automatic Tool Changer (ATC) — Engineering Index

**Event:** PCB Cupid Hardware Hackathon 4.0 — Problem Statement 07  
**Team:** Quark — Chitta Avyukt, Tanya Singh, Aditya VST, Daivik Neogi<br>
**Central Submission Page:** [`../README.md`](../README.md)

This index provides concise links to all active ATC engineering assets under `ATC/`. For the full overview, architecture diagrams, GPIO table, photos, FirmGen evidence, digital twin guide, and setup instructions, see the [root `README.md`](../README.md).

---

## 1. Current Revision & Status Summary

| Subsystem / Artifact | Status | Primary Path |
|---|---|---|
| **Native CAD & STEP** | **COMPLETE** | [`itration-2-f3z.f3z`](hardware/Mechanical/Fusion360/itration-2-f3z.f3z), [`itration-2-final.step`](hardware/Mechanical/STEP/itration-2-final.step), [`itration-2.mtl`](hardware/Mechanical/Fusion360/itration-2.mtl) |
| **Laser-Cutting DXF** | **COMPLETE (Assembled)** | [`ATC_laser_cutting_merged.dxf`](hardware/Mechanical/Laser_Cutting/DXF/ATC_laser_cutting_merged.dxf) (single consolidated 16-part DXF, `566.80 × 321.84 mm`) |
| **3D Printing (Revision 2)** | **COMPLETE (Assembled)** | [`ATC_revised_print_01_mechanical_parts.stl`](hardware/Mechanical/3D_Printing/STL/ATC_revised_print_01_mechanical_parts.stl) (`79.54 g`, `₹921.31`), [`ATC_revised_print_02_head_and_tools.stl`](hardware/Mechanical/3D_Printing/STL/ATC_revised_print_02_head_and_tools.stl) (`85.40 g`, `₹989.18`) |
| **3D Printing (Revision 1)** | **REJECTED / SUPERSEDED (Removed)** | Prior 4-part STL files (`PART-1-HH`–`4-HH`, `PART-ALLL.stl`) removed; history in [`3d_printing_revision_history.md`](docs/Fabrication/3d_printing_revision_history.md) |
| **Custom PCB (`12 V, 2 A`)** | **DESIGNED + BARE PCB RECEIVED** | Clean `25`-footprint [`tooltool`](hardware/Electronics/) (`70.20 × 57.75 mm`, `+12V`), [`pcb_step.step`](media/PCB/pcb_step.step), photo [`pcb.jpeg`](media/project/pcb.jpeg) |
| **Gerber & Drill Exports (10 files)** | **PRESENT (Stale `+24V` net attr)** | [`hardware/Electronics/gerbers/`](hardware/Electronics/gerbers/) — outline, drills & `52` vias match `tooltool.kicad_pcb`; exported `2026-12-17` before `+12V` rename |
| **Active Firmware (`HH4_WiFi_Console` Rev 3)** | **SOURCE-AUDITED** | [`Arduino/HH4_WiFi_Console/`](firmware/FIRMWARE/Arduino/HH4_WiFi_Console/) (`41,414 B`, `1,037` L — NVS `SAVE CAL`, `IR_UNSET`, `zMove()` hold fix) |
| **Wired Bench Reference (`HH4_GlyphC6`)** | **TESTED ON DEV BOARD (Flash/Boot)** | [`Arduino/HH4_GlyphC6/`](firmware/FIRMWARE/Arduino/HH4_GlyphC6/HH4_GlyphC6.ino) (`29,051 B`, `743` L — `COM7` flash log) |
| **No-IR Alternate (`HH4_ContactIndex`)** | **ALTERNATE VARIANT** | [`Arduino/HH4_ContactIndex/`](firmware/FIRMWARE/Arduino/HH4_ContactIndex/HH4_ContactIndex.ino) (`30,156 B`, `764` L — indexes via 3 tool-ID switches only) |
| **Interactive 3D Digital Twin** | **COMPLETE (Simulation Only)** | [`digital-twin/`](digital-twin/) ([`README.md`](digital-twin/README.md) — Vite + TypeScript + Three.js + `atc.glb`) |
| **FirmGen Evidence** | **COMPLETE** | [`firmgen_tasklist/`](firmgen_tasklist/) (`8` screenshots) · [`firmgen_chat_export/`](firmgen_chat_export/) (`3` HTML exports, `187` msgs) |
| **Project & Team Photos** | **COMPLETE** | [`media/project/`](media/project/) (`7` real photos incl. `group_photo.jpg` and bare `pcb.jpeg`) |
| **Electronic Components** | **RECEIVED** | `~₹5,000` (`₹4,901` parts + `₹99` delivery), separate from `₹2,760.72` manufacturing |
| **Demonstration Video** | **INCLUDED** | [`demo video.mp4`](demo%20video.mp4) (`26.93 MB`) |
| **Final Presentation** | **INCLUDED** | [`QUARK_ATC_Final_Presentation.pdf`](submission/Presentation/QUARK_ATC_Final_Presentation.pdf) · [`.pptx`](submission/Presentation/QUARK_ATC_Final_Presentation.pptx) |
| **Commissioning & End-to-End Validation** | **PENDING** | Soldered PCB rail checks, Rev 3 board flash, calibration, and repeatable tool-change logs pending |

---

## 2. Directory Index

- **Digital Twin:** [`digital-twin/README.md`](digital-twin/README.md)
- **FirmGen Evidence:** [`firmgen_tasklist/`](firmgen_tasklist/) · [`firmgen_chat_export/`](firmgen_chat_export/)
- **Mechanical & Fabrication Docs:** [`mechanical_design_context.md`](docs/Mechanical_Design/mechanical_design_context.md) · [`3d_printing_revision_history.md`](docs/Fabrication/3d_printing_revision_history.md)
- **Electronics Docs:** [`electronics_and_pcb_guide.md`](docs/Electronics/electronics_and_pcb_guide.md)
- **Firmware Docs & Verification:** [`firmware/README.md`](firmware/README.md) · [`firmware_revision_audit.md`](firmware/docs/firmware_revision_audit.md) · [`firmware_architecture.md`](firmware/docs/firmware_architecture.md) · [`firmware_gpio_mapping.md`](firmware/docs/firmware_gpio_mapping.md) · [`firmware_operation.md`](firmware/docs/firmware_operation.md) · [`firmware_safety_and_limitations.md`](firmware/docs/firmware_safety_and_limitations.md) · [`firmware_variant_comparison.md`](firmware/docs/firmware_variant_comparison.md) · [`FIRMWARE_TECHNICAL_ANALYSIS_FOR_CHATGPT.md`](firmware/docs/FIRMWARE_TECHNICAL_ANALYSIS_FOR_CHATGPT.md) · [`verification_status.md`](firmware/verification/verification_status.md)
- **Procurement & Costs:** [`manufacturing_costs.md`](procurement/Manufacturing_Costs/manufacturing_costs.md) (`₹2,760.72`) · [`fastener_reconciliation.md`](procurement/Component_Order/fastener_reconciliation.md)
- **Project Management:** [`file_inventory.md`](docs/Project_Management/file_inventory.md) · [`remaining_files_and_evidence.md`](docs/Project_Management/remaining_files_and_evidence.md) · [`project_handoff_18.md`](docs/Project_Management/project_handoff_18.md)
- **Media:** [`media/project/`](media/project/) (real prototype & team photos) · [`media/stills/`](media/stills/) (`8` QHD renders) · [`media/CAD/`](media/CAD/) (exploded GIF, MP4 & legacy stills) · [`media/PCB/`](media/PCB/) (schematic, layout, 3D renders, `pcb_step.step`) · [`atc_explainer_1080p60.mp4`](media/atc_explainer_1080p60.mp4) · [`atc_showcase_1080p60.mp4`](media/atc_showcase_1080p60.mp4)
