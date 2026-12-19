import './style.css';
import { KINEMATICS, SUBSYSTEMS, TOOLS, type SubsystemInfo } from './atcData';
import { ATCSimulation, type LogEntry } from './atcSimulation';
import { ATCScene } from './atcScene';
import { planSlotRearrangement, type PlanResult } from './slotPlanner';
import { formatDurationCompact, formatHours } from './usageTracker';

function el<T extends HTMLElement>(id: string): T {
  const node = document.getElementById(id);
  if (!node) throw new Error(`Missing element #${id}`);
  return node as T;
}

const workspaceEl = document.querySelector('.workspace') as HTMLElement;
const canvasContainer = el<HTMLElement>('canvas-container');
const calloutsLayer = el<HTMLElement>('callouts-layer');

// Top bar controls
const btnModeSimple = el<HTMLButtonElement>('btn-mode-simple');
const btnModeUsage = el<HTMLButtonElement>('btn-mode-usage');
const btnModeEng = el<HTMLButtonElement>('btn-mode-eng');
const panelSimple = el<HTMLElement>('panel-simple');
const panelUsage = el<HTMLElement>('panel-usage');
const panelEng = el<HTMLElement>('panel-eng');
const lampState = el<HTMLElement>('lamp-state');
const txtState = el<HTMLElement>('txt-state');
const btnEstop = el<HTMLButtonElement>('btn-estop');

// HUD & visual toggles
const stepBadge = el<HTMLElement>('step-badge');
const spindleChip = el<HTMLElement>('spindle-chip');
const narrationTitle = el<HTMLElement>('narration-title');
const narrationDesc = el<HTMLElement>('narration-desc');
const progressTrack = el<HTMLElement>('progress-track');
const progressFill = el<HTMLElement>('progress-fill');

const btnXray = el<HTMLButtonElement>('btn-xray');
const btnLabels = el<HTMLButtonElement>('btn-labels');
const btnExplodeToggle = el<HTMLButtonElement>('btn-explode-toggle');
const explodePop = el<HTMLElement>('explode-pop');
const sliderExplode = el<HTMLInputElement>('slider-explode');
const valExplode = el<HTMLElement>('val-explode');

// Inspector
const inspectorCard = el<HTMLElement>('inspector-card');
const inspCode = el<HTMLElement>('insp-code');
const inspTitle = el<HTMLElement>('insp-title');
const inspTags = el<HTMLElement>('insp-tags');
const inspSummary = el<HTMLElement>('insp-summary');
const inspHow = el<HTMLElement>('insp-how');
const btnCloseInsp = el<HTMLButtonElement>('btn-close-insp');

// Fault banner
const faultBanner = el<HTMLElement>('fault-banner');
const faultMsg = el<HTMLElement>('fault-msg');
const btnRecover = el<HTMLButtonElement>('btn-recover');

// Slot Rearranger elements
const btnPreset3Tool = el<HTMLButtonElement>('btn-preset-3tool');
const btnPreset4Tool = el<HTMLButtonElement>('btn-preset-4tool');
const startSlotsEl = el<HTMLElement>('start-slots');
const goalSlotsEl = el<HTMLElement>('goal-slots');
const planSummaryEl = el<HTMLElement>('plan-summary');
const planStepsEl = el<HTMLElement>('plan-steps');
const btnRunPlan = el<HTMLButtonElement>('btn-run-plan');

// Simple mode elements
const btnInit = el<HTMLButtonElement>('btn-init');
const btnDemoCycle = el<HTMLButtonElement>('btn-demo-cycle');
const toolGrid = el<HTMLElement>('tool-grid');
const btnReturn = el<HTMLButtonElement>('btn-return');
const mapBadge = el<HTMLElement>('map-badge');
const bitS2 = el<HTMLElement>('bit-s2');
const bitS1 = el<HTMLElement>('bit-s1');
const bitS0 = el<HTMLElement>('bit-s0');
const valIdReadout = el<HTMLElement>('val-id-readout');
const valIrSimple = el<HTMLElement>('val-ir-simple');
const valPocketSimple = el<HTMLElement>('val-pocket-simple');
const valZSimple = el<HTMLElement>('val-z-simple');
const valZMm = el<HTMLElement>('val-z-mm');
const valLatchSimple = el<HTMLElement>('val-latch-simple');
const valLatchSub = el<HTMLElement>('val-latch-sub');
const subsystemList = el<HTMLElement>('subsystem-list');

// Engineering mode elements
const chkInterlock = el<HTMLInputElement>('chk-interlock');
const sliderMag = el<HTMLInputElement>('slider-mag');
const sliderCrank = el<HTMLInputElement>('slider-crank');
const sliderLatch = el<HTMLInputElement>('slider-latch');
const sliderSpeed = el<HTMLInputElement>('slider-speed');
const engMagVal = el<HTMLElement>('eng-mag-val');
const engCrankVal = el<HTMLElement>('eng-crank-val');
const engLatchVal = el<HTMLElement>('eng-latch-val');
const engSpeedVal = el<HTMLElement>('eng-speed-val');
const gpioGrid = el<HTMLElement>('gpio-grid');
const consoleLog = el<HTMLElement>('console-log');
const consoleForm = el<HTMLFormElement>('console-form');
const consoleInput = el<HTMLInputElement>('console-input');
const btnClearLog = el<HTMLButtonElement>('btn-clear-log');

