# HH4 wireless implementation — in progress

## Current state
The machine service, GPIO/timer/UART adapter, wiring header and configuration were copied from the existing HH4 ESP-IDF project into this separate project. Original reference files remain unchanged. A bounded transport-neutral command submission API has been added. No Wi-Fi server or web console has been implemented yet. The generated startup still only prints its initial message; the copied machine adapter is not started. The project compiled and flashed to the detected ESP32-C6 on COM7. A 10-second capture identified hh4_wireless, ELF digest prefix 41aab2ed1, and printed `app: firmware started` without a detected runtime fault. This establishes only startup: the machine adapter is not called and wireless features are absent. No motion commands were sent. The detected device has 4 MB flash while this image uses a 2 MB header.

## Intended operation
The controller will host an offline console on a password-protected Wi-Fi hotspot at 192.168.4.1. One authenticated browser will control the machine. Lost control ownership or heartbeat must fault the machine, retain existing AUTO Z hold and latch commands, invalidate inferred inventory, and never resume automatically. Browser STOP is not a safety-rated emergency stop. Independent power and physical machine safeguards are required.

## Source organization
- services/machine.c: imported command parsing, RAM calibration and motion sequencing.
- interfaces/machine_port.h: portable hardware/timing contract.
- interfaces/control_link.h: bounded non-blocking command ingress; acceptance is not completion.
- platforms/esp32/machine_port.c: imported single actuator owner, input monitor, queues, GPIO, timer and UART tasks.
- configs/app_config.h: original user-supplied pin numbers and resource bounds.
- bsp/hh4_wiring.h: active-low switch and enable facts from the supplied sketch.

## Wiring
Magazine GPIO18/19/20/21; STEP22; DIR23; open-drain active-low enable7; latch6; ID MSB-to-LSB3/2/1; TOP0; BOTTOM14; IR4. Switches use pull-ups, IR does not. These come from the user's sketch, not inferred devkit expansion wiring. Powered-driver electrical compatibility and physical output behavior remain unverified.

## Dual-laptop implementation progress
A portable exclusive-owner policy now exists in services/control_owner.c. UART ingress recognizes CONTROL SERIAL to acquire unowned idle control and CONTROL TAKEOVER to request cancellation of a Wi-Fi owner before granting serial authority on fault entry. STOP bypasses ownership. Read-only commands do not require ownership, but are still rejected while busy. Wait cancellation now preserves the asynchronous fault reason instead of always reporting a timer failure. These changes passed syntax checking only; they are not deployed and ownership concurrency has not been behavior-tested. Wireless transport identity/session handling is not yet integrated; the current control_link_submit entry must not be exposed to network clients because it still enters the serial-authority path. The startup remains inactive, so these commands are not available on the currently flashed image.

## Validation still owed
Command parity with the original sketch, response/protocol completion semantics, session ownership, link-loss cancellation, safe reset levels, waveform timing under Wi-Fi load, memory budget and complete browser workflow. Calibration remains unset and RAM-only. No simulated values may be used as machine calibration.

Build using the project's Build only action; flash only after explicit deployment approval, with actuators disconnected or independently supported. Host tests and hardware measurements are separate from compilation.
