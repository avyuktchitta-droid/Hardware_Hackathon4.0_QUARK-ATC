# Automatic Tool Changer — Electronics and PCB Guide

**Project:** PS07 tabletop automatic tool changer  
**Document date:** 17 December 2026  
**Inputs reviewed:** the supplied final schematic and PCB-layout screenshots, the earlier project handoff, and the user’s subsequent 12 V correction  
**Configuration in these screenshots:** Glyph ESP32-C6, one 28BYJ-48 and ULN2003 driver, one NEMA 17 and A4988 carrier, one MG90S servo, five limit-switch inputs and one IR sensor input.

> **12 V, 2 A & Clean `tooltool` KiCad Revision (`2026-12-19`):** Confirmed supply is **`12 V, 2 A`** on `J1` (feeding `A4988` `VMOT`, `J12` `Extra 12V`, and `MP1584` `5.0 V` buck). The active native KiCad project in [`hardware/Electronics/`](../../hardware/Electronics/) uses the **clean `25`-footprint, `70.20 × 57.75 mm` `tooltool.kicad_pcb`** (`484,043 B`) and **`tooltool.kicad_sch`**, both synchronised on **`+12V`** (zero `24 V` references remain in `.kicad_sch`, `.kicad_pcb`, or `.kicad_pro`). A **10-file Gerber/drill set** is now present in [`hardware/Electronics/gerbers/`](../../hardware/Electronics/gerbers/) matching the `70.20 × 57.75 mm` geometry, `52` vias, and drill counts (exported `2026-12-17`, so embedded copper attributes still list `%TO.N,+24V*%` until re-exported). A physical bare green `tooltool` PCB is shown in [`media/project/pcb.jpeg`](../../media/project/pcb.jpeg), and a `9.66 MB` STEP export is in [`media/PCB/pcb_step.step`](../../media/PCB/pcb_step.step).
>
> **Important status:** Native KiCad files (`tooltool.{kicad_pro,kicad_sch,kicad_pcb}`), Gerbers, PCB STEP, and bare board photo are present. KiCad ERC/DRC (`kicad-cli` unavailable here), clean `+12V` Gerber metadata re-export, soldering, and electrical bring-up tests remain **PENDING**.

## 1. What the electronics do

The ESP32-C6 coordinates a miniature tool-changing mechanism. It sends four control signals to the ULN2003 to turn the 28BYJ-48 magazine motor; STEP, DIR and EN signals to the A4988 to move the NEMA-driven lift; and a PWM signal to the MG90S to operate the holder lock. The five mechanical switches provide digital inputs. One IR module provides one additional digital input. The microcontroller reads these inputs and uses software to sequence motion and handle faults.

The PCB is a **carrier and distribution board**: the Glyph, MP1584 buck module and A4988 carrier are represented as modules or sockets. It does not implement a bare ESP32, buck converter, servo controller or A4988 integrated circuit from scratch. The ULN2003 is connected by an external six-pin header.

### System overview

```mermaid
flowchart LR
    P[12 V adapter] --> A[A4988 lift driver]
    P --> B[MP1584 buck]
    B -->|5 V| U[ULN2003 and 28BYJ]
    B -->|5 V| S[MG90S servo]
    USB[USB-C power/data] --> M[Glyph ESP32-C6]
    M -->|control| A
    M -->|control| U
    M -->|PWM| S
    I[5 switches and 1 IR] --> M
```

All signal-connected sections share a **common ground**. The Glyph is powered separately through its USB-C socket in the shown schematic: its pin labelled `USB` is marked not connected. The 5 V buck output is **not** connected to the Glyph's USB/5 V header in this drawing. The 12 V adapter is still needed for the A4988 and, through the buck, the servo and ULN2003.

## 2. Important limitation of one IR sensor

The schematic provides **one IR signal: `Data_IR` on J2**. It does not establish where that sensor is mounted or what it detects. Record its actual role before completing the firmware:

- If it detects **carousel index holes**, it is not also an independent pocket-presence detector at a separate position.
- If it detects **tool/holder presence**, a separate method is needed to independently verify carousel alignment unless the actual mechanism provides one.
- A switch might provide one of these functions if it is physically mounted and wired for it; confirm this in the five-switch role table below.

Two ID switches can identify a holder's two-bit code, but an unactuated pair may also read `00` for an empty pocket. If `00` represents a valid holder, the machine needs an independent, verified presence method to distinguish that holder from an empty pocket. Similarly, a pocket becoming empty after lifting does not by itself prove the holder is secure in the spindle. Confirm the actual sensor arrangement and adjust the claimed fault detection accordingly.