// Usage & Analytics elements
const kpiTotalHrs = el<HTMLElement>('kpi-total-hrs');
const kpiTotalHms = el<HTMLElement>('kpi-total-hms');
const kpiChanges = el<HTMLElement>('kpi-changes');
const kpiTransfers = el<HTMLElement>('kpi-transfers');
const kpiTopTool = el<HTMLElement>('kpi-top-tool');
const kpiTopHrs = el<HTMLElement>('kpi-top-hrs');
const kpiZStrokes = el<HTMLElement>('kpi-zstrokes');
const kpiMagDeg = el<HTMLElement>('kpi-magdeg');
const chkPauseClock = el<HTMLInputElement>('chk-pause-clock');
const selJobTool = el<HTMLSelectElement>('sel-job-tool');
const btnExportCsv = el<HTMLButtonElement>('btn-export-csv');
const btnResetUsage = el<HTMLButtonElement>('btn-reset-usage');
const usageToolsList = el<HTMLElement>('usage-tools-list');
const usageLogEl = el<HTMLElement>('usage-log');
const usageEventCount = el<HTMLElement>('usage-event-count');

function appendLog(entry: LogEntry): void {
  const div = document.createElement('div');
  div.className = `log-line ${entry.kind}`;
  div.textContent = entry.text;
  consoleLog.appendChild(div);
  while (consoleLog.children.length > 150) {
    consoleLog.removeChild(consoleLog.firstChild!);
  }
  consoleLog.scrollTop = consoleLog.scrollHeight;
}

const sim = new ATCSimulation(appendLog);

let selectedSubsystemId: string | null = null;
function showInspector(sub: SubsystemInfo | null): void {
  selectedSubsystemId = sub?.id ?? null;
  document.querySelectorAll('.sub-pill').forEach((p) => {
    p.classList.toggle('active', (p as HTMLElement).dataset.sub === selectedSubsystemId);
  });
  if (!sub) {
    inspectorCard.hidden = true;
    return;
  }
  inspCode.textContent = sub.code;
  inspTitle.textContent = sub.title;
  inspTags.innerHTML = `<span>${sub.category}</span><span>${sub.manufacturing}</span><span>${sub.gpio}</span>`;
  inspSummary.textContent = sub.summary;
  inspHow.textContent = sub.howItWorks;
  inspectorCard.hidden = false;
}

const scene = new ATCScene(canvasContainer, calloutsLayer, showInspector);

// --- Slot Rearrangement Planner UI ---
// Default goal starts as the user's exact 3-tool example if preset clicked,
// or mirrors current layout until user changes target.
let goalPockets: [number, number, number, number] = [1, 2, 3, 4];
let currentPlan: PlanResult = { ok: true, alreadyDone: true, moves: [], totalQuarterTurns: 0, totalZStrokes: 0 };

const startSelects: HTMLSelectElement[] = [];
const goalSelects: HTMLSelectElement[] = [];

function createSlotOptions(select: HTMLSelectElement): void {
  const options = [
    { val: '0', label: 'Empty' },
    ...TOOLS.map((t) => ({ val: String(t.id), label: `${t.alias} (${t.name})` })),
  ];
  for (const opt of options) {
    const o = document.createElement('option');
    o.value = opt.val;
    o.textContent = opt.label;
    select.appendChild(o);
  }
}

function refreshPlanner(): void {
  // Sync start dropdowns with live sim.pocketTools
  for (let i = 0; i < 4; i++) {
    startSelects[i].value = String(sim.pocketTools[i]);
    goalSelects[i].value = String(goalPockets[i]);
  }

  currentPlan = planSlotRearrangement(sim.pocketTools, sim.heldTool, sim.pocket, goalPockets, 0);
  planStepsEl.innerHTML = '';
  planSummaryEl.className = 'plan-summary';

  if (!currentPlan.ok) {
    planSummaryEl.classList.add('error');
    planSummaryEl.textContent = currentPlan.error ?? 'Invalid configuration';
    btnRunPlan.disabled = true;
    return;
  }

  if (currentPlan.alreadyDone) {
    planSummaryEl.classList.add('done');
    planSummaryEl.textContent = 'Target layout already matches the carousel! Edit Target Slots or load the 3-Tool Example.';
    btnRunPlan.disabled = true;
    return;
  }

  const deg = currentPlan.totalQuarterTurns * 90;
  planSummaryEl.textContent = `Optimal Plan: ${currentPlan.moves.length} move(s) · ${currentPlan.totalZStrokes} Z-strokes · ${deg}° rotation`;
  currentPlan.moves.forEach((mv, idx) => {
    const row = document.createElement('div');
    row.className = 'plan-step';
    row.innerHTML = `
      <span class="plan-step-num">${idx + 1}</span>
      <div>
        <div>${mv.description}</div>
        <span class="plan-cmd">${mv.firmwareCmd}</span>
      </div>
    `;
    planStepsEl.appendChild(row);
  });
  btnRunPlan.disabled = sim.isBusy() || sim.faulted;
}

