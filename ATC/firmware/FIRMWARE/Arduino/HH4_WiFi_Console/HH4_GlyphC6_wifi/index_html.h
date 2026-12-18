#pragma once
#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"HH4_CONSOLE(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>HH4 Wi-Fi Tool Changer</title>
<style>
:root{
  --plate:#cdd0ca; --recess:#b7bbb3; --ink:#1b1e22; --ink2:#4a4f55; --rule:#8b9087; --hi:#e8eae4;
  --lcd:#10130e; --phos:#d3e6ad; --phos2:#7f9068; --amber:#ffb000; --alarm:#ff5a47; --cyan:#7fd4e8;
  --go:#2f8f4e; --hold:#e3a500; --stop:#d62a1f;
  --label:"Bahnschrift","DIN Alternate","Arial Narrow","Roboto Condensed",system-ui,sans-serif;
  --mono:ui-monospace,"Cascadia Mono","SF Mono",Menlo,Consolas,"Liberation Mono",monospace;
}
*{box-sizing:border-box}
[hidden]{display:none!important}
html{color-scheme:light}
body{margin:0;background:var(--plate);
  background-image:repeating-linear-gradient(90deg,rgba(255,255,255,.07) 0 1px,transparent 1px 4px);
  color:var(--ink);font:15px/1.4 var(--label)}
.wrap{max-width:1280px;margin:0 auto;padding:0 18px 40px}

