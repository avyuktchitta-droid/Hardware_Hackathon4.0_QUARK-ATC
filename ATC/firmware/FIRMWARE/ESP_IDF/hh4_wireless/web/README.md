# HH4 wireless console — frontend integration draft

Open index.html to inspect the interface. The three files are local and have no CDN dependency. This is a separate frontend; it does not modify the user's USB page. It preserves the two-column industrial panel concept, setup, calibration, editable program/dwell list, cycle, tools and raw console. It is not pixel-identical: the carousel drawing, modal checklists, simulator and some original status details are not yet ported. These remain owed rather than silently removed scope.

## Important current limitation
The ESP32 firmware currently flashed only prints startup. It does NOT serve these files or implement /ws. Consequently this website cannot control that image. No browser execution, network integration, behavior tests or physical machine validation has been performed for this frontend. Do not treat visual inspection as a machine test.

## Required version 1 WebSocket contract
Same-origin /ws, or an explicitly entered controller host when opened as a local file. HTTP page uses ws; HTTPS uses wss. On the isolated intended hotspot, WPA2 protects the radio link; ws itself provides no application-layer encryption. Do not expose this service to an untrusted network.

Browser sends JSON objects:
- `{v:1,type:"auth",token:"..."}`; token is entered by operator and never persisted.
- `{v:1,type:"heartbeat",seq:positiveInteger}` nominally every 250 ms.
- `{v:1,type:"command",id:positiveInteger,text:"STATUS"}`; at most one outstanding.
- `{v:1,type:"stop"}` out of band, including during outstanding command.

Server sends:
- `{v:1,type:"auth",ok:true}` only after authenticating.
- `{v:1,type:"state",state:{mode:"DISARMED",owner:"none",fault:false,busy:false,map:false,calibrated:false,inventory:[null,null,null,null],held:null,pocket:0,reason:""}}`. Mode is DISARMED/BENCH/AUTO; owner is relative to this session: none/self/other. Unknown inventory and held tool are null, not valid-looking zeros. Deliver fresh complete snapshots periodically and before correlated completion; never use cached snapshots after reconnect.
- `{v:1,type:"log",text:"..."}` bounded diagnostic text.
- `{v:1,type:"result",id:1,status:"done"}` only on actual successful completion. failed/rejected include a reason string. Accepted/started do not resolve pending work. A void function returning is not proof of successful execution.

CONTROL ACQUIRE is a broker operation, not a machine command; it must acquire this exact authenticated session. Serial fallback policy remains exclusive and serial STOP bypasses ownership. Server must reject unauthorized, stale, duplicate, malformed, oversized and queued-future motion requests. Server must independently supervise link loss even if page scripts or its HTTP task stall. Frontend staleness detection at 2 seconds is only a UI freshness limit, NOT the commissioned device stopping deadline. Browser background throttling is not evidence of a bounded heartbeat.

Disconnect/stale snapshots abort the browser runner; reconnect never resumes or rearms. Calibration is browser-local text and is uploaded only explicitly. Dwell is host-side elapsed time and pauses on feed hold; an issued move cannot be paused by feed hold. Software STOP transmission is a request, never independently verified physical stopping.

## Outstanding work
Implement and audit matching server, session ownership, authoritative configuration and command results; host assets on ESP; finish original UI parity and simulator; run browser tests for command timeout, rejection, stale state, failed authentication, lost ownership, disconnect during motion and reconnect; run controller policy tests and measured hardware commissioning with drivers initially disconnected. Compile and deployment require separate validation.
