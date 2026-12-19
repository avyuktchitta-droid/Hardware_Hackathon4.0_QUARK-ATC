# HH4 Automatic Tool Changer — Interactive 3D Digital Twin

**Team Quark — Hardware Hackathon 4.0 (Problem Statement 07)**

An interactive browser-based 3D simulation of the four-position HH4 Automatic Tool Changer built with **Vite 6**, **TypeScript 5.7**, and **Three.js 0.172**, loading the exported Fusion 360 `itration-2` assembly model ([`public/models/atc.glb`](public/models/atc.glb), `7.51 MB`).

> **Scope note:** This app is a **standalone client-side simulation** — it does **not** connect directly to the physical ESP32-C6 over USB Serial or Wi-Fi/WebSocket.

---

## Features & View Modes

- **Simple View:** Interactive 3D orbit viewport with six camera presets (`Isometric`, `Front`, `Scotch Yoke`, `Carousel Top`, `Latch Head`, `ID Reader`), `X-Ray Head` toggle, subsystem callout labels, exploded-view slider (`0–100%`), part click inspector, and animated tool-swap / slot-rearrangement sequences.
- **Usage & Analytics (`src/usageTracker.ts`):** Tracks simulated tool swaps, moves, and pocket usage counts in the browser.
- **Engineering & Firmware (`src/atcSimulation.ts`, `src/slotPlanner.ts`):** Simulated serial-style console mirroring the state machine, interlocks, fault banner, and `STOP` behavior of the ATC controller.

## Key Files

| Path | Role |
|---|---|
| [`index.html`](index.html) | App layout, top bar, viewport HUD, inspector, and control panels |
| [`public/models/atc.glb`](public/models/atc.glb) | Exported 3D assembly mesh (`7.51 MB`) loaded at `/models/atc.glb` |
| [`src/atcData.ts`](src/atcData.ts) | Kinematics (`crankRadius = 39.5 mm`, `zStrokeMm = 77.52 mm`, `magRadius = 55.0 mm`, `latchCloseDeg = -53.5°`), tool definitions, subsystem metadata, camera presets, explode vectors |
| [`src/atcScene.ts`](src/atcScene.ts) | Three.js renderer, lighting, `GLTFLoader`, `OrbitControls`, part picking, explode animation |
| [`src/atcSimulation.ts`](src/atcSimulation.ts) | Simulated ATC state machine, interlocks, sensor evaluation, and queued motion steps |
| [`src/slotPlanner.ts`](src/slotPlanner.ts) | Tool-slot rearrangement planner |
| [`src/usageTracker.ts`](src/usageTracker.ts) | Browser-side swap/cycle usage tracker |
| [`src/main.ts`](src/main.ts) | UI wiring, animation loop, and console bindings |
| [`src/style.css`](src/style.css) | Styling and responsive layout |

---

## Local Setup & Commands

**Prerequisites:** Node.js (LTS recommended) and `npm`.

```bash
cd ATC/digital-twin
npm install
npm run dev
```

Open `http://127.0.0.1:5173` in a WebGL-capable browser.

Other available scripts ([`package.json`](package.json)):

```bash
npm run build     # Type-checks with tsc --noEmit and builds dist/
npm run preview   # Serves the built dist/ bundle at http://127.0.0.1:4173
```

> `node_modules/` and `dist/` are excluded via root [`.gitignore`](../../.gitignore) so the repository stays compact and avoids duplicating the `7.51 MB` `atc.glb` mesh.

---

## Known Alignment Notes (vs. Current Hardware / Rev 3)

- **PCB metadata text:** `src/atcData.ts` still displays the earlier `tool-new` carrier label and `70.25 × 116.1 mm` dimensions; the authoritative current PCB in [`../hardware/Electronics/`](../hardware/Electronics/) is the clean `25`-footprint `tooltool` board (`70.20 × 57.75 mm`, `+12V`).
- **Firmware reference:** Comments and console labels reference the wired USB Serial sketch `HH4_GlyphC6.ino`; the active submission firmware is **Rev 3 `HH4_WiFi_Console`** ([`../firmware/FIRMWARE/Arduino/HH4_WiFi_Console/`](../firmware/FIRMWARE/Arduino/HH4_WiFi_Console/)).
- **Tool-ID bit order:** `src/atcData.ts` stores both physical disk heights (`T1=001, T2=010, T3=100, T4=011`) and firmware `TOOL_FROM_CODE` ordering (`T1=100, T2=010, T3=001, T4=011`).
- **Fonts:** `index.html` loads optional Google Fonts (`Chakra Petch`, `Inter`, `JetBrains Mono`) and falls back to system fonts when offline.
- **No live hardware link:** Motion and telemetry shown in the digital twin are simulated in JavaScript, not read from physical sensors.
