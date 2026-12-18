# Confirmed Fastener Purchase Inventory & CAD Reconciliation

**Project:** HH4 Automatic Tool Changer (Problem Statement 07 — Team Quark)  
**Source of Truth:** Authoritative confirmed **purchased** fastener list vs. `itration-2` CAD notes ([`mechanical_design_context.md`](../../docs/Mechanical_Design/mechanical_design_context.md) §5).

---

## 1. Authoritative Purchased Fasteners

These are the exact confirmed purchased quantities (**10 line items, 115 pieces total**):

| Fastener | Quantity Purchased |
|---|---:|
| M4 screw, 25 mm | 9 |
| M4 × 30 mm SS304 hex-head bolt | 2 |
| M4 SS304 hex nut | 38 |
| M3 × 6 mm SS304 Phillips pan-head screw | 14 |
| M3 screw, 25 mm | 1 |
| M2 × 6 mm SS304 Phillips pan-head screw | 10 |
| M2 SS304 hex nut | 10 |
| M4 bolt, 10 mm | 27 |
| M3, 8 mm standoff | 2 |
| M3 SS304 plain washer, 3.2 × 7 × 0.5 mm | 2 |
| **TOTAL** | **115** |

---

## 2. Separate Comparison Against `itration-2` CAD Assembly Notes

> **Important:** The table below reports **discrepancies noted in `itration-2` CAD documentation separately**. It does **not** modify the authoritative purchased quantities above, and `4 × M4 × 16 mm` bolts are **not** listed as a procurement requirement.

| Fastener / Item | Purchased Qty | CAD Context Notes (`itration-2`) | Discrepancy / Assembly Observation |
|---|---:|---|---|
| **M4 screw, 25 mm** | 9 | 1 crank pin + 2 base/spacer positions (`3` total) | **+6 spare** vs. 3 noted positions; verify thread type vs. self-tapping note. |
| **M4 × 30 mm SS304 hex-head bolt** | 2 | 2 positions | **Match** (`2` purchased vs. `2` noted). |
| **M4 SS304 hex nut** | 38 | 37 positions (`23` drawn + `4` under `A09` + `10` rail lips) | **+1 spare** (`38` purchased vs. `37` noted). |
| **M3 × 6 mm SS304 Phillips pan-head screw** | 14 | 13 positions (motor ears, IR board, NEMA, etc.) | **+1 spare** (`14` purchased vs. `13` noted). |
| **M3 screw, 25 mm** | 1 | Not separately called out in CAD context | **+1 spare** on hand. |
| **M2 × 6 mm SS304 Phillips pan-head screw** | 10 | 10 screws for 5 × D2F-L limit switches (`2` each) | **Match** (3 tool-ID + 2 Z-endpoint switches). |
| **M2 SS304 hex nut** | 10 | 10 nuts for 5 × D2F-L limit switches | **Match**. |
| **M4 bolt, 10 mm** | 27 | `33` drawn in CAD (`51` if `8` rail-bracket + `10` lip-strip bolts are added) | **CAD discrepancy:** `27` purchased vs. `33` drawn (`-6`) or `51` full-bolted (`-24`); confirm gluing vs. bolting plan during physical assembly. |
| **M3, 8 mm standoff** | 2 | 2 standoffs for PCB mounting | **Match**. |
| **M3 SS304 plain washer (3.2 × 7 × 0.5 mm)** | 2 | Not separately itemized in CAD context | **+2 spare** on hand. |

> **Note on CAD Context References to `M4 × 16`:** Older `itration-2` CAD notes mentioned `4 × M4 × 16` for the disc/spider stack (`A05`/`A08`/`A09`). Per project-owner instruction, these are **not** included as a procurement requirement and are not reported as missing. Verify fastener length directly during mechanical assembly against the available purchased stock above.
