'use strict';
/* Wireless console. Only explicit correlated completion advances a sequence.
 * A compatible server must implement the protocol documented beside this file.
 */
(() => {
const $ = id => document.getElementById(id);
const STORAGE = 'hh4_wifi_console_v1';
const HEARTBEAT_MS = 250, STALE_MS = 2000, COMMAND_MS = 420000, MAX_LINES = 16;
let saved = {};
try { saved = JSON.parse(localStorage.getItem(STORAGE)) || {}; } catch {}
let steps = Array.isArray(saved.steps) ? saved.steps.filter(s => Number.isInteger(s.tool) && s.tool >= 1 && s.tool <= 4 && Number.isFinite(s.dwell) && s.dwell >= 0 && s.dwell <= 3600).slice(0,MAX_LINES) : [{tool:1,dwell:3},{tool:3,dwell:3},{tool:4,dwell:3},{tool:2,dwell:3}];
let socket = null, state = null, lastState = 0, authenticated = false, pending = null;
let nextId = 0, running = false, paused = false, aborted = false, started = 0;
$('calibration').value = typeof saved.calibration === 'string' ? saved.calibration : '';
$('returnEnd').checked = saved.returnEnd !== false;
function persist() { try { localStorage.setItem(STORAGE,JSON.stringify({steps,calibration:$('calibration').value,returnEnd:$('returnEnd').checked})); } catch {} }
function log(text,kind='') { const line=document.createElement('div'); line.className=kind; line.textContent=text; $('log').append(line); while($('log').childElementCount>700) { $('log').firstChild.remove(); } $('log').scrollTop=$('log').scrollHeight; }
function fresh() { return authenticated && state !== null && performance.now()-lastState < STALE_MS && socket?.readyState===WebSocket.OPEN; }
function owned() { return fresh() && state.owner==='self'; }
function failLink(reason) { authenticated=false; state=null; lastState=0; aborted=true; paused=false; if(pending) { pending.reject(new Error(reason)); clearTimeout(pending.timer); pending=null; } $('notice').textContent=reason+'; reconnect never resumes or rearms.'; render(); }
function write(message) { if(socket?.readyState!==WebSocket.OPEN) { throw new Error('Not connected'); } socket.send(JSON.stringify(message)); }
function command(text, internal=false) {
  if(!fresh()) { return Promise.reject(new Error('Fresh controller state required')); }
  if(pending || (running && !internal)) { return Promise.reject(new Error('Another operation is in progress')); }
  const diagnostic=/^(STATUS|READ|CONFIG|LIST|HELP|PINS)$/i.test(text);
  if(!diagnostic && text!=='CONTROL ACQUIRE' && !owned()) { return Promise.reject(new Error('Acquire control first')); }
  if(!text || text.length>149 || /[\r\n\0]/.test(text)) { return Promise.reject(new Error('Invalid command length or characters')); }
  const id=++nextId;
  return new Promise((resolve,reject)=>{
    const timer=setTimeout(()=>{ if(pending?.id===id) { pending=null; stop('Command completion timed out'); reject(new Error('Command completion timed out')); } },COMMAND_MS);
    pending={id,resolve,reject,timer};
    try { write({v:1,type:'command',id,text}); log('> '+text,'tx'); }
    catch(error) { clearTimeout(timer); pending=null; reject(error); }
    render();
  });
}
function stop(reason='Operator STOP') { aborted=true; paused=false; try { write({v:1,type:'stop'}); log('STOP requested: '+reason,'error'); } catch(error) { log('STOP could not be sent: '+error.message,'error'); } }
function receive(event) {
  if(typeof event.data!=='string' || event.data.length>16384) { socket.close(); return; }
  let message; try { message=JSON.parse(event.data); } catch { failLink('Invalid server response'); socket.close(); return; }
  if(message.v!==1) { failLink('Incompatible wireless protocol'); socket.close(); return; }
  if(message.type==='auth') { authenticated=message.ok===true; if(!authenticated) { failLink('Authentication refused'); socket.close(); } }
  else if(message.type==='state') {
    const s=message.state;
    if(!authenticated || !s || !['DISARMED','BENCH','AUTO'].includes(s.mode) || !['none','self','other'].includes(s.owner) || typeof s.fault!=='boolean' || typeof s.busy!=='boolean' || typeof s.map!=='boolean' || typeof s.calibrated!=='boolean' || !Array.isArray(s.inventory) || s.inventory.length!==4 || !s.inventory.every(t=>t===null || Number.isInteger(t)&&t>=0&&t<=4) || !(s.held===null || Number.isInteger(s.held)&&s.held>=0&&s.held<=4)) { failLink('Invalid controller snapshot'); socket.close(); return; }
    if(running && s.owner!=='self') { aborted=true; paused=false; }
    state=s; lastState=performance.now();
    if(s.fault) { aborted=true; paused=false; }
  } else if(message.type==='log' && typeof message.text==='string') { log(message.text); }
  else if(message.type==='result' && pending?.id===message.id && ['done','failed','rejected'].includes(message.status)) {
    const p=pending; pending=null; clearTimeout(p.timer);
    if(message.status==='done') { p.resolve(); } else { p.reject(new Error(String(message.reason || message.status))); }
  }
  render();
}
async function connect() {
  if(socket) { socket.close(); }
  const host=location.host || prompt('Controller address','192.168.4.1'); if(!host) { return; }
  const token=prompt('Device control token (not saved)'); if(!token) { return; }
  const ws=new WebSocket((location.protocol==='https:'?'wss://':'ws://')+host+'/ws'); socket=ws;
  ws.onopen=()=>{ if(socket===ws) { write({v:1,type:'auth',token}); } };
  ws.onmessage=e=>{ if(socket===ws) { receive(e); } };
  ws.onclose=()=>{ if(socket===ws) { failLink('Wi-Fi link closed'); socket=null; } };
  ws.onerror=()=>{ if(socket===ws) { log('Wireless connection failed','error'); } };
}
function renderProgram() {
  $('operations').replaceChildren();
  steps.forEach((s,i)=>{
    const row=document.createElement('div'); row.className='op';
    const label=document.createElement('strong'); label.textContent='N'+((i+1)*10); row.append(label);
    const select=document.createElement('select'); select.setAttribute('aria-label','Tool for line '+(i+1));
    for(let t=1;t<=4;t++) { const option=document.createElement('option'); option.value=t; option.textContent='T'+t; select.append(option); }
    select.value=s.tool; select.disabled=running; select.onchange=()=>{ s.tool=Number(select.value); persist(); renderProgram(); }; row.append(select);
    const dwell=document.createElement('input'); dwell.type='number'; dwell.min=0; dwell.max=3600; dwell.step=.5; dwell.value=s.dwell; dwell.disabled=running; dwell.setAttribute('aria-label','Use time in seconds'); dwell.onchange=()=>{ s.dwell=Math.min(3600,Math.max(0,Number(dwell.value)||0)); persist(); renderProgram(); }; row.append(dwell,document.createTextNode('s use'));
    for(const [label,delta] of [['Up',-1],['Down',1],['Delete',0]]) { const b=document.createElement('button'); b.textContent=label; b.disabled=running || (delta!==0 && (i+delta<0 || i+delta>=steps.length)); b.onclick=()=>{ if(delta===0) { steps.splice(i,1); } else { [steps[i],steps[i+delta]]=[steps[i+delta],steps[i]]; } persist(); renderProgram(); }; row.append(b); }
    $('operations').append(row);
  });
  $('preview').textContent=['%','O0001 (TOOL SEQUENCE)',...steps.flatMap((s,i)=>['N'+((i+1)*10)+' T'+s.tool+' M06','     G04 P'+s.dwell]),...($('returnEnd').checked?['T0 M06 (RETURN TOOL)']:[]),'M30','%'].join('\n');
}
function render() {
  const valid=fresh(), own=owned(), idle=valid&&!pending&&!running&&!state.busy;
  $('connection').textContent=valid?'Wi-Fi connected':'Disconnected / stale'; $('mode').textContent=valid?state.mode:'Unknown';
  $('connect').disabled=socket?.readyState===WebSocket.OPEN; $('disconnect').disabled=!socket; $('stop').disabled=!authenticated;
  document.querySelectorAll('[data-command]').forEach(b=>{ b.disabled=!idle || (!/^(STATUS|CONTROL ACQUIRE)$/.test(b.dataset.command)&&!own); });
  $('calibrate').disabled=!idle||!own||state.mode!=='DISARMED'||state.fault;
  $('start').disabled=!idle||!own||state.fault||state.mode!=='AUTO'||!state.map||state.held===null||steps.length===0;
  $('hold').disabled=$('abort').disabled=!running; $('hold').textContent=paused?'Resume':'Feed hold';
  $('command').disabled=!idle; $('returnEnd').disabled=running; $('add').disabled=running||steps.length>=MAX_LINES; $('preset').disabled=$('clear').disabled=running;
  $('steps').textContent=valid?`① Wi-Fi connected · control ${state.owner}\n② Calibration ${state.calibrated?'set':'unset'}\n③ Mode ${state.mode}\n④ Map ${state.map?'valid':'unknown'}`:'① Wi-Fi disconnected\n② Calibration unknown\n③ Mode unknown\n④ Map unknown'; $('steps').style.whiteSpace='pre-line';
  $('tools').replaceChildren();
  for(let t=1;t<=4;t++) { const held=valid&&state.held===t; const p=valid?state.inventory.indexOf(t):-1; const box=document.createElement('div'); box.className='tool'+(held?' held':''); const title=document.createElement('strong'); title.textContent='T'+t; const text=document.createElement('div'); text.textContent=held?'IN SPINDLE':p>=0?'IN MAGAZINE · P'+(p+1):'UNKNOWN / NOT LOADED'; box.append(title,text); $('tools').append(box); }
  $('pocket').textContent=valid?'Pocket '+(state.pocket||'unknown')+' · spindle '+(state.held===null?'unknown':state.held===0?'empty':'T'+state.held):'Pocket unknown · spindle unknown';
  if(valid) { $('notice').textContent=state.fault?'FAULT: '+String(state.reason||'Inspect controller log'): 'Connected. Control owner: '+state.owner+'.'; }
}
async function gate() { while(paused&&!aborted) { await new Promise(r=>setTimeout(r,100)); } if(aborted||!owned()||state.fault) { throw new Error('Cycle aborted or control lost'); } }
async function run() {
  if(running||$('start').disabled||!confirm('Confirm all motion areas are clear before cycle start.')) { return; }
  const sequence=steps.map(s=>({...s})), ret=$('returnEnd').checked;
  running=true; paused=false; aborted=false; started=performance.now(); renderProgram(); render();
  try {
    for(let i=0;i<sequence.length;i++) {
      await gate(); const s=sequence[i]; $('cycle').textContent='CHANGING TO T'+s.tool;
      if(state.held!==s.tool) { await command('CHANGE T'+s.tool,true); }
      $('cycle').textContent='TOOL '+s.tool+' IN USE'; let left=s.dwell*1000, previous=performance.now();
      while(left>0) { await new Promise(r=>setTimeout(r,100)); const now=performance.now(); if(!paused) { left=Math.max(0,left-(now-previous)); } previous=now; await gate(); previous=performance.now(); $('detail').textContent=(left/1000).toFixed(1)+' s left'; }
      $('progress').value=(i+1)/sequence.length*100;
    }
    await gate(); if(ret&&state.held>0) { $('cycle').textContent='RETURNING TOOL'; await command('RETURN',true); }
    $('cycle').textContent='CYCLE COMPLETE';
  } catch(error) { $('cycle').textContent='CYCLE STOPPED'; log(error.message,'error'); }
  finally { running=false; paused=false; renderProgram(); render(); }
}
function action(fn) { Promise.resolve().then(fn).catch(e=>log(e.message,'error')); }
$('connect').onclick=()=>action(connect);
$('disconnect').onclick=()=>{ if(running&&!confirm('Disconnect stops wireless control. Continue?')) { return; } stop('Operator disconnect'); socket?.close(); };
$('stop').onclick=()=>stop();
document.querySelectorAll('[data-command]').forEach(b=>{ b.onclick=()=>action(async()=>{ if(b.dataset.confirm&&!confirm(b.dataset.confirm)) { return; } await command(b.dataset.command); }); });
$('calibrate').onclick=()=>action(async()=>{ const lines=$('calibration').value.split(/\r?\n/).map(s=>s.trim()).filter(s=>s&&!s.startsWith('#')); if(!lines.length||lines.some(s=>!/^SET\s/i.test(s))) { throw new Error('Calibration must contain SET commands only'); } for(const line of lines) { await command(line); } });
$('start').onclick=()=>action(run); $('hold').onclick=()=>{ paused=!paused; render(); }; $('abort').onclick=()=>{ aborted=true; paused=false; log('Abort requested; current issued move is not paused.'); };
$('add').onclick=()=>{ if(!running&&steps.length<MAX_LINES) { steps.push({tool:1,dwell:3}); persist(); renderProgram(); } };
$('preset').onclick=()=>{ if(!running) { steps=[1,2,3,4].map(tool=>({tool,dwell:3})); persist(); renderProgram(); } };
$('clear').onclick=()=>{ if(!running) { steps=[]; persist(); renderProgram(); } };
$('returnEnd').onchange=()=>{ persist(); renderProgram(); }; $('calibration').oninput=persist; $('clearLog').onclick=()=>$('log').replaceChildren();
$('commandForm').onsubmit=e=>{ e.preventDefault(); const text=$('command').value.trim(); action(async()=>{ await command(text); $('command').value=''; }); };
setInterval(()=>{ if(authenticated) { if(lastState&&performance.now()-lastState>=STALE_MS) { stop('Controller state stale'); failLink('Controller state stale'); socket?.close(); } else { try { write({v:1,type:'heartbeat',seq:++nextId}); } catch(error) { failLink(error.message); } } } if(running) { const seconds=Math.floor((performance.now()-started)/1000); $('elapsed').textContent=String(Math.floor(seconds/60)).padStart(2,'0')+':'+String(seconds%60).padStart(2,'0'); } render(); },HEARTBEAT_MS);
window.addEventListener('pagehide',()=>{ if(owned()) { stop('Page closed'); } socket?.close(); });
renderProgram(); render();
})();