for (let i = 0; i < 4; i++) {
  // Start row
  const sRow = document.createElement('div');
  sRow.className = 'slot-row';
  const sLbl = document.createElement('span');
  sLbl.className = 'slot-lbl';
  sLbl.textContent = `Slot ${i + 1}`;
  const sSel = document.createElement('select');
  sSel.className = 'slot-select';
  sSel.setAttribute('aria-label', `Current Slot ${i + 1}`);
  createSlotOptions(sSel);
  sSel.addEventListener('change', () => {
    const next = [...sim.pocketTools] as [number, number, number, number];
    const chosen = Number(sSel.value);
    if (chosen > 0) {
      // Swap if chosen tool is already in another pocket so layout stays valid
      const oldIdx = next.indexOf(chosen);
      if (oldIdx >= 0 && oldIdx !== i) {
        next[oldIdx] = next[i];
      }
    }
    next[i] = chosen;
    sim.setPocketLayout(next);
    refreshPlanner();
  });
  sRow.append(sLbl, sSel);
  startSlotsEl.appendChild(sRow);
  startSelects.push(sSel);

  // Target row
  const gRow = document.createElement('div');
  gRow.className = 'slot-row';
  const gLbl = document.createElement('span');
  gLbl.className = 'slot-lbl';
  gLbl.textContent = `Slot ${i + 1}`;
  const gSel = document.createElement('select');
  gSel.className = 'slot-select';
  gSel.setAttribute('aria-label', `Target Slot ${i + 1}`);
  createSlotOptions(gSel);
  gSel.addEventListener('change', () => {
    goalPockets[i] = Number(gSel.value);
    refreshPlanner();
  });
  gRow.append(gLbl, gSel);
  goalSlotsEl.appendChild(gRow);
  goalSelects.push(gSel);
}

btnPreset3Tool.addEventListener('click', () => {
  // User's exact example:
  // Slot 1 = Empty, Slot 2 = Tool A (T1), Slot 3 = Tool B (T2), Slot 4 = Tool C (T3)
  // Target: Tool A -> Slot 4, Tool C -> Slot 1 (Slot 2 = Empty, Slot 3 = Tool B)
  sim.setPocketLayout([0, 1, 2, 3]);
  goalPockets = [3, 0, 2, 1];
  refreshPlanner();
});

btnPreset4Tool.addEventListener('click', () => {
  sim.setPocketLayout([1, 2, 3, 4]);
  goalPockets = [1, 2, 3, 4];
  refreshPlanner();
});

btnRunPlan.addEventListener('click', () => {
  sim.executePlan(currentPlan);
});

// Build Subsystem Explorer pills
for (const sub of SUBSYSTEMS) {
  const pill = document.createElement('button');
  pill.className = 'sub-pill';
  pill.dataset.sub = sub.id;
  pill.textContent = sub.title;
  pill.addEventListener('click', () => {
    if (selectedSubsystemId === sub.id) {
      scene.highlightSubsystem(null);
      showInspector(null);
    } else {
      scene.highlightSubsystem(sub.id);
      showInspector(sub);
    }
  });
  subsystemList.appendChild(pill);
}

// Build 4 Tool Cards
const toolCardEls = new Map<
  number,
  {
    card: HTMLElement;
    pocket: HTMLElement;
    btn: HTMLButtonElement;
    usageText: HTMLElement;
    wearFill: HTMLElement;
  }
>();

for (const tool of TOOLS) {
  const card = document.createElement('div');
  card.className = 'tool-card';
  card.innerHTML = `
    <div class="tool-top">
      <div class="tool-title">
        <span class="swatch" style="background:${tool.colorHex}"></span>
        <span>${tool.alias} (${tool.name})</span>
      </div>
      <span class="tool-pocket">P${tool.id}</span>
    </div>
    <div class="tool-kind">${tool.tipLabel}</div>
    <div class="tool-code">Rings: ${tool.codeText}</div>
    <div class="tool-usage-meta"><span class="u-hrs">0.00 h / 10h</span><span class="u-loads">0 loads</span></div>
    <div class="mini-wear-track"><div class="mini-wear-fill"></div></div>
    <button class="tool-action">Load ${tool.alias}</button>
  `;
  const pocket = card.querySelector('.tool-pocket') as HTMLElement;
  const btn = card.querySelector('.tool-action') as HTMLButtonElement;
  const usageText = card.querySelector('.u-hrs') as HTMLElement;
  const loadsText = card.querySelector('.u-loads') as HTMLElement;
  const wearFill = card.querySelector('.mini-wear-fill') as HTMLElement;
  btn.addEventListener('click', () => sim.requestTool(tool.id));
  toolGrid.appendChild(card);
  toolCardEls.set(tool.id, { card, pocket, btn, usageText, wearFill });
  // Store loadsText on dataset reference via card lookup or include it:
  (card as unknown as { _loadsEl: HTMLElement })._loadsEl = loadsText;
}

