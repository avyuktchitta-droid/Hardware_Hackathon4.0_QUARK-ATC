# Dual transport behavior contract

## Evidence
The supplied sketch defines all machine commands and the user-supplied wiring. The image in sources is a serial terminal screenshot, not a wiring schematic. The existing installed image was observed printing only startup (ELF prefix 41aab2ed1). COM7 was detected as ESP32-C6 with 4 MB flash; the latest monitor attempt failed with access denied, not an empty working UART capture.

## Commands and initial state
Boot disarmed, calibration unset, inventory invalid, held tool unknown. HELP/PINS/STATUS/READ/CONFIG/LIST are diagnostics. WATCH changes subscription. SET configures RAM-only IR, MAG, MAG_US, ZDIR, Z, Z_US and LATCH values with original validated ranges. ARM BENCH and ARM AUTO CONFIRM require explicit operator action; AUTO needs calibration. DISARM CONFIRM releases Z hold after physical support; RECOVER CONFIRM clears fault without moving or releasing retained outputs. STOP cancels and invalidates inferred inventory; AUTO retains commanded Z hold and latch. BENCH supports MAG JOG/TRACE/OFF, Z JOG, LATCH US/OPEN/CLOSE/OFF and OUT with drivers disconnected. AUTO supports INIT, SCAN, Z HOME CONFIRM, GOTO, RESET MAP, PICK, RETURN, TRANSFER and CHANGE with original endpoint, optical and tool-ID checks.

## Authority
NONE, SERIAL, WIFI, TAKEOVER_PENDING. Acquisition is explicit and idle only; one executable operation can be outstanding. STOP from serial bypasses authority and busy gates. Nonowner mutation is rejected. Explicit serial takeover revokes Wi-Fi, requests STOP and discards stale work; grant occurs only after controller fault acknowledgement. Recovery and rearming are separate actions. Terminal closure cannot be reliably detected by UART and must not be fabricated as a disconnect event.

## Browser
Preserve supplied setup, calibration text, tool map, carousel, program editing, local persistence, simulator, logs, confirmations, dwell and hold. Program advances only on successful completion, not acknowledgement. Hold pauses between moves/during dwell, never an issued move. Loss of owner/freshness/link aborts local sequencing; reconnect never replays, resumes or rearms. Full original HTML is present in the chat but no local HTML reference was found. Reconstructed assets currently omit simulator, carousel and full modal checklist parity: PROVISIONAL UI-equivalence assumption; comparison against supplied UI remains open.

## Timing and commissioning
Original rates and timeouts are reference behavior, not commissioned mechanical limits. Hardware motion remains inhibited in the new implementation until independent safety validation and link-loss stopping requirements are established. UI freshness timeout is not a device safety deadline. Host logic, compilation, network interoperability and physical waveform evidence are independent.