## 3. Power architecture

| Rail / net | Source in shown circuit | Loads / purpose |
|---|---|---|
| `+12V` | External 12 V, 2 A adapter through J1 | A4988 `VMOT`, MP1584 input and extra 12 V output J12 |
| `+5V` | MP1584 buck output | ULN2003 supply at J9 and MG90S supply at J10 |
| `+3.3V` | Glyph onboard regulator, when Glyph powered | Five switch pull-ups, IR connector J2, A4988 logic and configuration |
| `GND` | Shared ground | Common reference/return for USB-powered Glyph, 12 V input, buck, motors and sensors |

### 3.1 J1: external adapter input (updated net names)

| J1 schematic pin | Net |
|---:|---|
| 1 | `+12V` |
| 2 | `GND` |

The panel-mount DC jack can be wired to J1. **VERIFY** the jack's centre/sleeve contacts and the adapter's polarity with a multimeter; do not infer polarity from the plug shape. Verify connector current rating and mechanical fit. A laptop charger is not automatically a suitable 12 V source.

**The screenshot does not visibly show a fuse, reverse-polarity protection or physical input power switch.** Select appropriate rated protection/disconnect for the actual adapter, wiring, circuit and measured load. Include these externally or revise the design; do not claim they are installed just because they are recommended here. With USB power separate, plan shutdown of both power sources.

### 3.2 MP1: MP1584 buck module

The schematic names the buck module MP1. For the revised design, its input is connected across `+12V` and `GND`; its output is connected across `+5V` and `GND`. The supplied screenshot still calls the input net `+24V`. The symbol shows paired pins for each rail. **VERIFY the actual module's pad order, duplicate-pad connections, footprint geometry and polarity.** The screenshot alone cannot prove the symbol matches the physical module.

1. Before attaching the 5 V loads, use a suitable current-limited supply if available and adjust/measure the buck output at **5.0 V**.
2. Measure the output under expected combined servo and carousel load. Check voltage droop and module temperature.
3. Confirm the input voltage rating of the **complete buck module**, not only the converter IC, including its input capacitors and real transients.

The MP1584 IC specifies a 4.5–28 V operating input range, so a regulated nominal 12 V input is within the IC’s stated range. This alone does not verify the complete module: check its component ratings, the adapter’s actual no-load voltage and voltage transients. The 12 V adapter’s current rating does not establish how much 5 V current the buck can deliver; verify conversion, peak load, thermal performance and supply droop with the actual components.

### 3.3 Ground and board power

The C6 uses its USB-C connector for its own power in the shown design. The ground of the 12 V supply, buck output, motor drivers, servo, sensors and C6 must be connected as shown. Route motor and servo return current so it does not unnecessarily share thin signal-ground paths. Do not connect the buck's 5 V positive rail to the Glyph's USB/5 V header while a USB source is present unless a verified power-path circuit permits it. Never connect 12 V to `+5V`, `+3.3V` or an ESP32 GPIO.

## 4. Glyph C6 pin assignments

The physical pin numbers below refer to the **28-position numbering in the pinout image supplied earlier**, not GPIO numbers in code. The latest schematic uses `C1` as the reference for the Glyph module; it is **not a capacitor**.

| Net / purpose | Glyph label in schematic | GPIO for code | Physical pin in supplied pinout |
|---|---|---:|---:|
| ULN2003 `IN1` | D18 | 18 | 20 |
| ULN2003 `IN2` | D19 | 19 | 21 |
| ULN2003 `IN3` | D20 | 20 | 22 |
| ULN2003 `IN4` | SCK | 21 | 23 |
| A4988 `STEP` | MO / MOSI | 22 | 24 |
| A4988 `DIR` | MI / MISO | 23 | 25 |
| A4988 `EN` | D7 | 7 | 8 |
| Servo `PWM` | D6 | 6 | 7 |
| `Limit1` | A3 | 3 | 3 |
| `Limit2` | A2 | 2 | 4 |
| `Limit3` | A1 | 1 | 5 |
| `Limit4` | A0 | 0 | 6 |
| `Limit5` | D14 | 14 | 18 |
| `Data_IR` | SDA | 4 | 2 |
| Expansion `Ex1` | D9 | 9 | 17 |
| Expansion `Ex2` | D15 | 15 | 19 |
| Expansion `Ex3` | SCL | 5 | 1 |
| Expansion `Ex4` | D8 | 8 | 9 |
| UART0 `TX` | TX | 16 | 27; marked no-connect |
| UART0 `RX` | RX | 17 | 26; marked no-connect |