// Build Usage & Analytics Per-Tool Cards
const usageRowEls = new Map<
  number,
  {
    hrsEl: HTMLElement;
    hmsEl: HTMLElement;
    barEl: HTMLElement;
    badgeEl: HTMLElement;
    statsEl: HTMLElement;
    ratedInput: HTMLInputElement;
  }
>();

for (const tool of TOOLS) {
  const row = document.createElement('div');
  row.className = 'usage-tool-row';
  row.innerHTML = `
    <div class="usage-tool-top">
      <div class="usage-tool-name">
        <span class="swatch" style="background:${tool.colorHex}"></span>
        <div>
          <div>${tool.alias} (${tool.name})</div>
          <div class="usage-tool-sub">${tool.tipLabel} · Code ${tool.physicalBits.join('')}</div>
        </div>
      </div>
      <div class="usage-hrs-readout">
        <strong class="u-hrs-big">0.00 h</strong>
        <span class="u-hms-sub">00m 00s</span>
      </div>
    </div>
    <div class="wear-bar-wrap"><div class="wear-bar-fill"></div></div>
    <div class="usage-tool-foot">
      <span class="status-badge">HEALTHY · 0%</span>
      <span class="u-counts">0 loads · 0 transfers · Slot ${tool.id}</span>
      <label class="rated-life-edit">
        Rated (h):
        <input class="rated-input" type="number" min="0.5" max="500" step="0.5" value="${sim.tracker.tools[tool.id].ratedLifeHours}" />
      </label>
    </div>
  `;
  const hrsEl = row.querySelector('.u-hrs-big') as HTMLElement;
  const hmsEl = row.querySelector('.u-hms-sub') as HTMLElement;
  const barEl = row.querySelector('.wear-bar-fill') as HTMLElement;
  const badgeEl = row.querySelector('.status-badge') as HTMLElement;
  const statsEl = row.querySelector('.u-counts') as HTMLElement;
  const ratedInput = row.querySelector('.rated-input') as HTMLInputElement;

  ratedInput.addEventListener('change', () => {
    sim.tracker.setRatedLife(tool.id, Number(ratedInput.value));
    refreshUsageDashboard();
  });

  usageToolsList.appendChild(row);
  usageRowEls.set(tool.id, { hrsEl, hmsEl, barEl, badgeEl, statsEl, ratedInput });
}

// Build GPIO Telemetry Grid
const GPIO_DEFS = [
  { id: 'gpio_id2', pin: 'GPIO 3 · ID[0]', label: 'S2 Top' },
  { id: 'gpio_id1', pin: 'GPIO 2 · ID[1]', label: 'S1 Mid' },
  { id: 'gpio_id0', pin: 'GPIO 1 · ID[2]', label: 'S0 Bot' },
  { id: 'gpio_ir', pin: 'GPIO 4 · IR', label: 'Index' },
  { id: 'gpio_top', pin: 'GPIO 0 · TOP', label: 'Z_TOP' },
  { id: 'gpio_bot', pin: 'GPIO 14 · BOT', label: 'Z_BOT' },
  { id: 'gpio_en', pin: 'GPIO 7 · EN', label: 'NEMA Hold' },
  { id: 'gpio_pwm', pin: 'GPIO 6 · PWM', label: 'MG90S' },
];

const gpioValueEls = new Map<string, { box: HTMLElement; val: HTMLElement }>();
for (const g of GPIO_DEFS) {
  const box = document.createElement('div');
  box.className = 'gpio-item';
  box.innerHTML = `<span class="pin">${g.pin}</span><span class="val">—</span>`;
  gpioGrid.appendChild(box);
  gpioValueEls.set(g.id, { box, val: box.querySelector('.val') as HTMLElement });
}

// Event bindings
function setModeTab(tab: 'simple' | 'usage' | 'eng'): void {
  btnModeSimple.classList.toggle('active', tab === 'simple');
  btnModeUsage.classList.toggle('active', tab === 'usage');
  btnModeEng.classList.toggle('active', tab === 'eng');

  btnModeSimple.setAttribute('aria-selected', String(tab === 'simple'));
  btnModeUsage.setAttribute('aria-selected', String(tab === 'usage'));
  btnModeEng.setAttribute('aria-selected', String(tab === 'eng'));

  panelSimple.hidden = tab !== 'simple';
  panelUsage.hidden = tab !== 'usage';
  panelEng.hidden = tab !== 'eng';

  workspaceEl.classList.toggle('usage-wide', tab === 'usage');
  setTimeout(() => scene.resize(), 40);
}

btnModeSimple.addEventListener('click', () => setModeTab('simple'));
btnModeUsage.addEventListener('click', () => {
  setModeTab('usage');
  refreshUsageDashboard();
});
btnModeEng.addEventListener('click', () => setModeTab('eng'));

