# Automatic Tool Changer (ATC) — Engineering Index

**Event:** PCB Cupid Hardware Hackathon 4.0 — Problem Statement 07  
**Team:** Quark — Avyukt, Tanya, Aditya, Daivik  
**Central Submission Page:** [`../README.md`](../README.md)

This index provides concise links to all active ATC engineering assets under `ATC/`. For the complete overview, architecture diagrams, GPIO table, media gallery, and setup instructions, see the [root `README.md`](../README.md).

---

## 1. Current Revision & Status Summary

| Subsystem / Artifact | Status | Primary Path |
|---|---|---|
| **Native CAD & STEP** | **DESIGN COMPLETE** | [`itration-2-f3z.f3z`](hardware/Mechanical/Fusion360/itration-2-f3z.f3z), [`itration-2-final.step`](hardware/Mechanical/STEP/itration-2-final.step), [`itration-2.mtl`](hardware/Mechanical/Fusion360/itration-2.mtl) |
| **Laser-Cutting DXF** | **ORDERED (Not Yet Received)** | [`ATC_laser_cutting_merged.dxf`](hardware/Mechanical/Laser_Cutting/DXF/ATC_laser_cutting_merged.dxf) (single consolidated 16-part DXF, `566.80 × 321.84 mm`) |
| **3D Printing (Revision 2)** | **ORDERED (Not Yet Received)** | [`ATC_revised_print_01_mechanical_parts.stl`](hardware/Mechanical/3D_Printing/STL/ATC_revised_print_01_mechanical_parts.stl) (`79.54 g`, `₹921.31`), [`ATC_revised_print_02_head_and_tools.stl`](hardware/Mechanical/3D_Printing/STL/ATC_revised_print_02_head_and_tools.stl) (`85.40 g`, `₹989.18`) |
| **3D Printing (Revision 1)** | **REJECTED / SUPERSEDED (Removed)** | Prior 4-part STL files (`PART-1-HH`–`4-HH`, `PART-ALLL.stl`) removed from active repo; history recorded in [`3d_printing_revision_history.md`](docs/Fabrication/3d_printing_revision_history.md) |
| **Custom PCB (`12 V, 2 A`)** | **CLEAN PROJECT — FRESH GERBERS PENDING** | Clean `25`-footprint [`tooltool`](hardware/Electronics/) (`70.20 × 57.75 mm`, synchronised on `+12V`); fresh Gerber export pending |
| **Active Firmware (`HH4_WiFi_Console` Rev 3)** | **SOURCE-AUDITED (Uncompiled Locally)** | [`Arduino/HH4_WiFi_Console/`](firmware/FIRMWARE/Arduino/HH4_WiFi_Console/) (`41,414 B`, `1,037` L — NVS `SAVE CAL`, `IR_UNSET`, `zMove()` hold fix) |
| **Wired Bench Reference (`HH4_GlyphC6`)** | **TESTED ON DEV BOARD (Flash/Boot)** | [`Arduino/HH4_GlyphC6/`](firmware/FIRMWARE/Arduino/HH4_GlyphC6/HH4_GlyphC6.ino) (`29,051 B`, `743` L — `COM7` flash log) |
| **Archived / Experimental Firmware** | **ARCHIVED / EXPERIMENTAL** | [`Archive/HH4_WiFi_Console_v1/`](firmware/FIRMWARE/Archive/HH4_WiFi_Console_v1/), [`Archive/HH4_WiFi_Console_v2/`](firmware/FIRMWARE/Archive/HH4_WiFi_Console_v2/), [`ESP_IDF/`](firmware/FIRMWARE/ESP_IDF/) |
| **Electronic Components** | **RECEIVED (Bench Checking)** | `~₹5,000` (`₹4,901` parts + `₹99` delivery), separate from `₹2,760.72` manufacturing |
| **Assembly & Physical Validation** | **PENDING** | No physical assembly, Rev 3 board flash, or end-to-end tool-change test completed yet |

---

## 2. Directory Index

- **Mechanical & Fabrication Docs:** [`mechanical_design_context.md`](docs/Mechanical_Design/mechanical_design_context.md) · [`3d_printing_revision_history.md`](docs/Fabrication/3d_printing_revision_history.md)
- **Electronics Docs:** [`electronics_and_pcb_guide.md`](docs/Electronics/electronics_and_pcb_guide.md)
- **Firmware Docs & Verification:** [`firmware/README.md`](firmware/README.md) · [`firmware_revision_audit.md`](firmware/docs/firmware_revision_audit.md) · [`firmware_architecture.md`](firmware/docs/firmware_architecture.md) · [`firmware_gpio_mapping.md`](firmware/docs/firmware_gpio_mapping.md) · [`firmware_operation.md`](firmware/docs/firmware_operation.md) · [`firmware_safety_and_limitations.md`](firmware/docs/firmware_safety_and_limitations.md) · [`firmware_variant_comparison.md`](firmware/docs/firmware_variant_comparison.md) · [`FIRMWARE_TECHNICAL_ANALYSIS_FOR_CHATGPT.md`](firmware/docs/FIRMWARE_TECHNICAL_ANALYSIS_FOR_CHATGPT.md) · [`verification_status.md`](firmware/verification/verification_status.md)
- **Procurement & Costs:** [`manufacturing_costs.md`](procurement/Manufacturing_Costs/manufacturing_costs.md) (`₹2,760.72`) · [`fastener_reconciliation.md`](procurement/Component_Order/fastener_reconciliation.md)
- **Project Management:** [`file_inventory.md`](docs/Project_Management/file_inventory.md) · [`remaining_files_and_evidence.md`](docs/Project_Management/remaining_files_and_evidence.md) · [`project_handoff_18.md`](docs/Project_Management/project_handoff_18.md)
- **Media:** [`media/CAD/`](media/CAD/) (exploded GIF, MP4 & stills) · [`media/PCB/`](media/PCB/)