The labels SDA, SCL, SCK, MO and MI are **alternate uses of the same GPIOs**, not additional independent pins. This circuit uses SDA as IR data and SCK/MO/MI as motor-control signals; the default I²C/SPI functions cannot simultaneously use those pins without a revised assignment. RX and TX refer to UART-labelled GPIOs; the Glyph can use native USB Serial/JTAG separately, depending on firmware configuration.

### Special pins

The schematic connects one Glyph `3V3` output to `+3.3V` and GND connections to common ground. Other `3V3`, `RST`, `BAT`, `USB`, `RX` and `TX` are marked not connected. Power the development board by its USB-C connector as described above; do not permanently tie RST or BAT to ground. Confirm the actual symbol, header order and board orientation against your physical Glyph and the PCB footprint before insertion.

### GPIO4, GPIO14 and expansion caution

- **GPIO4 / SDA:** on ESP32-C6 it is a strapping pin whose sampled state relates to SDIO timing. The boot-mode selection discussed by Espressif uses GPIO8 and GPIO9. GPIO4 can be a digital IR input after reset, but verify its voltage and connected module behaviour at startup and when either device is unpowered. It is no longer available as the default I²C SDA in this assignment.
- **GPIO14 / D14:** exposed as a GPIO. It is associated with an onboard LED on Glyph C6 board definitions; verify the actual board revision and whether its LED circuit affects the `Limit5` pull-up. Measure the GPIO HIGH and LOW levels with the switch open and pressed.
- **J3 expansion Ex1–Ex4:** the exposed GPIO9, GPIO15, GPIO5 and GPIO8 are strapping pins. They are not ordinary unrestricted spare inputs. GPIO8/GPIO9 affect boot-mode selection; loading them at power-up or reset can interfere with normal boot. GPIO9 is also associated with the BOOT function. Leave these disconnected unless a compatible circuit and startup behaviour have been checked. Do not drive them above 3.3 V.
- **GPIO0 / A0:** verify the Glyph battery-measurement configuration or solder jumper before using `Limit4`.

## 5. Connector-by-connector wiring

**The tables transcribe the schematic symbol pin numbers.** Match each number to the actual physical pad and verify keyed connector orientation on the final PCB. Schematic pin names, footprint pad numbering and a module's silkscreen are not necessarily the same.

### J2 — IR sensor

| J2 pin | Net |
|---:|---|
| 1 | `Data_IR` → Glyph GPIO4 |
| 2 | `GND` |
| 3 | `+3.3V` |

The selected IR module is not identified in the screenshots. Confirm its voltage range, signal output type, pin order, logic polarity, detection range and behaviour at 3.3 V. If it requires 5 V or outputs a 5 V signal, the circuit must be revised with a suitable supply and signal interface. A resistor value cannot be selected confidently without knowing the output topology. Do not apply 5 V directly to GPIO4.

### Limit switch connectors

| Connector | Pin 1: signal | Glyph GPIO | Pin 2 |
|---|---|---:|---|
| J5 | `Limit1` | 3 | GND |
| J6 | `Limit2` | 2 | GND |
| J7 | `Limit3` | 1 | GND |
| J8 | `Limit4` | 0 | GND |
| J13 | `Limit5` | 14 | GND |

Each signal is pulled up to 3.3 V through its own **10 kΩ resistor R1–R5**. The schematic describes a normally-open switch: wire the actual switch's `NO` to signal and `COM` to ground; leave the switch's `NC` unconnected for this implementation. Open gives HIGH; pressed gives LOW. Contact bounce needs firmware debouncing.

A broken or unplugged wire looks like an unpressed normally-open switch. Do not treat this arrangement alone as wire-fault detection. Add bounded motion, timeouts and checks for expected switch transitions.

**Record the actual roles; the screenshot does not assign them:**

| Net | Actual mechanical role — fill in after wiring |
|---|---|
| `Limit1` | To be confirmed |
| `Limit2` | To be confirmed |
| `Limit3` | To be confirmed |
| `Limit4` | To be confirmed |
| `Limit5` | To be confirmed |

Earlier planning proposed two holder-ID switches and two lift endpoint switches; the fifth switch's role must be confirmed. Do not assume the label numbers establish those roles.