/* nameplate */
.plate{display:flex;align-items:center;gap:22px;flex-wrap:wrap;padding:16px 0 14px;border-bottom:2px solid var(--ink)}
.brand{display:flex;flex-direction:column;line-height:1.05}
.brand b{font-size:30px;font-weight:700;letter-spacing:.01em}
.brand span{font-size:14px;color:var(--ink2)}
.lamps{display:flex;gap:18px;margin-left:auto;flex-wrap:wrap}
.lamp{display:inline-flex;align-items:center;gap:7px;font-size:14px}
.lamp i{width:13px;height:13px;border-radius:50%;background:#70746c;box-shadow:inset 0 1px 2px rgba(0,0,0,.55),0 1px 0 var(--hi)}
.lamp.on i{background:#3ddc6b;box-shadow:0 0 9px #3ddc6b,inset 0 1px 1px rgba(255,255,255,.5)}
.lamp.warn.on i{background:#ffb000;box-shadow:0 0 9px #ffb000,inset 0 1px 1px rgba(255,255,255,.5)}
.lamp.bad.on i{background:#ff3b2a;box-shadow:0 0 9px #ff3b2a,inset 0 1px 1px rgba(255,255,255,.5)}
.conn{display:flex;gap:8px;align-items:center}
.estop{width:92px;height:92px;border-radius:50%;border:7px solid #f2c200;cursor:pointer;color:#fff;
  font:700 15px var(--label);letter-spacing:.03em;
  background:radial-gradient(circle at 35% 28%,#ff7466,#d62a1f 55%,#98170f);
  box-shadow:0 0 0 3px var(--ink),0 5px 0 3px var(--ink),inset 0 -4px 6px rgba(0,0,0,.35)}
.estop:active{transform:translateY(3px);box-shadow:0 0 0 3px var(--ink),0 2px 0 3px var(--ink),inset 0 -4px 6px rgba(0,0,0,.35)}
.estop:disabled{filter:grayscale(.8) brightness(.8);cursor:not-allowed}

/* keycaps */
button{font:600 14px var(--label);color:var(--ink);cursor:pointer;padding:7px 13px;border-radius:4px;
  border:1px solid #6f746b;border-bottom-width:3px;
  background:linear-gradient(#eceee9,#c4c7c0)}
button:hover:not(:disabled){background:linear-gradient(#f4f6f1,#cfd2cb)}
button:active:not(:disabled){transform:translateY(2px);border-bottom-width:1px;margin-bottom:2px}
button:disabled{opacity:.42;cursor:not-allowed}
button:focus-visible,input:focus-visible,textarea:focus-visible{outline:3px solid #1f5fbf;outline-offset:1px}
button.go{background:linear-gradient(#49b56d,#2f8f4e);color:#fff;border-color:#1d5e33}
button.hold{background:linear-gradient(#f3c43a,#d9a000);border-color:#8d6a00}
button.hold.on{background:linear-gradient(#d9a000,#f3c43a);box-shadow:inset 0 2px 4px rgba(0,0,0,.35)}
button.danger{background:linear-gradient(#e8604f,#c0301f);color:#fff;border-color:#7a1c10}
button.sm{padding:3px 9px;font-size:13px}
button.tk{padding:6px 0;width:42px;text-align:center}
button.tk.on{background:linear-gradient(#2a2e33,#3d4248);color:var(--phos);border-color:#000;box-shadow:inset 0 2px 5px #000}

/* layout */
.grid{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1fr);gap:0 28px;margin-top:6px}
@media(max-width:980px){.grid{grid-template-columns:1fr}}
.zone{padding:16px 0 18px;border-top:1px solid var(--rule);box-shadow:inset 0 1px 0 var(--hi)}
.zone:first-child{border-top:0;box-shadow:none}
h2{margin:0 0 10px;font:700 17px var(--label);text-shadow:0 1px 0 var(--hi)}
h2 small{font:400 14px var(--label);color:var(--ink2);margin-left:8px}
.row{display:flex;gap:8px;flex-wrap:wrap;align-items:center}
.note{font-size:13px;color:var(--ink2);margin:8px 0 0;max-width:68ch}

/* setup steps */
.step{display:grid;grid-template-columns:28px 1fr auto;gap:12px;align-items:center;padding:7px 0}
.sn{width:26px;height:26px;border-radius:50%;display:grid;place-items:center;font:700 14px var(--label);
  background:#70746c;color:#e9ebe6;box-shadow:inset 0 1px 2px rgba(0,0,0,.5)}
.step.done .sn{background:#2fbf5e;color:#06240f;box-shadow:0 0 8px rgba(47,191,94,.7)}
.step.ready .sn{background:#ffb000;color:#2b1d00}
.step b{display:block;font-size:15px}
.step small{display:block;color:var(--ink2);font-size:13px}
details{margin-top:8px}
summary{cursor:pointer;font-weight:600}
textarea{width:100%;margin-top:8px;font:13px/1.45 var(--mono);color:var(--phos);background:var(--lcd);border:3px solid #6e726a;border-radius:6px;padding:10px;resize:vertical}

/* program */
.op{display:grid;grid-template-columns:48px auto auto 1fr;gap:10px 12px;align-items:center;padding:8px 10px;margin-bottom:6px;
  background:var(--recess);border:1px solid var(--rule);border-left:6px solid #8b9087;border-radius:3px}
.op .nn{font:700 15px var(--mono)}
.op .keys{display:flex;gap:4px}
.op .dw{display:flex;align-items:center;gap:6px;font-size:13px;color:var(--ink2)}
.op .dw input{width:70px;font:14px var(--mono);color:var(--phos);background:var(--lcd);border:2px solid #6e726a;border-radius:4px;padding:4px 6px;text-align:right}
.op .tail{display:flex;gap:4px;justify-content:flex-end;align-items:center}
.op .os{font:13px var(--mono);margin-right:8px;min-width:92px;text-align:right}
.op.cur{border-left-color:var(--amber);background:#e9d9a5}
.op.done{border-left-color:#2fbf5e}
.op.error{border-left-color:var(--stop);background:#e8b9b2}
@media(max-width:560px){.op{grid-template-columns:44px 1fr}.op .tail{grid-column:1/-1;justify-content:space-between}}
.chk{display:inline-flex;align-items:center;gap:7px;font-size:14px;margin-left:6px}
.chk input{width:17px;height:17px;accent-color:#1b1e22}

/* LCD */
.lcd{background:var(--lcd);color:var(--phos);font-family:var(--mono);border:4px solid #6e726a;border-radius:8px;
  box-shadow:inset 0 0 0 1px #000,inset 0 0 36px rgba(0,0,0,.65),0 1px 0 var(--hi);
  background-image:repeating-linear-gradient(0deg,rgba(255,255,255,.022) 0 1px,transparent 1px 3px);padding:14px 16px}
pre.lcd{margin:12px 0 0;font-size:13px;line-height:1.5;overflow:auto;max-height:260px}
.big{font-size:34px;font-weight:700;line-height:1.1;letter-spacing:.01em;min-height:1.1em}
.big.use{color:var(--amber)}.big.load{color:var(--cyan)}.big.bad{color:var(--alarm)}.big.hold{color:var(--amber)}
.sub{color:var(--phos2);margin-top:6px;min-height:1.4em;font-size:14px}
.bar{height:10px;margin:12px 0 0;border:1px solid var(--phos2);background:#0a0c08}
.bar i{display:block;height:100%;width:0;background:var(--phos);transition:width .25s linear}
.bar.use i{background:var(--amber)}
.blink{animation:blink 1.1s steps(2,jump-none) infinite}
@keyframes blink{50%{opacity:.25}}
@media(prefers-reduced-motion:reduce){.blink{animation:none}.bar i{transition:none}}
.keysrow{display:flex;gap:10px;flex-wrap:wrap;margin-top:14px}
.keysrow button{padding:10px 20px;font-size:15px}

/* tools */
.mag{display:grid;grid-template-columns:minmax(0,1fr) 190px;gap:14px;align-items:stretch}
@media(max-width:560px){.mag{grid-template-columns:1fr}}
.tools{display:grid;grid-template-columns:1fr 1fr;gap:10px}
.tool{border:2px solid var(--phos2);border-radius:4px;padding:9px 11px;min-height:96px;color:var(--phos2)}
.tool .tn{font-size:26px;font-weight:700;line-height:1}
.tool .ts{font-size:13px;margin-top:4px;font-weight:700}
.tool .tp{font-size:12px;margin-top:2px;min-height:1.3em}
.tool .tc{display:flex;gap:4px;flex-wrap:wrap;margin-top:5px}
.tool .tc span{font-size:11px;border:1px solid currentColor;border-radius:2px;padding:0 4px}
.tool .tc span.done{background:var(--phos2);color:var(--lcd);border-color:var(--phos2)}
.tool.mag_{color:var(--phos)}
.tool.held{color:var(--phos);border-color:var(--phos);background:rgba(211,230,173,.13)}
.tool.use{color:var(--amber);border-color:var(--amber);background:rgba(255,176,0,.13)}
.tool.load{color:var(--cyan);border-color:var(--cyan);background:rgba(127,212,232,.1)}
.tool.unk{border-style:dashed}
svg.car{width:100%;height:auto;display:block}
.car .ring{fill:none;stroke:#2f3828;stroke-width:2}
.car .pk circle{fill:#161a12;stroke:var(--phos2);stroke-width:1.5}
.car .pk.cur circle{stroke:var(--phos);stroke-width:3}
.car text{fill:var(--phos);text-anchor:middle;font-family:var(--mono)}
.car .tt{font-size:15px;font-weight:700}.car .pl{font-size:9px;fill:var(--phos2)}
.car .sp circle{fill:#0a0c08;stroke:var(--phos2);stroke-width:2}
.car .sp.use circle{stroke:var(--amber);stroke-width:3}
.car .sp.use text{fill:var(--amber)}

/* console */
.console{height:230px;overflow:auto;font-size:12.5px;line-height:1.45;padding:10px 14px}
.console div{white-space:pre-wrap;word-break:break-word}
.ln.tx{color:var(--cyan)}.ln.sys{color:var(--phos2)}.ln.err{color:var(--alarm)}.ln.fault{color:var(--alarm);font-weight:700}
#cmd{width:100%;margin-top:8px;font:14px var(--mono);padding:8px 10px;border:2px solid #6e726a;border-radius:4px;background:#f3f4f0}

/* banners, modal, toast */
.fault{display:flex;gap:12px;align-items:center;flex-wrap:wrap;background:var(--stop);color:#fff;padding:10px 14px;margin-top:12px;border:2px solid var(--ink);font-weight:600}
.fault span{font-weight:400;font-size:14px}
.fault button{margin-left:auto}
.warnbar{background:#f2c200;border:2px solid var(--ink);padding:9px 14px;margin-top:12px;font-weight:600}
.modal{position:fixed;inset:0;background:rgba(20,22,24,.6);display:grid;place-items:center;z-index:50;padding:16px}
.card{width:min(500px,100%);background:var(--plate);border:3px solid var(--ink);padding:20px;box-shadow:0 8px 0 rgba(0,0,0,.35)}
.card.danger{border-color:var(--stop)}
.card h3{margin:0 0 8px;font-size:20px}
.card p{margin:0 0 10px;color:var(--ink2)}
.card label{display:flex;gap:9px;align-items:flex-start;margin:7px 0;font-size:15px}
.card label input{margin-top:3px;width:17px;height:17px;accent-color:#1b1e22}
.mb{display:flex;gap:10px;justify-content:flex-end;margin-top:16px}
#toasts{position:fixed;right:16px;bottom:16px;display:flex;flex-direction:column;gap:8px;z-index:60;max-width:min(420px,calc(100vw - 32px))}
.toast{background:var(--ink);color:#fff;padding:10px 14px;border-left:6px solid var(--cyan);font-size:14px}
.toast.err{border-left-color:var(--stop)}

/* Wireless console */
:root {
  color-scheme: dark;
  --plate:#101720; --recess:#182330; --ink:#e9eff5; --ink2:#a6b5c4;
  --rule:#344456; --hi:transparent; --lcd:#111a25; --phos:#dceef5; --phos2:#9cabbc;
  --cyan:#66dfdc; --amber:#ffce77; --alarm:#ff938b; --go:#68dfd5; --stop:#e35850;
  --label:system-ui,-apple-system,"Segoe UI",sans-serif;
}
html { color-scheme:dark; }
body { background:#0c131c; font-size:14px; }
.wrap { max-width:1380px; padding:0 clamp(14px,3vw,40px) 32px; }
.plate { border-bottom:1px solid var(--rule); padding:23px 0 18px; gap:20px; }
.brand { display:flex; flex-direction:row; align-items:center; gap:14px; }
.brand h1 { margin:0; font-size:clamp(23px,4vw,34px); line-height:1.15; font-weight:730; letter-spacing:-.035em; }
.brand p { margin:4px 0 0; color:var(--ink2); font-size:13px; }
.brand-mark { width:44px; height:44px; border:1px solid #3b6269; border-radius:50%; display:grid; place-items:center; position:relative; color:var(--cyan); flex:none; }
.brand-mark span { position:absolute; width:7px; height:7px; border-radius:50%; border:1px solid currentColor; }
.brand-mark span:nth-child(1) { top:5px; }.brand-mark span:nth-child(2) { right:5px; }.brand-mark span:nth-child(3) { bottom:5px; }.brand-mark span:nth-child(4) { left:5px; }
.brand-mark b { width:8px; height:8px; border-radius:50%; background:currentColor; }
.lamps { gap:13px; }
.lamp { font:12px var(--mono); gap:6px; white-space:nowrap; }
.lamp i { width:8px; height:8px; background:#596779; box-shadow:none; }
.lamp.on i { background:var(--cyan); box-shadow:0 0 9px #6be2ce65; }
.lamp.warn.on i { background:var(--amber); box-shadow:none; }
.lamp.bad.on i { background:var(--stop); box-shadow:none; }
.estop { width:auto; height:42px; border:1px solid #f47e70; border-radius:6px; padding:0 18px; font-size:13px; background:#a43432; box-shadow:none; letter-spacing:.07em; }
.estop:active { transform:none; box-shadow:none; }
.estop:hover:not(:disabled) { background:#bb3c39; color:#fff; }
.estop:disabled { filter:none; }
.netpanel { margin:18px 0; padding:14px 16px; border-radius:8px; background:var(--lcd); border:1px solid var(--rule); }
.network-grid { display:grid; grid-template-columns:minmax(0,1fr) minmax(0,1fr) auto; align-items:end; gap:12px; }
.network-grid label { display:grid; gap:4px; font-size:12px; color:var(--ink2); }
.network-grid input, #cmd { width:100%; background:#0d1621; border:1px solid var(--rule); border-radius:5px; padding:9px 10px; color:var(--ink); font:13px var(--mono); }
.net-actions button { min-height:37px; }
.grid { margin-top:0; gap:14px; grid-template-columns:minmax(0,1.1fr) minmax(0,1fr); }
.grid > section { min-width:0; display:grid; align-content:start; gap:14px; }
.zone, .zone:first-child { padding:16px; border:1px solid var(--rule); border-radius:8px; background:var(--plate); box-shadow:none; }
h2 { margin-bottom:12px; text-shadow:none; font-size:17px; }
h2 small { margin-left:0; float:right; }
.note { max-width:none; font-size:12px; }
button { background:#1d2b3a; border:1px solid #425469; color:#e8f0f6; border-radius:5px; font-weight:650; }
button:hover:not(:disabled) { background:#263a4e; }
button:active:not(:disabled) { transform:none; margin-bottom:0; border-bottom-width:1px; }
button.go { background:var(--go); border:1px solid var(--go); color:#0c2729; }
button.go:hover:not(:disabled) { background:#a1eee7; }
button.hold, button.hold.on { background:#493820; border:1px solid #8f6a32; color:#ffe1ad; box-shadow:none; }
button.danger { background:#402426; border:1px solid #8b4845; color:#ffd1cb; }
button:focus-visible,input:focus-visible,textarea:focus-visible { outline:2px solid var(--cyan); }
input[type=checkbox], .card label input { accent-color:var(--cyan); }
.step { padding:6px 0; }
.step small { font-size:12px; }
.sn { width:24px; height:24px; background:#293848; box-shadow:none; }
.step.done .sn { background:#3a847c; color:#fff; box-shadow:none; }
.step.ready .sn { background:var(--amber); color:#292017; }
textarea, .lcd { background:#0d1722; background-image:none; border:1px solid var(--rule); box-shadow:none; }
textarea { border-radius:5px; }
.op { border:1px solid var(--rule); border-left:4px solid #617689; gap:8px; }
.op.cur { background:#2b2926; }
.op.error { background:#462829; }
.op .os { color:var(--ink2); }
.op .dw input { width:62px; border:1px solid var(--rule); }
button.tk.on { background:#245153; color:#d9fffc; border-color:#62a3a3; box-shadow:none; }
.lcd { padding:11px 12px; }
.big { font-size:clamp(24px,3vw,34px); letter-spacing:-.03em; }
.bar { height:6px; border:0; border-radius:6px; background:#2a3847; overflow:hidden; }
.keysrow { gap:7px; }
.keysrow button { padding:7px 10px; font-size:13px; }
.sensor-strip { margin-top:12px; display:grid; grid-template-columns:repeat(4,minmax(0,1fr)); gap:5px; }
.sensor-strip div { padding:7px 8px; background:#121e2a; border-radius:5px; }
.sensor-strip span { display:block; color:var(--ink2); font-size:11px; }
.sensor-strip strong { font:600 14px var(--mono); }
.sensor-strip .lit { color:var(--cyan); }
.mag { grid-template-columns:minmax(0,1fr) minmax(105px,155px); gap:8px; align-items:center; }
.tools { gap:5px; }
.tool { border:1px solid #405267; padding:7px; min-height:76px; }
.tool .tn { font-size:21px; }
.tool .ts { font-size:11px; }
.tool .tp { font-size:11px; }
.car .ring { stroke:#3b5164; }
.car .pk circle, .car .sp circle { fill:#152231; }
.car .pk.cur circle { stroke:var(--cyan); }
.quick-tools { margin-top:10px; }
.quick-tools span { color:var(--ink2); font-size:12px; }
.console { height:169px; }
.fault, .card, .toast { background:#202b38; border:1px solid var(--rule); border-radius:7px; box-shadow:none; }
.fault { background:#422b29; border-color:#a05450; }
.card { background:#182433; }
.toast { border-left:4px solid var(--cyan); }
.toast.err { border-left-color:var(--stop); }
@media(max-width:960px) {
  .grid { grid-template-columns:1fr; }
}
@media(max-width:650px) {
  .network-grid { grid-template-columns:1fr 1fr; }
  .network-grid .net-actions { grid-column:1 / -1; }
  .plate { gap:12px; }
  .brand { flex-basis:100%; }
  .lamps { margin-left:0; }
  .estop { margin-left:auto; }
  .zone, .zone:first-child { padding:12px; }
}
@media(max-width:420px) {
  .mag { grid-template-columns:1fr; }
  .car { max-width:160px; margin:auto; }
  .tool .tc { min-height:0; }
}
.op { grid-template-columns:42px minmax(0,1fr) auto; }
.op .tail { grid-column:1 / -1; align-items:center; }
.op .os { min-width:0; margin-right:auto; text-align:left; }
button.tk { width:36px; }
@media(max-width:550px) {
  .op { grid-template-columns:34px minmax(0,1fr); }
  .op .dw { grid-column:1 / -1; }
  .op .dw input { width:48px; }
  .op .tail { justify-content:flex-end; flex-wrap:wrap; }
}

</style>
</head>
<body>
<div class="wrap">

<header class="plate">
  <div class="brand">
    <div class="brand-mark" aria-hidden="true"><span></span><span></span><span></span><span></span><b></b></div>
    <div><h1>HH4 Tool Changer</h1><p>Wi-Fi control for the Glyph ESP32-C6</p></div>
  </div>
  <div class="lamps">
    <span class="lamp" id="lLink"><i></i><span id="lLinkT">Offline</span></span>
    <span class="lamp" id="lAuto"><i></i><span id="lAutoT">Mode unknown</span></span>
    <span class="lamp bad" id="lFault"><i></i>Fault</span>
  </div>
  <button class="estop" data-do="estop" id="bEstop" aria-label="Send the firmware STOP command">STOP</button>
</header>

<section class="netpanel" aria-label="Wi-Fi connection">
  <form id="wifiForm" class="network-grid">
    <label>Controller address<input id="target" type="text" placeholder="hh4.local" spellcheck="false" autocapitalize="off" required></label>
    <label>Control token<input id="access" type="password" placeholder="Token from firmware" autocomplete="off" required></label>
    <div class="row net-actions">
      <button class="go" type="submit" id="bConnect">Connect Wi-Fi</button>
      <button type="button" data-do="sim" id="bSim">Simulator</button>
      <button type="button" data-do="disconnect" id="bDisc" hidden>Disconnect</button>
    </div>
  </form>
  <p class="note" id="linkNote" role="status">Open this page from your ESP32 or enter the address shown by its WIFI command.</p>
</section>
<div class="fault" id="faultBar" hidden></div>

<main class="grid">
<section>
  <div class="zone">
    <h2>Machine setup</h2>
    <div id="steps"></div>
    <details id="calDet" open>
      <summary>Calibration commands</summary>
      <textarea id="calib" rows="7" spellcheck="false"></textarea>
      <p class="note">Send applies your SET lines temporarily. Check CONFIG, then disarm and save the active settings. Unsaved text stays in this browser. SAVED and LOADED describe storage only. Complete the listed missing settings before arming.</p>
      <button class="sm" data-do="saveCal">Save to ESP32</button>
    </details>
    <div class="row" style="margin-top:12px">
      <button class="sm" data-do="refresh">Read state</button>
      <button class="sm" data-do="returnTool">Return held tool</button>
      <button class="sm" data-do="disarm">Disarm</button>
      <button class="sm danger" data-do="recover">Recover from fault</button>
    </div>
  </div>

  <div class="zone">
    <h2>Tool sequence</h2>
    <div id="ops"></div>
    <div class="row" style="margin-top:10px">
      <button data-do="add">Add line</button>
      <button data-do="preset">1, 2, 3, 4</button>
      <button data-do="clear">Clear</button>
      <label class="chk"><input type="checkbox" id="retEnd"> Return tool at end</label>
    </div>
    <p class="note">Use time is a countdown in this browser. Keep the page open while the sequence runs.</p>
    <details><summary>View sequence listing</summary><pre class="lcd" id="preview" aria-label="Program listing"></pre></details>
  </div>
</section>

<section>
  <div class="zone">
    <h2>Cycle</h2>
    <div class="lcd">
      <div class="big" id="runBig">IDLE</div>
      <div class="sub" id="runSub"></div>
      <div class="bar" id="barWrap"><i id="bar"></i></div>
      <div class="sub" id="elapsed">00:00</div>
    </div>
    <div class="keysrow">
      <button class="go" data-do="start">Cycle start</button>
      <button class="hold" data-do="hold" id="bHold">Feed hold</button>
      <button data-do="abort">Abort after this move</button>
    </div>
    <p class="note">Feed hold pauses between moves and during use time. Wi-Fi STOP sends a firmware command. Keep the physical stop or motor-power disconnect accessible.</p>
    <div id="sensorStrip" class="sensor-strip" aria-label="Latest inputs"></div>
  </div>

  <div class="zone">
    <h2>Tools</h2>
    <div class="lcd mag">
      <div class="tools" id="tools"></div>
      <div id="carousel"></div>
    </div>
    <div class="row quick-tools" aria-label="Change tool directly"><span>Change to</span><button data-tool="1">T1</button><button data-tool="2">T2</button><button data-tool="3">T3</button><button data-tool="4">T4</button></div>
  </div>

  <div class="zone">
    <h2>Command terminal <small><button class="sm" data-do="clearlog">Clear</button></small></h2>
    <div class="lcd console" id="log" aria-live="off"></div>
    <form id="cmdForm"><input id="cmd" autocomplete="off" spellcheck="false" placeholder="Raw command, for example STATUS or HELP, then Enter" aria-label="Firmware command"></form>
  </div>
</section>
</main>
</div>

<div class="modal" id="modal" hidden></div>
<div id="toasts"></div>

<script>
(() => {
'use strict';
const $ = (s, r = document) => r.querySelector(s);
const $$ = (s, r = document) => [...r.querySelectorAll(s)];
const sleep = ms => new Promise(r => setTimeout(r, ms));
const esc = s => String(s).replace(/[&<>"]/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
const TOOLS = [1, 2, 3, 4];
const LS = 'hh4_tc_console_v1';
const MAX_OPS = 16;
const SLOW = 420000; // upper bound for one CHANGE / RETURN (several 45 s Z strokes)

// Lines the firmware prints when it refuses or fails a command (it has no common error prefix).
const FAIL = /^(CAL save failed|FAULT|Invalid|Use |Requested tool|Held tool must|Run INIT|Scan requires|Home requires|RETURN requires|TRANSFER destination|BUSY|Unknown|Calibrate|Disarm before|Motion disarmed|Command too long|Too many|Return held|Controller queue full|AUTH required|SET ZDIR first)/;
const mayMove = cmd => /^(?:INIT|SCAN|GOTO|PICK|RETURN|CHANGE|TRANSFER|Z |MAG (?:JOG|TRACE)|LATCH (?!OFF))/i.test(cmd);

/* ---------- state ---------- */
const saved = (() => { try { return JSON.parse(localStorage.getItem(LS)) || {}; } catch { return {}; } })();
const S = {
  link: null, conn: null, connecting: false, address: "", input: null,
  mode: '-', fault: false, faultReason: '', map: false, pocket: 0, zhold: false, latch: 0,
  held: null, inv: [null, null, null, null], cfg: {}, calibrated: false,
  steps: Array.isArray(saved.steps) && saved.steps.length ? saved.steps : [{tool:1,dwell:3},{tool:3,dwell:3},{tool:4,dwell:3},{tool:2,dwell:3}],
  retEnd: saved.retEnd ?? true,
  run: {on:false, paused:false, abort:false, abortReason:'', idx:-1, phase:'idle', tool:null, left:0, total:0, detail:'', results:[], t0:0, elapsed:0, err:''}
};
let pending = null;
const persist = () => { try { localStorage.setItem(LS, JSON.stringify({steps:S.steps, calib:$('#calib').value, retEnd:S.retEnd})); } catch {} };

/* ---------- log, toast, modal ---------- */
function log(kind, text) {
  const box = $('#log'), el = document.createElement('div');
  el.className = 'ln ' + kind;
  el.textContent = (kind === 'tx' ? '> ' : kind === 'sys' || kind === 'err' ? '# ' : '') + text;
  box.append(el);
  while (box.childElementCount > 700) box.firstChild.remove();
  box.scrollTop = box.scrollHeight;
}
function toast(msg, kind = '') {
  const t = document.createElement('div');
  t.className = 'toast ' + kind; t.textContent = msg;
  $('#toasts').append(t); setTimeout(() => t.remove(), 6000);
}
function modal({title, lines = [], checks = [], ok = 'Confirm', danger = false}) {
  return new Promise(res => {
    const m = $('#modal');
    m.innerHTML = `<div class="card ${danger ? 'danger' : ''}" role="dialog" aria-modal="true" aria-label="${esc(title)}">
      <h3>${esc(title)}</h3>${lines.map(l => `<p>${esc(l)}</p>`).join('')}
      ${checks.map(c => `<label><input type="checkbox"> <span>${esc(c)}</span></label>`).join('')}
      <div class="mb"><button data-r="0">Cancel</button><button data-r="1" class="${danger ? 'danger' : 'go'}" ${checks.length ? 'disabled' : ''}>${esc(ok)}</button></div></div>`;
    m.hidden = false;
    const okb = $('[data-r="1"]', m);
    const close = v => { m.hidden = true; m.innerHTML = ''; m.onclick = m.onchange = null; document.removeEventListener('keydown', key); res(v); };
    const key = e => { if (e.key === 'Escape') close(false); };
    document.addEventListener('keydown', key);
    m.onchange = () => { okb.disabled = !$$('input[type=checkbox]', m).every(x => x.checked); };
    m.onclick = e => { const b = e.target.closest('[data-r]'); if (b && !b.disabled) close(b.dataset.r === '1'); };
    (checks.length ? $('input', m) : okb).focus();
  });
}

/* ---------- command channel ---------- */
function send(cmd, {ok, timeout = 15000} = {}) {
  return new Promise((resolve, reject) => {
    if (!S.link) return reject(new Error('Not connected'));
    if (pending) return reject(new Error('Another command is still in flight'));
    const lines = []; let timer;
    const finish = () => { clearTimeout(timer); pending = null; renderButtons(); };
    pending = {
      cmd,
      feed(l) {
        lines.push(l);
        if (FAIL.test(l)) { finish(); reject(new Error(l)); }
        else if (ok && (typeof ok === "function" ? ok(l, lines) : ok.test(l))) { finish(); resolve(lines); }
      },
      abort(e) { finish(); reject(e); }
    };
    timer = setTimeout(() => {
      finish();
      const e = new Error(`No completion for "${cmd}" within ${Math.round(timeout / 1000)} s`); e.timeout = true; e.motion = mayMove(cmd); reject(e);
    }, timeout);
    log('tx', cmd);
    try { S.link.write(cmd); }
    catch (err) { finish(); reject(err); }
    renderButtons();
  });
}
function estop(reason = 'Operator STOP') {
  if (!S.link) return;
  S.run.abort = true; S.run.abortReason = reason;
  try { S.link.write('STOP'); log('tx', 'STOP'); toast('STOP requested. Check the controller response.', 'err'); }
  catch { toast('STOP could not be sent. Use the physical stop.', 'err'); }
}
async function refreshState() {
  await send('STATUS', {ok: (line, seen) => /^ID=\d{3}/.test(line) && seen.some(l => /^Mode=/.test(l)), timeout: 4000});
  await send('CONFIG', {ok: /^LATCH open=/, timeout: 4000});
  await send('LIST',   {ok: /^(P4:|Inventory invalid)/, timeout: 4000});
}

/* ---------- firmware output -> state ---------- */
function onLine(line) {
  log(/^FAULT /.test(line) ? 'fault' : 'rx', line);
  parseLine(line);
  if (pending) pending.feed(line);
  render();
}
function resetView() {
  Object.assign(S, {mode:'-', fault:false, faultReason:'', map:false, pocket:0, zhold:false, latch:0, held:null, inv:[null,null,null,null], calibrated:false, cfg:{}, input:null});
}
function parseLine(l) {
  let m;
  if (/^HH4 Glyph C6 \| DISARMED/.test(l)) {
    resetView(); S.mode = 'DISARMED';
    log('sys', 'Controller restarted disarmed. Checking saved settings. Home and scan again before use.');
    if (S.run.on) { S.run.abort = true; S.run.abortReason = 'Controller restarted during the cycle'; if (pending) pending.abort(new Error('Controller restarted')); }
    setTimeout(() => { if (S.link && !pending && !S.run.on) refreshState().catch(() => {}); }, 400);
  } else if ((m = l.match(/^FAULT (.*?) \| Z hold=(\d) \| latch command=(\d+) us/))) {
    Object.assign(S, {fault:true, faultReason:m[1], zhold:m[2] === '1', latch:+m[3], map:false, held:null, inv:[null,null,null,null], pocket:0});
    S.run.abort = true; S.run.abortReason = 'FAULT: ' + m[1];
    if (pending) pending.abort(new Error('FAULT ' + m[1]));
    toast('FAULT: ' + m[1], 'err');
  } else if ((m = l.match(/^Mode=(\w+) fault=(\d) map=(\d) pocket=(-?\d+) Zhold=(\d) latch=(\d+) us held=(\w+)/))) {
    S.mode = m[1]; S.fault = m[2] === '1'; S.map = m[3] === '1'; S.pocket = +m[4]; S.zhold = m[5] === '1'; S.latch = +m[6];
    S.held = m[7] === 'UNKNOWN' ? null : +m[7];
    if (S.fault && !S.faultReason) S.faultReason = 'see command terminal';
    if (!S.fault) S.faultReason = '';
  } else if ((m = l.match(/^ID=(\d{3}).* TOP=(\d) BOTTOM=(\d) IR_raw=(\d) IR_active=(\d|unset)/))) {
    S.input = {id:m[1], top:m[2], bottom:m[3], raw:m[4], index:m[5]};
  } else if ((m = l.match(/^IR active level=(-?\d+)/))) { S.cfg = {ir:+m[1]};
  } else if ((m = l.match(/^MAG pitch=(\d+)\.\.(\d+)/))) { S.cfg.pitchMin = +m[1];
  } else if ((m = l.match(/^Z up=(-?\d+) period=\d+ us stroke=(\d+)\.\.(\d+)/))) { S.cfg.zUp = +m[1]; S.cfg.zMin = +m[2];
  } else if ((m = l.match(/^CAL completeness=(COMPLETE|PARTIAL)(?: missing= (.+))?$/))) {
    S.cfg.missing = m[2] || '';
    S.calibrated = m[1] === 'COMPLETE';
  } else if ((m = l.match(/^CAL storage=([A-Z_]+)$/))) { S.cfg.storage = m[1];
  } else if (/^CAL save failed/.test(l)) { S.cfg.storage = 'SAVE_ERROR';
  } else if ((m = l.match(/^LATCH open=(\d+) close=(\d+)/))) {
    const c = S.cfg;
    S.calibrated = c.ir >= 0 && c.pitchMin > 0 && c.zUp >= 0 && c.zMin > 0 && +m[1] > 0 && +m[2] > 0;
  } else if ((m = l.match(/^P(\d): (?:T(\d)|EMPTY)$/))) {
    S.inv[m[1] - 1] = m[2] ? +m[2] : 0; S.map = true;
  } else if (/^Inventory invalid/.test(l)) { S.map = false; S.inv = [null,null,null,null];
  } else if ((m = l.match(/^Scanned P(\d) tool=(\d)/))) { S.inv[m[1] - 1] = +m[2];
  } else if ((m = l.match(/^Scan done at P(\d)/))) { S.map = true; S.pocket = +m[1]; S.held = 0;
  } else if ((m = l.match(/^HELD T(\d) \| source P(\d)/))) { S.held = +m[1]; S.inv[m[2] - 1] = 0; S.pocket = +m[2];
  } else if ((m = l.match(/^RETURNED T(\d) to P(\d)/))) {
    S.inv[m[2] - 1] = +m[1]; S.held = 0; S.pocket = +m[2];
    if (S.run.on && S.run.phase === 'changing') S.run.detail = `loading T${S.run.tool}`;
  } else if ((m = l.match(/^At P(\d)/))) { S.pocket = +m[1];
  } else if (/^AUTO armed/.test(l)) { S.mode = 'AUTO'; S.held = 0; S.map = false; S.inv = [null,null,null,null];
  } else if (/^BENCH armed/.test(l)) { S.mode = 'BENCH';
  } else if (/^DISARMED; Z hold released/.test(l)) { S.mode = 'DISARMED'; S.map = false; S.held = null; S.zhold = false; S.inv = [null,null,null,null];
  } else if (/^Fault cleared/.test(l)) { S.fault = false; S.faultReason = ''; S.mode = 'DISARMED'; S.map = false; S.held = null;
  } else if (/^Map invalidated/.test(l)) { S.map = false; S.inv = [null,null,null,null];
  } else if ((m = l.match(/^Latch commanded (\d+) us/))) { S.latch = +m[1]; }
}

/* ---------- transports ---------- */
function wsAddress(raw) {
  const value = raw.trim();
  if (!value) throw new Error('Enter the ESP32 address');
  const u = new URL(value.includes('://') ? value : 'ws://' + value);
  if (!['ws:', 'http:'].includes(u.protocol) || !u.hostname || u.username || u.password ||
      u.pathname !== '/' || u.search || u.hash) throw new Error('Enter an ESP32 hostname or IP, with optional port');
  return 'ws://' + u.hostname + ':' + (u.port || '81') + '/';
}

async function connectWifi() {
  if (S.link || S.connecting) return;
  if (location.protocol === 'https:') throw new Error('Open the ESP32 page using http:// to connect to its local WebSocket');
  const address = wsAddress($('#target').value);
  const token = $('#access').value;
  if (!token || /[\r\n\0]/.test(token) || token !== token.trim() || new TextEncoder().encode('AUTH ' + token).length >= 160)
    throw new Error('Enter a valid control token without leading or trailing whitespace');

  S.connecting = true;
  render();
  let socket;
  try {
    socket = new WebSocket(address);
    await new Promise((resolve, reject) => {
      const timeout = setTimeout(() => finish(new Error('Controller did not respond. Check its IP and Wi-Fi network.')), 7000);
      let sent = false;
      function finish(error) {
        clearTimeout(timeout);
        socket.removeEventListener('message', receive);
        socket.removeEventListener('error', unreachable);
        socket.removeEventListener('close', closed);
        if (error) reject(error); else resolve();
      }
      function unreachable() { finish(new Error('WebSocket unavailable. Check the ESP32 IP and port 81.')); }
      function closed() { finish(new Error('Controller closed the connection before authentication')); }
      function receive(event) {
        if (event.data === 'HH4 WiFi link; send AUTH <token>' && !sent) {
          sent = true;
          try { socket.send('AUTH ' + token); } catch { unreachable(); }
        } else if (sent && event.data === 'AUTH OK') finish();
        else if (event.data === 'AUTH FAIL') finish(new Error('Token rejected. Check WIFI_TOKEN in the flashed sketch.'));
      }
      socket.addEventListener('message', receive);
      socket.addEventListener('error', unreachable);
      socket.addEventListener('close', closed);
    });

    const link = {
      kind: 'wifi',
      write(command) {
        if (socket.readyState !== WebSocket.OPEN) throw new Error('Wi-Fi link closed');
        if (/[\r\n\0]/.test(command) || new TextEncoder().encode(command).length >= 150)
          throw new Error('Send one command under 150 bytes');
        socket.send(command);
      },
      async close() { socket.close(); }
    };
    socket.addEventListener('message', event => {
      if (S.link === link && typeof event.data === 'string')
        for (const l of event.data.split(/\r\n|[\r\n]/)) if (l.trim()) onLine(l.trim());
    });
    socket.addEventListener('close', () => {
      if (S.link === link) lostLink('Wi-Fi control link lost');
    });
    S.link = link;
    S.conn = 'wifi';
    S.address = new URL(address).host;
    $('#access').value = '';
    log('sys', 'Authenticated over Wi-Fi at ' + S.address);
  } catch (err) {
    if (socket && socket.readyState < WebSocket.CLOSING) socket.close();
    throw err;
  } finally {
    S.connecting = false;
    render();
  }
  await refreshState().catch(err => log('err', 'Initial state read failed: ' + err.message));
}

async function connectSim() {
  const speed = +new URLSearchParams(location.search).get('simspeed') || 1;
  const sim = new Sim(l => { if (S.link && S.link.kind === 'sim') onLine(l); }, speed);
  S.link = {kind: 'sim', write: s => sim.write(s), async close() { sim.dispose(); }};
  S.conn = 'sim';
  log('sys', 'Simulator attached. It mimics the firmware replies; it is preloaded with sample calibration that is NOT your machine values.');
  render();
  await refreshState();
}
async function disconnect() {
  const l = S.link; if (!l) return;
  if ((S.run.on || pending) && !await modal({title:'Disconnect while a command is running?', lines:['With the supplied firmware settings, motion already sent can continue after Wi-Fi disconnects.'], ok:'Disconnect', danger:true})) return;
  S.link = null; await l.close(); lostLink('Disconnected', true);
}
function lostLink(why, quiet) {
  const wasRun = S.run.on, hadPending = !!pending;
  S.link = null; S.conn = null; S.address = ''; resetView();
  if (pending) pending.abort(new Error(why));
  if (wasRun) { S.run.abort = true; S.run.abortReason = why; }
  log('sys', why);
  if (!quiet) toast(why + (wasRun || hadPending ? '. Motion already sent can continue.' : ''), 'err');
  render(true);
}

/* ---------- operator actions ---------- */
async function act(label, fn) {
  try { await fn(); }
  catch (e) {
    log('err', `${label}: ${e.message}`); toast(`${label}: ${e.message}`, 'err');
    if (e.timeout && e.motion) estop('Motion response timed out');
    else if (S.link && !pending && !S.run.on && !/Not connected/.test(e.message)) refreshState().catch(() => {});
  }
  render();
}
async function sendCalibration() {
  const lines = $('#calib').value.split('\n').map(s => s.trim()).filter(s => s && !s.startsWith('#'));
  if (!lines.length) { $('#calDet').open = true; throw new Error('Add SET lines under "Calibration commands" first'); }
  for (const l of lines) {
    if (!/^SET\s/i.test(l)) { log('err', 'Skipped (only SET lines are sent): ' + l); continue; }
    await send(l, {ok: /^LATCH open=/});
  }
  await refreshState();
  toast(S.calibrated ? 'Calibration accepted' : 'Sent, but the firmware still reports missing IR, MAG, ZDIR, Z or LATCH values', S.calibrated ? '' : 'err');
}
async function armAuto() {
  if (!await modal({title:'Arm AUTO mode', lines:['Enables Z hold and motion commands. The firmware cannot see what is in the spindle, so you are asserting it.'],
    checks:['Spindle is physically empty','Carousel, IR reader and Z crank arc are clear','Calibration values belong to this machine'], ok:'Arm AUTO'})) return;
  await send('ARM AUTO CONFIRM', {ok: /^AUTO armed/});
  await refreshState();
}
async function initScan() {
  if (!await modal({title:'Home Z and scan the magazine', lines:['Homes Z to the top switch, opens the latch, then steps the carousel through all four pockets reading tool IDs.'],
    checks:['Spindle is empty','Tool holders are seated in the pockets'], ok:'Start init'})) return;
  await send('INIT', {ok: /^Scan done/, timeout: 300000});
  await refreshState();
}
async function disarm() {
  if (!await modal({title:'Disarm', lines:['Releases Z hold and forgets the magazine map.'], checks:['Z assembly is supported or at rest'], ok:'Disarm', danger:true})) return;
  await send('DISARM CONFIRM', {ok: /^DISARMED/});
}
async function recover() {
  if (!await modal({title:'Recover from fault', lines:['Clears the fault and disarms. Nothing moves. After AUTO faults Z hold and the latch command stay as they were.'],
    checks:['Mechanism inspected','Any tool in the spindle removed by hand'], ok:'Recover', danger:true})) return;
  await send('RECOVER CONFIRM', {ok: /^Fault cleared/});
  S.run.phase = 'idle';
  await refreshState();
}
async function returnHeld() { await send('RETURN', {ok: /^RETURNED T\d/, timeout: SLOW}); await refreshState(); }

/* ---------- program ---------- */
function editSteps(fn) {
  if (S.run.on) return;
  fn(S.steps); S.run.results = []; if (S.run.phase !== 'idle') S.run.phase = 'idle';
  persist(); render(true);
}
function listing() {
  const out = ['%', 'O0001 (TOOL SEQUENCE)'];
  S.steps.forEach((s, i) => {
    out.push(`N${String((i + 1) * 10).padEnd(3)} T${s.tool} M06   (CHANGE T${s.tool})`);
    out.push(`     G04 P${(+s.dwell).toFixed(1)}  (USE ${(+s.dwell).toFixed(1)} S)`);
  });
  if (S.retEnd && S.steps.length) out.push(`N${String((S.steps.length + 1) * 10).padEnd(3)} T0 M06   (RETURN TOOL)`);
  out.push('M30', '%');
  return out.join('\n');
}
function preflight() {
  if (!S.link) return 'Not connected';
  if (S.fault) return 'Machine is faulted';
  if (S.mode !== 'AUTO') return 'Arm AUTO first';
  if (!S.map) return 'Run Init to scan the magazine first';
  if (S.held === null) return 'Spindle state unknown; read state first';
  if (!S.steps.length) return 'Program is empty';
  const have = new Set([...S.inv, S.held].filter(t => t > 0));
  const miss = [...new Set(S.steps.map(s => s.tool))].filter(t => !have.has(t));
  if (miss.length) return 'Not in the magazine map: ' + miss.map(t => 'T' + t).join(', ');
  return '';
}
async function gate() {
  const R = S.run;
  while (R.paused && !R.abort) await sleep(100);
  if (R.abort) throw new Error(R.abortReason || 'Aborted');
}
async function runProgram() {
  const R = S.run;
  if (R.on) return;
  const bad = preflight(); if (bad) { toast(bad, 'err'); return; }
  const seq = S.steps.map(s => 'T' + s.tool).join(', ');
  if (!await modal({title:'Start cycle', lines:['Sequence: ' + seq + (S.retEnd ? ', then return the last tool.' : '.')], checks:['Carousel, Z crank arc and reader are clear'], ok:'Cycle start'})) return;
  const changed = pending ? 'A command is in progress' : preflight();
  if (changed) { toast(changed, 'err'); return; }
  Object.assign(R, {on:true, paused:false, abort:false, abortReason:'', idx:0, phase:'idle', tool:null, left:0, total:0, detail:'', err:'', results:S.steps.map(() => 'queued'), t0:performance.now(), elapsed:0});
  render(true);
  try {
    for (let i = 0; i < S.steps.length; i++) {
      const {tool, dwell} = S.steps[i];
      R.idx = i; await gate();
      if (S.held !== tool) {
        R.phase = 'changing'; R.tool = tool; R.results[i] = 'changing';
        R.detail = S.held > 0 ? `return T${S.held}, then load T${tool}` : `loading T${tool}`;
        render(true);
        await send('CHANGE T' + tool, {ok: new RegExp('^HELD T' + tool + '\\b'), timeout: SLOW});
        await sleep(60);
      }
      R.phase = 'active'; R.tool = tool; R.results[i] = 'active'; R.detail = 'tool in use';
      R.total = R.left = Math.round(dwell * 1000); render(true);
      while (R.left > 0) { await sleep(100); await gate(); if (!R.paused) R.left = Math.max(0, R.left - 100); }
      R.results[i] = 'done';
    }
    await gate();
    if (S.retEnd && S.held > 0) {
      R.phase = 'returning'; R.tool = null; R.detail = `returning T${S.held}`; render(true);
      await send('RETURN', {ok: /^RETURNED T\d/, timeout: SLOW});
    }
    R.phase = 'complete';
  } catch (e) {
    R.phase = 'error'; R.err = e.message;
    if (R.results[R.idx] && R.results[R.idx] !== 'done') R.results[R.idx] = 'error';
    log('err', 'Cycle stopped: ' + e.message); toast('Cycle stopped: ' + e.message, 'err');
    if (e.timeout && e.motion) estop('Motion response timed out');
  } finally {
    R.on = false; R.paused = false; R.elapsed = performance.now() - R.t0; R.tool = null; R.left = 0;
    render(true);
    if (S.link && !S.fault && !pending) refreshState().catch(() => {});
  }
}

/* ---------- rendering ---------- */
const fmt = ms => { const s = Math.floor(ms / 1000); return String(Math.floor(s / 60)).padStart(2, '0') + ':' + String(s % 60).padStart(2, '0'); };
function render(program) {
  renderHeader(); renderSteps(); renderTools(); renderRun(); renderInputs(); renderButtons();
  if (program) renderProgram();
}
function renderHeader() {
  const set = (id, on, extra) => { const e = $(id); e.className = 'lamp ' + (extra || '') + (on ? ' on' : ''); };
  set('#lLink', !!S.conn, S.conn === 'sim' ? 'warn' : '');
  $('#lLinkT').textContent = S.conn === 'sim' ? 'Simulator' : S.conn === 'wifi' ? 'Wi-Fi connected' : S.connecting ? 'Connecting' : 'Offline';
  set('#lAuto', S.mode === 'AUTO' || S.mode === 'BENCH', S.mode === 'BENCH' ? 'warn' : '');
  $('#lAutoT').textContent = S.mode === 'AUTO' ? 'Auto armed' : S.mode === 'BENCH' ? 'Bench armed' : S.mode === 'DISARMED' ? 'Disarmed' : 'Mode unknown';
  set('#lFault', S.fault, 'bad');
  $('#bConnect').hidden = $('#bSim').hidden = !!S.link; $('#bDisc').hidden = !S.link;
  $('#bConnect').disabled = $('#bSim').disabled = S.connecting;
  $('#target').disabled = $('#access').disabled = !!S.link || S.connecting;
  $('#linkNote').textContent = S.conn === 'sim' ? 'Simulation only. No commands go to the ESP32.' :
    S.conn === 'wifi' ? 'Authenticated on ' + S.address :
    S.connecting ? 'Waiting for the controller to accept the token…' :
    'Use the ESP32 page or the IP shown by its WIFI command. Your device must be on the same network.';
  const fb = $('#faultBar'); fb.hidden = !S.fault;
  if (S.fault) fb.innerHTML = `<b>FAULT: ${esc(S.faultReason)}</b><span>Z hold ${S.zhold ? 'retained' : 'released'}, latch ${S.latch} us, magazine map cleared. Check for a tool stuck in the spindle.</span><button data-do="recover">Recover</button>`;

}
function renderSteps() {
  const rows = [
    {t:'Wi-Fi link', s: S.conn === 'sim' ? 'Simulator attached' : S.conn ? S.address : 'Not connected', done: !!S.conn},
    {t:'Calibration', s: (S.calibrated ? 'Complete' : S.cfg.missing ? 'Missing ' + S.cfg.missing : 'Incomplete') + (S.cfg.storage ? ' · ' + S.cfg.storage : ''), done: S.calibrated, btn:['calib','Send']},
    {t:'Arm AUTO', s: S.mode === 'AUTO' ? 'Armed' : S.mode === 'BENCH' ? 'Bench mode; disarm first' : 'Disarmed', done: S.mode === 'AUTO', btn:['arm','Arm']},
    {t:'Home and scan', s: S.map ? 'Map valid' : 'No magazine map', done: S.map, btn:['init','Init']}
  ];
  let blocked = false;
  $('#steps').innerHTML = rows.map((r, i) => {
    const st = r.done ? 'done' : blocked ? '' : 'ready';
    if (!r.done) blocked = true;
    return `<div class="step ${st}"><span class="sn">${i + 1}</span><div><b>${r.t}</b><small>${esc(r.s)}</small></div>${r.btn ? `<button class="sm" data-do="${r.btn[0]}">${r.btn[1]}</button>` : ''}</div>`;
  }).join('');
}
function renderProgram() {
  const R = S.run, lock = R.on;
  $('#ops').innerHTML = S.steps.map((s, i) => {
    const st = R.results[i] || '';
    const label = {queued:'queued', changing:'changing', active:'in use', done:'done', error:'stopped'}[st] || '';
    const cls = st === 'active' || st === 'changing' ? 'cur' : st === 'done' ? 'done' : st === 'error' ? 'error' : '';
    return `<div class="op ${cls}" data-i="${i}"><span class="nn">N${(i + 1) * 10}</span>
      <div class="keys" role="group" aria-label="Tool for line ${i + 1}">${TOOLS.map(t => `<button class="tk ${s.tool === t ? 'on' : ''}" data-a="tool" data-t="${t}" aria-pressed="${s.tool === t}" ${lock ? 'disabled' : ''}>T${t}</button>`).join('')}</div>
      <label class="dw"><input type="number" min="0" max="3600" step="0.5" value="${s.dwell}" data-a="dwell" aria-label="Use time in seconds, line ${i + 1}" ${lock ? 'disabled' : ''}>s use</label>
      <div class="tail"><span class="os">${label}</span>
        <button class="sm" data-a="up" aria-label="Move line up" ${lock || i === 0 ? 'disabled' : ''}>Up</button>
        <button class="sm" data-a="down" aria-label="Move line down" ${lock || i === S.steps.length - 1 ? 'disabled' : ''}>Down</button>
        <button class="sm" data-a="del" aria-label="Delete line" ${lock ? 'disabled' : ''}>Delete</button></div></div>`;
  }).join('') || '<p class="note">No lines. Add one to build a sequence.</p>';
  $('#preview').textContent = listing();
  $('#retEnd').checked = S.retEnd;
}
function toolState(t) {
  const R = S.run;
  if (R.on && R.phase === 'active' && R.tool === t) return {c:'use', l:'IN USE', s:(R.left / 1000).toFixed(1) + ' s left'};
  if (R.on && R.phase === 'changing') {
    if (R.tool === t) return {c:'load', l:'LOADING', s:'picking up'};
    if (S.held === t) return {c:'load', l:'RETURNING', s:'to magazine'};
  }
  if (R.on && R.phase === 'returning' && S.held === t) return {c:'load', l:'RETURNING', s:'to magazine'};
  if (S.held === t) return {c:'held', l:'IN SPINDLE', s:'idle'};
  const p = S.inv.indexOf(t);
  if (p >= 0) return {c:'mag_', l:'IN MAGAZINE', s:'pocket P' + (p + 1)};
  return {c:'unk', l: S.map ? 'NOT LOADED' : 'UNKNOWN', s: S.map ? 'absent from map' : 'scan needed'};
}
function renderTools() {
  $('#tools').innerHTML = TOOLS.map(t => {
    const st = toolState(t);
    const chips = S.steps.map((s, i) => s.tool === t ? `<span class="${S.run.results[i] === 'done' ? 'done' : ''}">N${(i + 1) * 10}</span>` : '').join('');
    return `<div class="tool ${st.c}"><div class="tn">T${t}${st.c === 'use' ? ' <span class="blink">&#9679;</span>' : ''}</div><div class="ts">${st.l}</div><div class="tp">${esc(st.s)}</div><div class="tc">${chips}</div></div>`;
  }).join('');
  const R = S.run, use = R.on && R.phase === 'active';
  let svg = '<svg class="car" viewBox="0 0 220 220" role="img" aria-label="Carousel with four pockets and the spindle in the centre"><circle class="ring" cx="110" cy="110" r="72"/>';
  for (let i = 0; i < 4; i++) {
    const a = (-90 + i * 90) * Math.PI / 180, x = 110 + 72 * Math.cos(a), y = 110 + 72 * Math.sin(a), v = S.inv[i];
    svg += `<g class="pk ${S.pocket === i + 1 ? 'cur' : ''}"><circle cx="${x.toFixed(1)}" cy="${y.toFixed(1)}" r="27"/><text class="tt" x="${x.toFixed(1)}" y="${(y + 1).toFixed(1)}">${v > 0 ? 'T' + v : v === 0 ? '-' : '?'}</text><text class="pl" x="${x.toFixed(1)}" y="${(y + 14).toFixed(1)}">P${i + 1}</text></g>`;
  }
  svg += `<g class="sp ${use ? 'use' : ''}"><circle cx="110" cy="110" r="30"/><text class="tt" x="110" y="112">${S.held > 0 ? 'T' + S.held : S.held === 0 ? '-' : '?'}</text><text class="pl" x="110" y="126">spindle</text></g></svg>`;
  $('#carousel').innerHTML = svg;
}
function renderRun() {
  const R = S.run, n = S.steps.length;
  let big = 'IDLE', cls = '', sub = preflight() || 'Ready for cycle start', bar = 0;
  const done = R.results.filter(x => x === 'done').length;
  if (R.on) {
    const nn = `N${(R.idx + 1) * 10}`;
    if (R.paused) { big = 'FEED HOLD'; cls = 'hold'; }
    else if (R.phase === 'changing') { big = `CHANGING TO T${R.tool}`; cls = 'load'; }
    else if (R.phase === 'active') { big = `TOOL ${R.tool} IN USE`; cls = 'use'; }
    else if (R.phase === 'returning') { big = 'RETURNING TOOL'; cls = 'load'; }
    sub = R.phase === 'returning' ? R.detail : `Line ${R.idx + 1} of ${n} (${nn}), ${R.detail}` + (R.phase === 'active' ? `, ${(R.left / 1000).toFixed(1)} s left` : '');
    const frac = R.phase === 'active' && R.total ? 1 - R.left / R.total : 0;
    bar = (done + frac) / Math.max(n, 1) * 100;
  } else if (R.phase === 'complete') { big = 'CYCLE COMPLETE'; sub = `${n} lines finished`; bar = 100; }
  else if (R.phase === 'error') { big = 'CYCLE STOPPED'; cls = 'bad'; sub = R.err; bar = done / Math.max(n, 1) * 100; }
  const b = $('#runBig'); b.textContent = big; b.className = 'big ' + cls;
  $('#runSub').textContent = sub;
  $('#bar').style.width = bar.toFixed(1) + '%'; $('#barWrap').className = 'bar ' + (cls === 'use' ? 'use' : '');
  $('#elapsed').textContent = 'Elapsed ' + fmt(R.on ? performance.now() - R.t0 : R.elapsed);
}
function renderInputs() {
  const r = S.input;
  const fields = [['Tool bits',r?.id],['Z top',r?.top],['Z bottom',r?.bottom],['Index IR',r?.index]];
  $('#sensorStrip').innerHTML = fields.map(([name,v]) =>
    `<div><span>${name}</span><strong class="${v === '1' ? 'lit' : ''}">${esc(v ?? '—')}</strong></div>`).join('');
}

function renderButtons() {
  const idle = !!S.link && !pending && !S.run.on;
  const ok = {
    saveCal: () => idle && S.mode === 'DISARMED' && !S.fault && S.conn !== 'sim' && ['UNSAVED','SAVE_ERROR'].includes(S.cfg.storage),
    calib: () => idle && ['BENCH','DISARMED'].includes(S.mode) && !S.fault,
    arm: () => idle && S.mode === 'DISARMED' && !S.fault && S.calibrated,
    init: () => idle && S.mode === 'AUTO' && !S.fault,
    disarm: () => idle && (S.mode === 'AUTO' || S.mode === 'BENCH') && !S.fault,
    recover: () => idle && S.fault,
    returnTool: () => idle && S.mode === 'AUTO' && !S.fault && S.held > 0,
    refresh: () => idle,
    start: () => idle && !preflight(),
    hold: () => S.run.on,
    abort: () => S.run.on,
    estop: () => !!S.link,
    add: () => !S.run.on && S.steps.length < MAX_OPS, preset: () => !S.run.on, clear: () => !S.run.on
  };
  $$('[data-do]').forEach(b => { const f = ok[b.dataset.do]; if (f) b.disabled = !f(); });
  $$('[data-tool]').forEach(b => {
    const tool = +b.dataset.tool;
    b.disabled = !idle || S.mode !== 'AUTO' || S.fault || !S.map || S.held === null || !S.inv.includes(tool);
  });
  const h = $('#bHold'); h.textContent = S.run.paused ? 'Resume' : 'Feed hold'; h.classList.toggle('on', S.run.paused);
  $('#cmd').disabled = !idle; $('#retEnd').disabled = S.run.on;
}

/* ---------- events ---------- */
const A = {
  sim: () => act('Simulator', connectSim),
  disconnect: () => disconnect(),
  estop: () => estop(),
  saveCal: () => act('Save calibration', async () => {
    await send('SAVE CAL', {ok:/^CAL storage=SAVED$/, timeout:5000});
    toast(S.calibrated ? 'Complete calibration saved to ESP32' : 'Partial calibration saved. AUTO blocked.' + (S.cfg.missing ? ' Missing ' + S.cfg.missing : ''));
  }),
  calib: () => act('Calibration', sendCalibration),
  arm: () => act('Arm', armAuto),
  init: () => act('Init', initScan),
  disarm: () => act('Disarm', disarm),
  recover: () => act('Recover', recover),
  returnTool: () => act('Return', returnHeld),
  refresh: () => act('Read state', refreshState),
  start: () => runProgram(),
  hold: () => { S.run.paused = !S.run.paused; render(); },
  abort: () => { S.run.abort = true; S.run.abortReason = 'Aborted by operator'; S.run.paused = false; toast(S.run.phase === 'changing' ? 'Will stop the sequence when the current move finishes.' : 'Aborting'); },
  add: () => editSteps(a => a.push({tool: [1,2,3,4].find(t => !a.some(s => s.tool === t)) || 1, dwell: a.length ? a[a.length - 1].dwell : 3})),
  preset: () => editSteps(a => a.splice(0, a.length, ...TOOLS.map(t => ({tool:t, dwell:3})))),
  clear: () => editSteps(a => a.splice(0)),
  clearlog: () => { $('#log').innerHTML = ''; }
};
document.addEventListener('click', e => {
  const b = e.target.closest('[data-do]'); if (b && !b.disabled) A[b.dataset.do]?.();
});
$('#wifiForm').addEventListener('submit', e => {
  e.preventDefault();
  act('Connect', connectWifi);
});
$('.quick-tools').addEventListener('click', e => {
  const b = e.target.closest('[data-tool]');
  if (!b || b.disabled) return;
  const tool = +b.dataset.tool;
  act('Change tool', async () => {
    const link = S.link;
    if (!await modal({title:'Change to T' + tool, lines:['This moves the lift and magazine.'],
      checks:['Pickup area and lift travel are clear'], ok:'Change tool'})) return;
    if (S.link !== link || S.mode !== 'AUTO' || S.fault || !S.map || S.held === null || !S.inv.includes(tool))
      throw new Error('Machine state changed; read state and try again');
    await send('CHANGE T' + tool, {ok:new RegExp('^HELD T' + tool + '\\b'), timeout:SLOW});
    await refreshState();
  });
});
$('#ops').addEventListener('click', e => {
  const b = e.target.closest('[data-a]'); if (!b || b.disabled) return;
  const i = +b.closest('.op').dataset.i, a = b.dataset.a;
  editSteps(st => {
    if (a === 'tool') st[i].tool = +b.dataset.t;
    else if (a === 'up' && i > 0) [st[i - 1], st[i]] = [st[i], st[i - 1]];
    else if (a === 'down' && i < st.length - 1) [st[i + 1], st[i]] = [st[i], st[i + 1]];
    else if (a === 'del') st.splice(i, 1);
  });
});
$('#ops').addEventListener('change', e => {
  const inp = e.target.closest('[data-a="dwell"]'); if (!inp) return;
  const i = +inp.closest('.op').dataset.i;
  const v = Math.min(3600, Math.max(0, parseFloat(inp.value) || 0));
  editSteps(st => { st[i].dwell = v; });
});
$('#retEnd').addEventListener('change', e => { S.retEnd = e.target.checked; persist(); renderProgram(); });
$('#calib').addEventListener('input', persist);
$('#cmdForm').addEventListener('submit', e => {
  e.preventDefault();
  const v = $('#cmd').value.trim(); if (!v || !S.link || pending || S.run.on) return;
  if (/^AUTH(?:\s|$)/i.test(v)) { toast('Enter your token in the connection form.', 'err'); return; }
  $('#cmd').value = '';
  if (/^STOP$/i.test(v)) { estop(); return; }
  act('Command', () => sendTerminal(v));
});
setInterval(() => { if (S.run.on) { renderRun(); renderTools(); renderProgram(); } }, 250);

async function sendTerminal(cmd) {
  const [name, arg] = cmd.toUpperCase().split(/\s+/);
  const done = {
    STATUS: (l, seen) => /^ID=/.test(l) && seen.some(line => /^Mode=/.test(line)),
    SAVE: /^CAL storage=SAVED$/, READ: /^ID=/, WIFI: /^WiFi /, PING: /^PONG$/, CONFIG: /^LATCH open=/,
    HELP: /^AUTO: PICK/, PINS: /^Z_TOP=/, LIST: /^(P4:|Inventory invalid)/,
    ARM: /^(BENCH|AUTO) armed/, INIT: /^Scan done/, SCAN: /^Scan done/,
    SET: /^LATCH open=/, MAG: /^(MAG completed|Magazine coils released)/,
    Z: /^(Z jog completed|Z endpoint after|Z already at|At Z_TOP)/,
    LATCH: /^(Latch commanded|Latch PWM off)/, OUT: /^GPIO\d+=/,
    DISARM: /^DISARMED;/, RECOVER: /^Fault cleared/, GOTO: /^At P/,
    PICK: /^HELD T/, CHANGE: /^HELD T/, RETURN: /^RETURNED T/,
    TRANSFER: /^RETURNED T/, RESET: /^Map invalidated/
  };
  if (name === 'WATCH' && arg === 'OFF') {
    S.link.write(cmd);
    log('tx', cmd);
    return;
  }
  const ok = name === 'WATCH' ? /^ID=/ : done[name];
  if (!ok) throw new Error('Unknown command. Send HELP for the firmware command list.');
  await send(cmd, {ok, timeout:mayMove(cmd) ? SLOW : 4000});
}

/* ---------- firmware simulator (same reply strings as HH4_GlyphC6.ino) ---------- */
class Sim {
  constructor(out, speed) {
    this.out = out; this.speed = speed; this.dead = false;
    this.mode = 'DISARMED'; this.fault = false; this.map = false; this.pocket = -1; this.held = 0; this.heldKnown = false;
    this.zhold = false; this.latch = 0; this.inv = [0,0,0,0]; this.ret = -1; this.busy = false; this.stopped = false;
    this.layout = [3,1,4,2];
    this.cfg = {ir:1, deb:1500, magUs:3500, pMin:380, pMax:420, wMin:40, wMax:70, app:12, seek:1700, trim:0, zUp:1, zUs:4000, zMin:700, zMax:1400, zHome:1600, zRel:120, open:1900, close:1100, settle:350};
  }
  dispose() { this.dead = true; this.stopped = true; }
  emit(s) { setTimeout(() => { if (!this.dead) this.out(s); }, 0); }
  async wait(ms) {
    const end = Date.now() + ms / this.speed;
    while (Date.now() < end) { if (this.stopped || this.dead) return false; await sleep(15); }
    return !this.stopped && !this.dead;
  }
  flt(reason) {
    if (this.fault) return false;
    this.fault = true; this.stopped = true; this.map = false; this.heldKnown = false; this.inv = [0,0,0,0]; this.pocket = -1;
    if (this.mode !== 'AUTO') this.zhold = false;
    this.emit(`FAULT ${reason} | Z hold=${this.zhold ? 1 : 0} | latch command=${this.latch} us`);
    return false;
  }
  write(s) {
    const a = s.trim().toUpperCase().split(/\s+/).filter(Boolean); if (!a.length) return;
    if (a.length === 1 && a[0] === 'STOP') { this.flt('Serial STOP'); return; }
    if (this.busy) { this.emit('BUSY; STOP is available'); return; }
    this.busy = true;
    this.exec(a).finally(() => { this.busy = false; });
  }
  ready() { const c = this.cfg; return c.ir >= 0 && c.pMin && c.zUp >= 0 && c.zMin && c.open && c.close; }
  config() {
    const c = this.cfg;
    this.emit(`IR active level=${c.ir} | debounce=${c.deb} us | MAG step=${c.magUs} us`);
    this.emit(`MAG pitch=${c.pMin}..${c.pMax} width=${c.wMin}..${c.wMax} approach=${c.app} seek=${c.seek} trim=${c.trim}`);
    this.emit(`Z up=${c.zUp} period=${c.zUs} us stroke=${c.zMin}..${c.zMax} homeMax=${c.zHome} releaseMax=${c.zRel}`);
    this.emit(`LATCH open=${c.open} close=${c.close} settle=${c.settle} ms`);
  }
  set(a) {
    if (this.mode === 'AUTO') return this.emit('Disarm before changing AUTO calibration');
    const c = this.cfg, n = a.slice(2).map(Number), lvl = /^(HIGH|LOW)$/.test(a[2] || '') ? (a[2] === 'HIGH' ? 1 : 0) : -1;
    if (a[1] === 'IR' && (a.length === 3 || a.length === 4) && lvl >= 0) { c.ir = lvl; if (a[3]) c.deb = +a[3]; }
    else if (a[1] === 'ZDIR' && a.length === 3 && lvl >= 0) c.zUp = lvl;
    else if ((a[1] === 'MAG_US' || a[1] === 'Z_US') && a.length === 3 && n[0] >= 1500 && n[0] <= 20000) { if (a[1] === 'MAG_US') c.magUs = n[0]; else c.zUs = n[0]; }
    else if (a[1] === 'MAG' && a.length === 9 && n.every(Number.isFinite)) Object.assign(c, {pMin:n[0], pMax:n[1], wMin:n[2], wMax:n[3], app:n[4], seek:n[5], trim:n[6]});
    else if (a[1] === 'Z' && a.length === 6 && n.every(Number.isFinite)) Object.assign(c, {zMin:n[0], zMax:n[1], zHome:n[2], zRel:n[3]});
    else if (a[1] === 'LATCH' && a.length === 5 && n.every(Number.isFinite)) Object.assign(c, {open:n[0], close:n[1], settle:n[2]});
    else return this.emit('Invalid SET syntax; see HELP');
    this.config();
  }
  async latchTo(us) { this.latch = us; this.emit(`Latch commanded ${us} us`); return this.wait(this.cfg.settle); }
  async stroke() { if (!await this.wait(900)) return false; this.emit(`Z endpoint after ${this.cfg.zMin + 40} pulses`); return true; }
  async goTo(p) { while (this.pocket !== p) { if (!await this.wait(650)) return false; this.pocket = (this.pocket + 1) % 4; } return true; }
  async pick(t) {
    const src = this.inv.indexOf(t), c = this.cfg;
    if (!await this.goTo(src) || !await this.latchTo(c.open) || !await this.stroke() || !await this.latchTo(c.close) || !await this.stroke()) return false;
    this.inv[src] = 0; this.held = t; this.ret = src; this.heldKnown = true;
    this.emit(`HELD T${t} | source P${src + 1} verified empty`); return true;
  }
  async giveBack(dest) {
    if (!await this.goTo(dest) || !await this.stroke() || !await this.latchTo(this.cfg.open) || !await this.stroke()) return false;
    this.inv[dest] = this.held; this.emit(`RETURNED T${this.held} to P${dest + 1}`); this.held = 0; this.ret = -1; return true;
  }
  async exec(a) {
    const e = s => this.emit(s), c = a[0], c2 = this.cfg;
    if (c === 'STATUS' || c === 'READ') {
      if (c === 'STATUS') e(`Mode=${this.mode} fault=${this.fault ? 1 : 0} map=${this.map ? 1 : 0} pocket=${this.pocket + 1} Zhold=${this.zhold ? 1 : 0} latch=${this.latch} us held=${this.heldKnown ? this.held : 'UNKNOWN'}`);
      return e(`ID=000 (empty 0) TOP=1 BOTTOM=0 IR_raw=1 IR_active=${c2.ir >= 0 ? 1 : 'unset'}`);
    }
    if (c === 'SAVE') return e('Use a physical ESP32 to save calibration');
    if (c === 'CONFIG') return this.config();
    if (c === 'PING') return e('PONG');
    if (c === 'WIFI') return e('WiFi simulator · no physical controller');
    if (c === 'WATCH') { if (a[1] === 'ON') return e('ID=000 (empty 0) TOP=1 BOTTOM=0 IR_raw=1 IR_active=1'); return; }
    if (c === 'HELP') return e('AUTO: PICK Tn | RETURN [Pn] | TRANSFER Tn Pn | CHANGE Tn');
    if (c === 'PINS') return e('Z_TOP=A0/0 Z_BOTTOM=D14/14 INDEX_IR=SDA/4');
    if (c === 'LATCH' && this.mode === 'BENCH' && a[1] === 'US') return void await this.latchTo(+a[2]);
    if (c === 'LIST') return this.map ? this.inv.forEach((t, i) => e(`P${i + 1}: ${t ? 'T' + t : 'EMPTY'}`)) : e('Inventory invalid; scan required');
    if (c === 'DISARM' && a[1] === 'CONFIRM') { this.mode = 'DISARMED'; this.heldKnown = false; this.map = false; this.inv = [0,0,0,0]; this.zhold = false; return e('DISARMED; Z hold released; latch command retained'); }
    if (c === 'RECOVER' && a[1] === 'CONFIRM') { this.fault = false; this.stopped = false; this.mode = 'DISARMED'; this.heldKnown = false; this.map = false; return e('Fault cleared, disarmed. Inspect the mechanism before ARM.'); }
    if (this.fault) return e('FAULT; inspect hardware, then RECOVER CONFIRM');
    if (c === 'SET') return this.set(a);
    if (c === 'ARM') {
      if (this.mode !== 'DISARMED') return e('Disarm before switching modes');
      if (a[1] === 'AUTO' && a[2] === 'CONFIRM') {
        if (!this.ready()) return e('Calibrate IR, MAG, ZDIR, Z and LATCH first');
        this.held = 0; this.heldKnown = true; this.ret = -1; this.map = false; this.inv = [0,0,0,0]; this.mode = 'AUTO';
        return e('AUTO armed; run INIT with empty spindle, clear reader and verified crank arc');
      }
      if (a[1] === 'BENCH') { this.mode = 'BENCH'; return e('BENCH armed; use isolated, unloaded mechanisms'); }
      return e('Use ARM BENCH or ARM AUTO CONFIRM. Release any retained hold before BENCH.');
    }
    if (this.mode !== 'AUTO') return e('Motion disarmed. See HELP.');
    if (c === 'INIT') {
      if (!this.heldKnown || this.held) return e('Scan requires an empty spindle');
      this.map = false; this.inv = [0,0,0,0]; this.zhold = true;
      if (!await this.wait(1400)) return; e(`Z endpoint after ${c2.zHome - 90} pulses`);
      if (!await this.latchTo(c2.open)) return;
      for (let i = 0; i < 4; i++) {
        if (!await this.wait(800)) return;
        this.inv[i] = this.layout[i]; e(`Scanned P${i + 1} tool=${this.layout[i]}`);
      }
      if (!await this.wait(500)) return;
      this.map = true; this.pocket = 0;
      return e('Scan done at P1, four pitches = 1604 half-steps');
    }
    if (!this.map || !this.heldKnown) return e('Run INIT or SCAN with an empty spindle first');
    if (c === 'RETURN') {
      if (!this.held || this.ret < 0 || this.inv[this.ret]) return e('RETURN requires a held tool and empty destination');
      return void await this.giveBack(this.ret);
    }
    if (c === 'CHANGE' && a.length === 2) {
      if (!/^T[1-4]$/.test(a[1])) return e('Use T1..T4');
      const t = +a[1][1];
      if (t === this.held) return e('Requested tool already held');
      if (!this.inv.includes(t)) return e('Requested tool absent from map');
      if (this.held) {
        if (this.ret < 0 || this.inv[this.ret]) return e('Held tool must be returned to an empty pocket first');
        if (!await this.giveBack(this.ret)) return;
      }
      return void await this.pick(t);
    }
    e('Unknown AUTO command; see HELP');
  }
}

/* ---------- boot ---------- */
$('#target').value = location.protocol === 'http:' && location.hostname &&
  !['localhost', '127.0.0.1'].includes(location.hostname) ? location.hostname : 'hh4.local';
$('#calib').value = saved.calib || '';
$('#calib').placeholder = [
  '# One SET command per line. Lines starting with # are ignored.',
  '# SET IR HIGH|LOW [debounce_us]',
  '# SET MAG <pitchMin> <pitchMax> <widthMin> <widthMax> <approach> <seekMax> <trim>',
  '# SET ZDIR HIGH|LOW',
  '# SET Z <strokeMin> <strokeMax> <homeMax> <releaseMax>',
  '# SET LATCH <open_us> <closed_us> <settle_ms>',
  '# optional: SET MAG_US <us> / SET Z_US <us>'
].join('\n');
render(true);
})();
</script>
</body>
</html>)HH4_CONSOLE";