// Usage & Analytics controls
chkPauseClock.checked = sim.tracker.clockPaused;
chkPauseClock.addEventListener('change', () => {
  sim.tracker.setClockPaused(chkPauseClock.checked);
});

document.querySelectorAll('.scale-btn').forEach((btn) => {
  const s = Number((btn as HTMLElement).dataset.scale ?? 1);
  btn.classList.toggle('active', s === sim.tracker.timeScale);
  btn.addEventListener('click', () => {
    sim.tracker.setTimeScale(s);
    document.querySelectorAll('.scale-btn').forEach((b) => {
      b.classList.toggle('active', Number((b as HTMLElement).dataset.scale) === s);
    });
  });
});

document.querySelectorAll('.job-add-btn').forEach((btn) => {
  btn.addEventListener('click', () => {
    const hrs = Number((btn as HTMLElement).dataset.hrs ?? 0.5);
    const val = selJobTool.value;
    const tid = val === 'held' ? (sim.heldTool > 0 ? sim.heldTool : 1) : Number(val);
    sim.tracker.addSimulatedHours(tid, hrs);
    refreshUsageDashboard();
  });
});

btnExportCsv.addEventListener('click', () => {
  const csv = sim.tracker.exportCSV();
  const blob = new Blob([csv], { type: 'text/csv;charset=utf-8;' });
  const url = URL.createObjectURL(blob);
  const a = document.createElement('a');
  a.href = url;
  a.download = 'atc_tool_usage_report.csv';
  a.click();
  URL.revokeObjectURL(url);
  sim.log('Exported tool usage report -> atc_tool_usage_report.csv', 'ok');
});

btnResetUsage.addEventListener('click', () => {
  sim.tracker.resetAll();
  refreshUsageDashboard();
  sim.log('All tool usage counters and activity logs cleared.', 'info');
});

btnEstop.addEventListener('click', () => sim.triggerFault('User pressed Emergency STOP'));
btnRecover.addEventListener('click', () => {
  sim.recover();
  refreshPlanner();
});
btnInit.addEventListener('click', () => sim.runInitScan());
btnDemoCycle.addEventListener('click', () => sim.requestDemoCycle());
btnReturn.addEventListener('click', () => sim.requestReturn());

btnCloseInsp.addEventListener('click', () => {
  scene.highlightSubsystem(null);
  showInspector(null);
});

btnXray.addEventListener('click', () => {
  const next = !scene.xrayHead;
  scene.setXrayHead(next);
  btnXray.classList.toggle('active', next);
});

btnLabels.addEventListener('click', () => {
  scene.showLabels = !scene.showLabels;
  btnLabels.classList.toggle('active', scene.showLabels);
});

btnExplodeToggle.addEventListener('click', () => {
  const open = explodePop.hidden;
  explodePop.hidden = !open;
  btnExplodeToggle.classList.toggle('active', open || scene.explodeAmount > 0);
  if (open && scene.explodeAmount === 0) {
    sliderExplode.value = '65';
    scene.explodeAmount = 0.65;
    valExplode.textContent = '65%';
  } else if (!open && scene.explodeAmount > 0) {
    sliderExplode.value = '0';
    scene.explodeAmount = 0;
    valExplode.textContent = '0%';
    btnExplodeToggle.classList.remove('active');
  }
});

sliderExplode.addEventListener('input', () => {
  const v = Number(sliderExplode.value);
  scene.explodeAmount = v / 100;
  valExplode.textContent = `${v}%`;
  btnExplodeToggle.classList.toggle('active', v > 0);
});

document.querySelectorAll('.cam-btn').forEach((btn) => {
  btn.addEventListener('click', () => {
    document.querySelectorAll('.cam-btn').forEach((b) => b.classList.remove('active'));
    btn.classList.add('active');
    const key = (btn as HTMLElement).dataset.cam ?? 'iso';
    scene.setCameraPreset(key);
  });
});

// Engineering manual controls
chkInterlock.addEventListener('change', () => {
  sim.interlockEnabled = chkInterlock.checked;
  sim.mode = chkInterlock.checked ? 'AUTO' : 'BENCH';
  sim.log(
    chkInterlock.checked
      ? 'AUTO Interlock ENABLED (Z_TOP required to spin carousel)'
      : 'BENCH Mode: Interlock relaxed for manual actuator testing',
  );
});

sliderMag.addEventListener('input', () => sim.setManualMag(Number(sliderMag.value)));
sliderCrank.addEventListener('input', () => sim.setManualCrank(Number(sliderCrank.value)));
sliderLatch.addEventListener('input', () => sim.setManualLatch(Number(sliderLatch.value)));
sliderSpeed.addEventListener('input', () => {
  sim.speedMultiplier = Number(sliderSpeed.value);
  engSpeedVal.textContent = `${sim.speedMultiplier.toFixed(1)}×`;
});

btnClearLog.addEventListener('click', () => {
  consoleLog.innerHTML = '';
});