### J9 — ULN2003 module connector

| J9 pin | Net | ULN2003 connection |
|---:|---|---|
| 1 | `+5V` | Module motor supply positive |
| 2 | `IN1` | IN1 |
| 3 | `IN2` | IN2 |
| 4 | `IN3` | IN3 |
| 5 | `IN4` | IN4 |
| 6 | `GND` | Module motor supply ground |

Verify the actual ULN2003 board's six-pin wiring: some boards separate their power pins and four signal pins, so J9 is a **wiring harness**, not necessarily a direct plug-on header. The 28BYJ-48 motor plugs into its ULN2003 module. Confirm the actual motor is the 5 V version and the module responds reliably to the C6's 3.3 V logic. The MCU supplies control signals, not coil current.

### J10 — MG90S servo connector

| J10 pin | Net |
|---:|---|
| 1 | `PWM` → GPIO6 |
| 2 | `+5V` |
| 3 | `GND` |

Confirm the servo plug's **actual wire order against the numbered PCB pads** before insertion. Do not assume the colour or orientation from a generic part. The servo's 5 V supply is the buck rail; its signal is generated by the C6. Verify that the servo accepts the C6's 3.3 V signal and that the buck can supply the required starting and load current. Configure a servo-compatible hardware-timed signal and calibrate travel so the linkage does not stall at its stops.

A second 220 µF capacitor across `+5V` and GND near the servo connector was discussed previously, but it is **not visible in the supplied schematic**. It is optional bulk support and does not fix an undersized supply.

### J11 — NEMA 17 motor connector

| J11 pin | Net | Meaning |
|---:|---|---|
| 1 | `2B` | Coil pair 2 |
| 2 | `2A` | Coil pair 2 |
| 3 | `1A` | Coil pair 1 |
| 4 | `1B` | Coil pair 1 |

With all power disconnected, use a meter to identify the motor's two coil pairs. One pair goes to 1A/1B, the other to 2A/2B. Check the actual connector orientation and pad numbers. Never connect or disconnect the motor while the A4988 is powered.

### J12 — extra 12 V output (“Extra 12V” in latest schematic screenshot)

| J12 pin | Net |
|---:|---|
| 1 | `+12V` |
| 2 | `GND` |

With the specified 12 V, 2 A adapter, this connector carries **12 V, not 5 V** (labeled “Extra 12V” in `tooltool.kicad_sch` and `pcb_schematic_reference.jpeg`). Its intended external load is not stated. Leave it unused unless its load, connector current rating, wiring, polarity and input protection have been checked. Do not plug the servo or 5 V stepper module into it.

### J3 — expansion connector

| J3 pin | Net | Glyph pin |
|---:|---|---|
| 1 | `Ex1` | GPIO9 / D9 |
| 2 | `Ex2` | GPIO15 / D15 |
| 3 | `Ex3` | GPIO5 / SCL |
| 4 | `Ex4` | GPIO8 / D8 |

All four signals involve ESP32-C6 strapping pins. The shown header provides **no dedicated power or ground pins**. A module must not be connected until its logic voltage, ground return and power-up impact are understood. GPIO8/GPIO9 should not be forced into boot-incompatible states. Do not assume these expansion pins are safe for arbitrary sensors.

## 6. J4 — A4988 lift driver

The table assumes the generic two-row J4 symbol and the actual A4988 carrier line up as intended in the screenshots. **VERIFY J4's assigned footprint pad numbering, carrier orientation and physical silkscreen with the real driver** before applying power. Accidentally reversing or offsetting the module can connect 12 V to logic or outputs.

| J4 schematic pin | Intended A4988 pin | Shown connection |
|---:|---|---|
| 1 | `EN` | `EN` from GPIO7; R6 10 kΩ pull-up to 3.3 V |
| 2 | `MS1` | 3.3 V |
| 3 | `MS2` | 3.3 V |
| 4 | `MS3` | GND |
| 5 | `RESET` | 3.3 V |
| 6 | `SLEEP` | 3.3 V |
| 7 | `STEP` | GPIO22 |
| 8 | `DIR` | GPIO23 |
| 9 | Logic GND | GND |
| 10 | `VDD` | 3.3 V |
| 11 | `1B` | J11 pin 4 |
| 12 | `1A` | J11 pin 3 |
| 13 | `2A` | J11 pin 2 |
| 14 | `2B` | J11 pin 1 |
| 15 | Motor GND | GND |
| 16 | `VMOT` | +12 V |

