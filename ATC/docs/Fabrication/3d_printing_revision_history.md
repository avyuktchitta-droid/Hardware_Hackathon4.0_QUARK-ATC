# 3D Printing Revision History — HH4 Automatic Tool Changer

**Project:** PCB Cupid Hardware Hackathon 4.0 — Problem Statement 07  
**Active STL Directory:** [`../../hardware/Mechanical/3D_Printing/STL/`](../../hardware/Mechanical/3D_Printing/STL/)  
**Revision 1 Archive Status:** Rejected/superseded STLs were removed from the repository during final cleanup; records are preserved below.

> **Architecture & Verification Note:** Consolidating the 3D-printed parts onto two build plates in Revision 2 does **not** alter the underlying mechanical assembly architecture. Physical printing, dimensional fit, and assembly verification are pending and are not claimed from STL exports or quotes alone.

---

## Revision 1 — REJECTED (Superseded)

- **Arrangement:** Four-part STL build-plate layout (plus one combined 4-quadrant composite `PART-ALLL.stl`).
- **Files:**
  - `PART-1-HH.stl` (38.89 g, ₹450.40) — removed *(superseded)*
  - `PART-2-HH.stl` (37.33 g, ₹432.36) — removed *(superseded)*
  - `PART-3-HH.stl` (38.81 g, ₹449.49) — removed *(superseded)*
  - `PART-4-HH.stl` (47.53 g, ₹550.46) — removed *(superseded)*
  - `PART-ALLL.stl` (87,542 triangles; exact union of `PART-1-HH.stl` through `PART-4-HH.stl`) — removed *(superseded)*
- **Total Weight:** 162.56 g
- **Total Cost:** ₹1,882.71 (combined manufacturing cost with laser cutting was ₹2,732.94 — **SUPERSEDED**)
- **Status:** **REJECTED**
- **Technical Rejection Reason:** Unspecified (to be recorded once confirmed by the project owner).

---

## Revision 2 — CURRENT REPLACEMENT FILES

- **Arrangement:** Two replacement multi-part STL build plates.
- **Files:**
  - [`ATC_revised_print_01_mechanical_parts.stl`](../../hardware/Mechanical/3D_Printing/STL/ATC_revised_print_01_mechanical_parts.stl) (original filename: `T-T hogaya mera 1.stl`)
    - Weight: 79.54 g | Printing cost: ₹921.31
    - Geometry summary: 64,660 triangles, 30 shells, 161.86 × 164.48 × 36.7 mm, 82.46 cm³ — contains the structural/drive/sensor printed parts (`P09` ID tower + layers, `P12` crank, `P18a`/`P18b` Z-switch clamps, `P14`/`P25` brackets, `P03` motor hub, `P10` IR post, 4 × `P01` spacers, 3 × `P23` tilt pads, 4 × `P20` feet, and small hardware parts).
  - [`ATC_revised_print_02_head_and_tools.stl`](../../hardware/Mechanical/3D_Printing/STL/ATC_revised_print_02_head_and_tools.stl) (original filename: `T-T hogaya mera 2.stl`)
    - Weight: 85.40 g | Printing cost: ₹989.18
    - Geometry summary: 69,118 triangles, 9 shells, 123.78 × 85.48 × 70.9 mm, 89.08 cm³ — contains the `P15` head (31.50 cm³) and 4 upright dummy tool holders (`P05-T1`–`T4`, 70.9 mm tall with internal 8.4 × 8.4 × 60 mm cores).
- **Total Weight:** 164.94 g
- **Total Cost:** ₹1,910.49 (combined current manufacturing cost with ₹850.23 laser cutting: **₹2,760.72**)
- **Status:** **CURRENT REPLACEMENT FILES** (physical fabrication and testing not yet confirmed).