consoleForm.addEventListener('submit', (e) => {
  e.preventDefault();
  const cmd = consoleInput.value.trim();
  if (!cmd) return;
  sim.runSerialCommand(cmd);
  consoleInput.value = '';
});

document.querySelectorAll('.cmd-chip').forEach((chip) => {
  chip.addEventListener('click', () => {
    const cmd = (chip as HTMLElement).dataset.cmd ?? '';
    sim.runSerialCommand(cmd);
  });
});

let lastEventCount = -1;

function refreshUsageDashboard(): void {
  const tr = sim.tracker;
  const totalHrs = tr.getTotalHours();
  let totalSec = 0;
  for (const t of TOOLS) totalSec += tr.tools[t.id].usageSeconds;

  kpiTotalHrs.textContent = formatHours(totalSec);
  kpiTotalHms.textContent = tr.clockPaused
    ? `${formatDurationCompact(totalSec)} (paused)`
    : `${formatDurationCompact(totalSec)} logged`;

  kpiChanges.textContent = String(tr.getTotalLoads());
  const totalTransfers = TOOLS.reduce((acc, t) => acc + tr.tools[t.id].transferCount, 0);
  kpiTransfers.textContent = `${totalTransfers} slot transfers`;

  const top = tr.getMostUsedTool();
  if (top) {
    const spec = TOOLS[top.toolId - 1];
    kpiTopTool.textContent = `${spec.alias} (${spec.name})`;
    const share = totalHrs > 0 ? Math.round((top.hours / totalHrs) * 100) : 0;
    kpiTopHrs.textContent = `${top.hours.toFixed(2)} h (${share}% of total)`;
  } else {
    kpiTopTool.textContent = '—';
    kpiTopHrs.textContent = 'Load a tool to track';
  }

  kpiZStrokes.textContent = `${tr.machine.totalZStrokes} Z`;
  kpiMagDeg.textContent = `${Math.round(tr.machine.totalMagDegrees)}° carousel`;

  for (const tool of TOOLS) {
    const row = usageRowEls.get(tool.id);
    if (!row) continue;
    const rec = tr.tools[tool.id];
    const wear = tr.getWearPct(tool.id);
    const status = tr.getWearStatus(tool.id);

    row.hrsEl.textContent = formatHours(rec.usageSeconds);
    row.hmsEl.textContent = formatDurationCompact(rec.usageSeconds);
    row.barEl.style.width = `${wear.toFixed(1)}%`;
    row.barEl.className = `wear-bar-fill ${status === 'ok' ? '' : status}`;

    const label =
      status === 'crit' ? `REPLACE · ${wear.toFixed(0)}%` : status === 'warn' ? `SERVICE SOON · ${wear.toFixed(0)}%` : `HEALTHY · ${wear.toFixed(0)}%`;
    row.badgeEl.textContent = label;
    row.badgeEl.className = `status-badge ${status === 'ok' ? '' : status}`;

    const pIdx = sim.pocketTools.indexOf(tool.id);
    const loc =
      sim.heldTool === tool.id ? 'In Spindle' : pIdx >= 0 ? `Slot ${pIdx + 1}` : 'Off-Machine';
    row.statsEl.textContent = `${rec.loadCount} loads · ${rec.transferCount} transfers · ${loc}`;

    if (document.activeElement !== row.ratedInput) {
      row.ratedInput.value = String(rec.ratedLifeHours);
    }
  }

  // Render event log when changed
  if (tr.events.length !== lastEventCount || tr.events.length === 0) {
    lastEventCount = tr.events.length;
    usageEventCount.textContent = `${tr.events.length} events`;
    if (tr.events.length === 0) {
      usageLogEl.innerHTML =
        '<div class="usage-log-empty">No tool events recorded yet. Load a tool or run a rearrangement plan to begin tracking.</div>';
    } else {
      usageLogEl.innerHTML = '';
      for (const ev of tr.events.slice(0, 40)) {
        const item = document.createElement('div');
        item.className = 'usage-log-item';
        item.innerHTML = `<span class="ev-time">${ev.timestamp}</span><span class="ev-tag ${ev.kind}">${ev.kind}</span><span>${ev.detail}</span>`;
        usageLogEl.appendChild(item);
      }
    }
  }
}

let lastPocketSignature = '';
let lastHeldTool = -1;
let lastBusyState = false;