Standard A4988 1/8 microstep setting is `MS1=HIGH`, `MS2=HIGH`, `MS3=LOW`; the drawing connects these accordingly **if the physical mapping matches**. One STEP pulse advances the driver's commanded microstep. Command counts are not measured position: the motor can skip steps. Direction and mechanical endpoints require calibration.

### C3 — motor supply capacitor

C3 is labelled **220 µF, 50 V** across VMOT / 12 V and motor GND. Place the actual electrolytic as close as practical to the A4988 carrier's VMOT/GND pins. Positive to 12 V, negative to GND. Use a polarised footprint and verify markings. This capacitor reduces voltage spikes; it does not eliminate all transients. A standard Pololu A4988 carrier recommends at least 47 µF close to VMOT/GND.

### Enable, reset and supply sequencing

For standard A4988 operation, EN is active low: low enables its outputs, high disables them. The 10 kΩ `R6` pull-up drives EN high only while the **3.3 V rail is present**. It does not guarantee a safe state if the 12 V motor rail is present while the Glyph is unpowered. An unpowered control/driver interface may also be back-powered through signal pins. Design and verify a proper power-sequencing/interlock arrangement before operation. Do not describe the existing pull-up as a complete power-loss safety circuit.

The proposed lift may move under gravity when outputs are disabled or power is lost. Provide mechanical support/retention for setup and servicing; do not rely only on motor holding torque.

### Set the current limit before running

“NEMA 17” describes a mounting size, not a current or coil-voltage rating. Obtain the actual motor's **rated current per phase** and identify the current-sense resistor and design of the actual A4988 carrier. For a compatible standard A4988 design, Pololu gives `I_limit = Vref / (8 × R_sense)`, but the real carrier's resistor and formula must be checked before applying it. Start with a suitably low limit and verify motor motion, driver temperature and cooling. The power-supply current is not generally equal to coil current. Do not apply arbitrary potentiometer settings.

## 7. Power, control and GPIO summary

| Device | Motor / module supply | Controller signal |
|---|---|---|
| NEMA 17 + A4988 | A4988 `VMOT`: proposed 12 V; `VDD`: 3.3 V | STEP GPIO22, DIR GPIO23, EN GPIO7 |
| 28BYJ-48 + ULN2003 | Proposed 5 V to ULN2003 module | GPIO18–21 |
| MG90S | Proposed regulated 5 V | GPIO6 PWM |
| Five switches | No separate powered module; each input has 10 kΩ pull-up to 3.3 V | GPIO3, 2, 1, 0, 14 |
| IR sensor | 3.3 V only if actual module supports it | GPIO4 |

The A4988’s **12 V motor supply is not automatically the NEMA coil’s rated voltage**. The driver actively limits phase current. Lowering the driver supply from 24 V may change the speed or torque available under load; test the real lift at the selected current and speed. All motor voltages and current ratings are conditional on checking actual parts and measurements.

## 8. Firmware behaviour and interface

A state machine is recommended, whether or not FreeRTOS tasks are used: safe initialisation → establish lift position → discover/choose magazine position → select → move → lock → verify available sensor evidence → return → fault state as appropriate. Define exact switch roles and IR placement before coding the sequence. Keep the lift supported while calibrating. Never blindly home a Scotch-yoke mechanism whose allowed crank arc or held-tool state is unknown.

For the five normally-open switches, inputs are active LOW. Configure input modes and debounce in firmware. For the IR, determine active level and sample quickly enough not to miss a passing index if the IR is used for indexing. Apply motion timeouts and check expected endpoint transitions; do not rely solely on commanded step counts.

All five switch inputs plus IR and motor signals need separate GPIOs in the shown mapping. `Ex1`–`Ex4` are not substitute free pins without a boot-state assessment. Serial logging through USB requires a **USB data cable**, not a power-only cable, and the chosen firmware must configure the correct USB console.

## 9. PCB layout and fabrication checks

The PCB screenshot shows a routed board with a Glyph footprint, MP1584 region, A4988 socket, connectors, surface-mount resistors, copper pours and mounting holes. It does **not** allow reliable measurement of trace width, copper-layer connectivity, clearances, drill sizes, physical pad numbering, 3D fit or zone-net assignments.

Before fabrication:

1. Open the real KiCad project; run ERC and PCB DRC, inspect every reported issue, and refill zones before checking/export. Screenshots do not prove these checks passed.
2. Print the footprints at 1:1 and physically check the Glyph, MP1584 and A4988 modules; identify each pad by component silkscreen and board footprint number. Pay special attention to J4 module rotation/mirroring and buck IN/OUT polarity.
3. Verify connector numbers and keying for J2, J5–J13, motor wires and the servo plug. Make pin 1 and supply polarity obvious on silkscreen.
4. Check copper track widths, via current capacity and connector ratings against **measured and expected current, copper thickness and acceptable heating**. Inspect the 12 V, 5 V and motor paths in particular. Use appropriate power wiring rather than relying on loose signal jumpers for motor current.
5. Inspect both copper-zone net assignments, clearances, islands and edge clearances. Ensure the 12 V and 5 V rails are not accidentally shorted and no mounting screw/hardware shorts exposed copper. Confirm ground paths and VMOT capacitor placement.
6. Check space for the USB-C plug, buck trimmer, A4988 adjustment potentiometer/heatsink and module removal; route cables with strain relief away from the moving yoke.
7. Confirm whether a physical disconnect, fuse, reverse-polarity protection and any required level shifters are included off-board or in a board revision. These are not visibly established by the screenshots.

## 10. First power-up and test record

**Power off and mechanically support the lift before making or changing any connection.** Use dummy tools and keep hands clear of the moving mechanism.

1. **Visual and continuity check:** with modules and supplies disconnected, inspect solder bridges; check the intended 12 V, 5 V, 3.3 V and GND nets against the actual netlist and component datasheets. Check that the rails are not shorted together. Capacitors and semiconductors can affect resistance readings; investigate rather than declaring pass from a single reading.
2. **Check 12 V source and input:** verify jack and adapter polarity, actual no-load voltage, protection and buck/module voltage ratings. If the 12 V-to-buck margin is not established, do not connect it; use a suitable bench supply for isolated tests.
3. **Test the buck separately:** disconnect 5 V loads; adjust to 5.0 V; then test with a suitable load and measure rail stability and temperature.
4. **Test the Glyph and inputs:** power C6 from USB-C; check 3.3 V and five switch transitions. Confirm GPIO0, GPIO14 and GPIO4 behaviour and test IR output voltage, polarity and both startup states. Keep A4988 motor supply disconnected until sequencing is understood.
5. **Test servo and ULN2003 separately:** connect their 5 V supply and ground correctly, limit travel, run unloaded first, and watch for supply droop or resets.
6. **Test A4988 separately:** verify physical orientation and VMOT capacitor, identify the motor coils, set current limit for the actual carrier and motor, and use a suitably guarded supported mechanism. Confirm both supplies and enable sequencing before running. Never connect/disconnect the motor while powered.
7. **Integrate and measure:** test lift endpoints, tool-holder engagement, carousel positioning and the actual IR role. Record success/failure over repeated cycles and injected faults. Do not claim independent retention verification unless the actual sensors test it.

| Check | Measured result / notes |
|---|---|
| Adapter voltage and polarity | |
| Buck output unloaded / under load | |
| NEMA rated current and carrier sense resistor | |
| A4988 Vref / confirmed current setting | |
| `Limit1`–`Limit5` physical roles and HIGH/LOW readings | |
| IR module model, role and output levels | |
| Module pad mapping / footprint checks | |
| Power sequencing and lift support | |
| ERC / DRC results, date and unresolved items | |
| Repeated change results and observed failures | |

## Reference documentation

- [PCB Cupid Glyph C6 pinout and schematic links](https://github.com/pcbcupid/pcbcupid-docs/blob/main/documentation/modules/glyph/glyph-esp32c6/glyphc6-pinouts.mdx)
- [Espressif ESP32-C6 GPIO documentation](https://docs.espressif.com/projects/esp-idf/en/latest/esp32c6/api-reference/peripherals/gpio.html)
- [Espressif ESP32-C6 hardware design and boot strapping](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32c6/schematic-checklist.html)
- [Pololu A4988 carrier: wiring, microstepping, capacitor and current limiting](https://www.pololu.com/product/1182). Use as a reference, not as proof that an unidentified clone has identical ratings or pad order.
- [Monolithic Power MP1584 datasheet](https://www.monolithicpower.com/en/documentview/productdocument/index/version/2/document_type/Datasheet/lang/en/sku/MP1584EN-LF-Z/document_id/204/). The actual buck module can have different component limits.