// Sync UI every animation frame
function updateUI(): void {
  const busy = sim.isBusy();

  // Refresh planner UI when pockets/held/busy change
  const sig = `${sim.pocketTools.join(',')}|${sim.heldTool}|${busy ? 1 : 0}|${sim.faulted ? 1 : 0}`;
  if (sig !== lastPocketSignature || sim.heldTool !== lastHeldTool || busy !== lastBusyState) {
    lastPocketSignature = sig;
    lastHeldTool = sim.heldTool;
    lastBusyState = busy;
    for (let i = 0; i < 4; i++) {
      startSelects[i].value = String(sim.pocketTools[i]);
      startSelects[i].disabled = busy;
      goalSelects[i].disabled = busy;
    }
    btnPreset3Tool.disabled = busy;
    btnPreset4Tool.disabled = busy;
    if (!busy) {
      refreshPlanner();
    } else {
      btnRunPlan.disabled = true;
    }
  }

  // Status pill
  lampState.className = 'lamp';
  if (sim.faulted) {
    lampState.classList.add('fault');
    txtState.textContent = 'FAULT · STOPPED';
  } else if (busy) {
    lampState.classList.add('busy');
    txtState.textContent = `${sim.mode} · RUNNING`;
  } else {
    txtState.textContent = `${sim.mode} · READY`;
  }

  // Fault banner
  faultBanner.hidden = !sim.faulted;
  if (sim.faulted) faultMsg.textContent = sim.faultReason;

  // Narration HUD
  stepBadge.textContent = sim.narrationBadge;
  stepBadge.classList.toggle('running', busy);
  if (sim.heldTool) {
    const tSpec = TOOLS[sim.heldTool - 1];
    const tRec = sim.tracker.tools[sim.heldTool];
    spindleChip.textContent = `Spindle: ${tSpec.alias} · ${formatDurationCompact(sim.tracker.activeSessionSeconds)} (${formatHours(tRec.usageSeconds)})`;
  } else {
    spindleChip.textContent = 'Spindle: Empty';
  }
  narrationTitle.textContent = sim.narrationTitle;
  narrationDesc.textContent = sim.collisionWarning
    ? `${sim.narrationDesc} ⚠ ${sim.collisionWarning}`
    : sim.narrationDesc;

  progressTrack.hidden = !busy;
  if (busy) {
    progressFill.style.width = `${sim.getProgress()}%`;
  }

  // Map & tool cards
  mapBadge.textContent = sim.mapValid ? 'Map Synced' : 'Map Needs Scan';
  btnInit.disabled = busy || sim.faulted || sim.heldTool !== 0;
  btnDemoCycle.disabled = busy || sim.faulted;
  btnReturn.disabled = busy || sim.faulted || sim.heldTool === 0;
  const retDest = sim.returnPocket >= 0 && sim.pocketTools[sim.returnPocket] === 0
    ? sim.returnPocket
    : sim.pocketTools.indexOf(0);
  btnReturn.textContent = sim.heldTool
    ? `Return Held ${TOOLS[sim.heldTool - 1].alias} to Slot ${retDest + 1}`
    : 'Return Held Tool to Empty Pocket';

  for (const tool of TOOLS) {
    const els = toolCardEls.get(tool.id);
    if (!els) continue;
    const isHeld = sim.heldTool === tool.id;
    const pIdx = sim.pocketTools.indexOf(tool.id);
    const isAbsent = !isHeld && pIdx < 0;
    const isAtStation = !isHeld && pIdx === sim.pocket && sim.irActive;

    els.card.classList.toggle('held', isHeld);
    els.card.classList.toggle('at-station', isAtStation);
    els.card.classList.toggle('absent', isAbsent);
    els.pocket.textContent = isHeld ? 'HELD' : pIdx >= 0 ? `Slot ${pIdx + 1}` : 'OFF';

    // Update mini usage bar & hours on tool card
    const rec = sim.tracker.tools[tool.id];
    const wear = sim.tracker.getWearPct(tool.id);
    const status = sim.tracker.getWearStatus(tool.id);
    els.usageText.textContent = `${formatHours(rec.usageSeconds)} / ${rec.ratedLifeHours}h`;
    const loadsEl = (els.card as unknown as { _loadsEl?: HTMLElement })._loadsEl;
    if (loadsEl) loadsEl.textContent = `${rec.loadCount} loads`;
    els.wearFill.style.width = `${wear.toFixed(1)}%`;
    els.wearFill.className = `mini-wear-fill ${status === 'ok' ? '' : status}`;

    if (isHeld) {
      els.btn.textContent = 'In Spindle';
      els.btn.disabled = true;
    } else if (isAbsent) {
      els.btn.textContent = 'Not Installed';
      els.btn.disabled = true;
    } else {
      els.btn.textContent = sim.heldTool ? `Swap to ${tool.alias}` : `Load ${tool.alias}`;
      els.btn.disabled = busy || sim.faulted;
    }
  }

  if (!panelUsage.hidden) {
    refreshUsageDashboard();
  }

  // Simple Sensors
  const [b2, b1, b0] = sim.physicalBits;
  bitS2.textContent = `S2: ${b2}`;
  bitS1.textContent = `S1: ${b1}`;
  bitS0.textContent = `S0: ${b0}`;
  bitS2.classList.toggle('on', b2 === 1);
  bitS1.classList.toggle('on', b1 === 1);
  bitS0.classList.toggle('on', b0 === 1);

  const bitStr = `${b2}${b1}${b0}`;
  if (sim.sensedTool === 0) {
    valIdReadout.textContent = `Empty (${bitStr})`;
    valIdReadout.classList.remove('lit');
  } else if (sim.sensedTool === 255) {
    valIdReadout.textContent = `Fault Code (${bitStr})`;
    valIdReadout.classList.remove('lit');
  } else {
    valIdReadout.textContent = `${TOOLS[sim.sensedTool - 1].alias} · T${sim.sensedTool} (${bitStr})`;
    valIdReadout.classList.add('lit');
  }

  valIrSimple.textContent = sim.irActive ? 'Aligned (Hole)' : 'Blocked (Disc)';
  valIrSimple.classList.toggle('lit', sim.irActive);
  valPocketSimple.textContent = sim.irActive
    ? `Station: Pocket P${sim.pocket + 1}`
    : 'Between pockets';

  const zTravelMm = sim.carriageDeltaY - KINEMATICS.zBottomDeltaY;
  valZSimple.textContent = sim.zTopPressed
    ? 'Z_TOP (Clear)'
    : sim.zBottomPressed
      ? 'Z_BOTTOM (Engaged)'
      : 'Mid-Stroke';
  valZSimple.classList.toggle('lit', sim.zTopPressed || sim.zBottomPressed);
  valZMm.textContent = `${zTravelMm.toFixed(1)} mm · Crank ${sim.crankAngleDeg >= 0 ? '+' : ''}${sim.crankAngleDeg.toFixed(1)}°`;

  const latchClosed = sim.latchAngleDeg < -25;
  valLatchSimple.textContent = latchClosed
    ? 'CLOSED (Locked)'
    : sim.latchAngleDeg < -5
      ? 'Moving...'
      : 'OPEN (0°)';
  valLatchSimple.classList.toggle('lit', latchClosed);
  valLatchSub.textContent = `MG90S ${sim.servoUs} µs`;

  // Engineering panel sliders & GPIOs
  if (document.activeElement !== sliderMag) {
    const wrapped = ((sim.magAngleDeg % 360) + 360) % 360;
    const signed = wrapped > 180 ? wrapped - 360 : wrapped;
    sliderMag.value = signed.toFixed(1);
  }
  if (document.activeElement !== sliderCrank) {
    sliderCrank.value = sim.crankAngleDeg.toFixed(1);
  }
  if (document.activeElement !== sliderLatch) {
    sliderLatch.value = sim.latchAngleDeg.toFixed(1);
  }
  chkInterlock.checked = sim.interlockEnabled;
  engMagVal.textContent = `${sim.magAngleDeg.toFixed(1)}°`;
  engCrankVal.textContent = `${sim.crankAngleDeg >= 0 ? '+' : ''}${sim.crankAngleDeg.toFixed(1)}° (${zTravelMm.toFixed(1)} mm)`;
  engLatchVal.textContent = `${sim.latchAngleDeg.toFixed(1)}° (${sim.servoUs} µs)`;

  const setGpio = (id: string, text: string, active: boolean) => {
    const item = gpioValueEls.get(id);
    if (!item) return;
    item.val.textContent = text;
    item.box.classList.toggle('active', active);
  };
  setGpio('gpio_id2', b2 ? 'LOW (1)' : 'HIGH (0)', b2 === 1);
  setGpio('gpio_id1', b1 ? 'LOW (1)' : 'HIGH (0)', b1 === 1);
  setGpio('gpio_id0', b0 ? 'LOW (1)' : 'HIGH (0)', b0 === 1);
  setGpio('gpio_ir', sim.irActive ? 'HOLE (1)' : 'DISC (0)', sim.irActive);
  setGpio('gpio_top', sim.zTopPressed ? 'PRESSED' : 'OPEN', sim.zTopPressed);
  setGpio('gpio_bot', sim.zBottomPressed ? 'PRESSED' : 'OPEN', sim.zBottomPressed);
  setGpio('gpio_en', sim.zEnabled ? 'LOW (HOLD)' : 'HIGH (FREE)', sim.zEnabled);
  setGpio('gpio_pwm', `${sim.servoUs} µs`, latchClosed);
}

async function bootstrap(): Promise<void> {
  // Initialize default with 3-tool example? Keep 4-tool default or 3-tool?
  // Refresh planner initially so it's ready.
  refreshPlanner();
  try {
    narrationTitle.textContent = 'Loading 3D CAD Twin...';
    narrationDesc.textContent = 'Streaming Fusion 360 mesh geometry (7.5 MB GLB).';
    await scene.loadModel('/models/atc.glb');
    narrationTitle.textContent = 'Ready to Change Tools';
    narrationDesc.textContent =
      'Try "Load 3-Tool Example" in the Slot Rearrangement Planner, or click any tool card to run a swap.';
  } catch (err) {
    narrationTitle.textContent = '3D Model Load Failed';
    narrationDesc.textContent = err instanceof Error ? err.message : String(err);
    sim.log(`Model load error: ${narrationDesc.textContent}`, 'err');
  }

  let prev = performance.now();
  const loop = (now: number) => {
    const dt = Math.min(0.15, (now - prev) / 1000);
    prev = now;
    sim.update(dt);
    scene.syncFromSim(sim, dt);
    updateUI();
    requestAnimationFrame(loop);
  };
  requestAnimationFrame(loop);
}

bootstrap();
