import { TOOLS } from './atcData';

export interface ToolUsageRecord {
  toolId: 1 | 2 | 3 | 4;
  usageSeconds: number;
  loadCount: number;
  transferCount: number;
  ratedLifeHours: number;
  lastUsedAt: string | null;
}

export interface UsageEvent {
  timestamp: string;
  kind: 'LOAD' | 'UNLOAD' | 'TRANSFER' | 'JOB' | 'ALERT';
  toolId: number;
  detail: string;
}

export interface MachineUsageStats {
  totalZStrokes: number;
  totalMagDegrees: number;
  totalToolChanges: number;
}

interface PersistedUsageState {
  version: number;
  timeScale: number;
  clockPaused: boolean;
  tools: Record<number, ToolUsageRecord>;
  machine: MachineUsageStats;
  events: UsageEvent[];
}

const STORAGE_KEY = 'atc_digital_twin_usage_v1';

const DEFAULT_RATED_LIFE: Record<number, number> = {
  1: 10, // T1 Flat End Mill
  2: 12, // T2 Drill Point
  3: 15, // T3 Ball Nose Mill
  4: 8,  // T4 90° Chamfer Mill
};

export function formatHours(seconds: number): string {
  const hrs = seconds / 3600;
  if (hrs >= 100) return `${hrs.toFixed(1)} h`;
  return `${hrs.toFixed(2)} h`;
}

export function formatDurationCompact(seconds: number): string {
  const total = Math.max(0, Math.floor(seconds));
  const h = Math.floor(total / 3600);
  const m = Math.floor((total % 3600) / 60);
  const s = total % 60;
  const pad = (n: number) => String(n).padStart(2, '0');
  if (h > 0) return `${h}h ${pad(m)}m ${pad(s)}s`;
  return `${pad(m)}m ${pad(s)}s`;
}

function nowTimeLabel(): string {
  return new Date().toLocaleTimeString([], {
    hour: '2-digit',
    minute: '2-digit',
    second: '2-digit',
  });
}

export class UsageTracker {
  public timeScale = 1; // 1 = real time, 60 = 1s->1m, 3600 = 1s->1h
  public clockPaused = false;
  public tools: Record<number, ToolUsageRecord> = {};
  public machine: MachineUsageStats = {
    totalZStrokes: 0,
    totalMagDegrees: 0,
    totalToolChanges: 0,
  };
  public events: UsageEvent[] = [];

  // Current spindle session seconds (real-scaled seconds since tool was picked)
  public activeSessionSeconds = 0;
  private alertedTools = new Set<number>();
  private lastPersistAt = 0;
  private dirty = false;

  constructor() {
    this.initDefaults();
    this.load();
  }

  private initDefaults(): void {
    this.tools = {};
    for (const t of TOOLS) {
      this.tools[t.id] = {
        toolId: t.id,
        usageSeconds: 0,
        loadCount: 0,
        transferCount: 0,
        ratedLifeHours: DEFAULT_RATED_LIFE[t.id] ?? 10,
        lastUsedAt: null,
      };
    }
    this.machine = {
      totalZStrokes: 0,
      totalMagDegrees: 0,
      totalToolChanges: 0,
    };
    this.events = [];
    this.alertedTools.clear();
  }

  private load(): void {
    try {
      const raw = localStorage.getItem(STORAGE_KEY);
      if (!raw) return;
      const parsed = JSON.parse(raw) as Partial<PersistedUsageState>;
      if (parsed.version !== 1) return;
      if (typeof parsed.timeScale === 'number' && parsed.timeScale > 0) {
        this.timeScale = parsed.timeScale;
      }
      if (typeof parsed.clockPaused === 'boolean') {
        this.clockPaused = parsed.clockPaused;
      }
      if (parsed.tools) {
        for (const t of TOOLS) {
          const saved = parsed.tools[t.id];
          if (saved && typeof saved.usageSeconds === 'number') {
            this.tools[t.id] = {
              toolId: t.id,
              usageSeconds: Math.max(0, saved.usageSeconds),
              loadCount: Math.max(0, saved.loadCount ?? 0),
              transferCount: Math.max(0, saved.transferCount ?? 0),
              ratedLifeHours: Math.max(0.5, saved.ratedLifeHours ?? DEFAULT_RATED_LIFE[t.id]),
              lastUsedAt: saved.lastUsedAt ?? null,
            };
            if (this.getWearPct(t.id) >= 90) this.alertedTools.add(t.id);
          }
        }
      }
      if (parsed.machine) {
        this.machine = {
          totalZStrokes: Math.max(0, parsed.machine.totalZStrokes ?? 0),
          totalMagDegrees: Math.max(0, parsed.machine.totalMagDegrees ?? 0),
          totalToolChanges: Math.max(0, parsed.machine.totalToolChanges ?? 0),
        };
      }
      if (Array.isArray(parsed.events)) {
        this.events = parsed.events.slice(0, 100);
      }
    } catch {
      // Ignore malformed storage
    }
  }

  public save(force = false): void {
    const now = performance.now();
    if (!force && (!this.dirty || now - this.lastPersistAt < 1000)) return;
    this.lastPersistAt = now;
    this.dirty = false;
    try {
      const payload: PersistedUsageState = {
        version: 1,
        timeScale: this.timeScale,
        clockPaused: this.clockPaused,
        tools: this.tools,
        machine: this.machine,
        events: this.events.slice(0, 100),
      };
      localStorage.setItem(STORAGE_KEY, JSON.stringify(payload));
    } catch {
      // Ignore quota issues
    }
  }

  private pushEvent(kind: UsageEvent['kind'], toolId: number, detail: string): void {
    this.events.unshift({
      timestamp: nowTimeLabel(),
      kind,
      toolId,
      detail,
    });
    if (this.events.length > 100) this.events.pop();
    this.dirty = true;
    this.save(true);
  }

  private checkWearAlert(toolId: number): void {
    const pct = this.getWearPct(toolId);
    if (pct >= 90 && !this.alertedTools.has(toolId)) {
      this.alertedTools.add(toolId);
      const t = TOOLS[toolId - 1];
      this.pushEvent(
        'ALERT',
        toolId,
        `${t.alias} (${t.name}) reached ${pct.toFixed(0)}% of rated ${this.tools[toolId].ratedLifeHours}h life — service/replace soon.`,
      );
    }
  }

  public tick(dtSec: number, heldToolId: number): void {
    if (this.clockPaused || heldToolId < 1 || heldToolId > 4) return;
    const rec = this.tools[heldToolId];
    if (!rec) return;
    const delta = dtSec * this.timeScale;
    rec.usageSeconds += delta;
    rec.lastUsedAt = nowTimeLabel();
    this.activeSessionSeconds += delta;
    this.dirty = true;
    this.checkWearAlert(heldToolId);
    this.save(false);
  }

  public recordLoad(toolId: number, pocketIdx: number): void {
    const rec = this.tools[toolId];
    if (!rec) return;
    rec.loadCount += 1;
    rec.lastUsedAt = nowTimeLabel();
    this.machine.totalToolChanges += 1;
    this.activeSessionSeconds = 0;
    const t = TOOLS[toolId - 1];
    this.pushEvent('LOAD', toolId, `Loaded ${t.alias} (${t.name}) into spindle from Slot ${pocketIdx + 1}`);
  }

  public recordUnload(toolId: number, pocketIdx: number): void {
    const rec = this.tools[toolId];
    if (!rec) return;
    rec.lastUsedAt = nowTimeLabel();
    const t = TOOLS[toolId - 1];
    const durStr = formatDurationCompact(this.activeSessionSeconds);
    this.pushEvent(
      'UNLOAD',
      toolId,
      `Returned ${t.alias} (${t.name}) to Slot ${pocketIdx + 1} (session ${durStr})`,
    );
    this.activeSessionSeconds = 0;
  }

  public recordTransfer(toolId: number, fromPocket: number, toPocket: number): void {
    const rec = this.tools[toolId];
    if (!rec) return;
    rec.transferCount += 1;
    const t = TOOLS[toolId - 1];
    this.pushEvent(
      'TRANSFER',
      toolId,
      `Transferred ${t.alias} (${t.name}) from Slot ${fromPocket + 1} → Slot ${toPocket + 1}`,
    );
  }

  public recordZStroke(count = 1): void {
    this.machine.totalZStrokes += count;
    this.dirty = true;
    this.save(false);
  }

  public recordMagRotation(deg: number): void {
    this.machine.totalMagDegrees += Math.abs(deg);
    this.dirty = true;
    this.save(false);
  }

  public addSimulatedHours(toolId: number, hours: number): void {
    const rec = this.tools[toolId];
    if (!rec || hours <= 0) return;
    rec.usageSeconds += hours * 3600;
    rec.loadCount += 1;
    rec.lastUsedAt = nowTimeLabel();
    this.machine.totalToolChanges += 1;
    const t = TOOLS[toolId - 1];
    this.pushEvent(
      'JOB',
      toolId,
      `Logged +${hours.toFixed(2)}h machining cycle on ${t.alias} (${t.name})`,
    );
    this.checkWearAlert(toolId);
  }

  public setRatedLife(toolId: number, hours: number): void {
    const rec = this.tools[toolId];
    if (!rec || !Number.isFinite(hours) || hours <= 0) return;
    rec.ratedLifeHours = Math.min(500, Math.max(0.5, hours));
    if (this.getWearPct(toolId) < 90) this.alertedTools.delete(toolId);
    this.dirty = true;
    this.save(true);
    this.checkWearAlert(toolId);
  }

  public setTimeScale(scale: number): void {
    this.timeScale = scale;
    this.dirty = true;
    this.save(true);
  }

  public setClockPaused(paused: boolean): void {
    this.clockPaused = paused;
    this.dirty = true;
    this.save(true);
  }

  public getTotalHours(): number {
    let totalSec = 0;
    for (const t of TOOLS) {
      totalSec += this.tools[t.id]?.usageSeconds ?? 0;
    }
    return totalSec / 3600;
  }

  public getTotalLoads(): number {
    let loads = 0;
    for (const t of TOOLS) {
      loads += this.tools[t.id]?.loadCount ?? 0;
    }
    return loads;
  }

  public getWearPct(toolId: number): number {
    const rec = this.tools[toolId];
    if (!rec || rec.ratedLifeHours <= 0) return 0;
    return Math.min(100, (rec.usageSeconds / 3600 / rec.ratedLifeHours) * 100);
  }

  public getWearStatus(toolId: number): 'ok' | 'warn' | 'crit' {
    const pct = this.getWearPct(toolId);
    if (pct >= 90) return 'crit';
    if (pct >= 70) return 'warn';
    return 'ok';
  }

  public getMostUsedTool(): { toolId: number; hours: number } | null {
    let bestId = 0;
    let bestSec = 0;
    for (const t of TOOLS) {
      const sec = this.tools[t.id]?.usageSeconds ?? 0;
      if (sec > bestSec) {
        bestSec = sec;
        bestId = t.id;
      }
    }
    if (!bestId) return null;
    return { toolId: bestId, hours: bestSec / 3600 };
  }

  public exportCSV(): string {
    const header = [
      'Tool ID',
      'Alias',
      'Type',
      'Usage Hours',
      'Usage Seconds',
      'Rated Life (Hours)',
      'Remaining (Hours)',
      'Wear (%)',
      'Load Count',
      'Slot Transfers',
      'Last Used',
    ].join(',');

    const rows = TOOLS.map((t) => {
      const r = this.tools[t.id];
      const hrs = r.usageSeconds / 3600;
      const rem = Math.max(0, r.ratedLifeHours - hrs);
      const wear = this.getWearPct(t.id);
      return [
        t.name,
        t.alias,
        `"${t.tipLabel}"`,
        hrs.toFixed(4),
        r.usageSeconds.toFixed(1),
        r.ratedLifeHours.toFixed(2),
        rem.toFixed(4),
        wear.toFixed(1),
        r.loadCount,
        r.transferCount,
        `"${r.lastUsedAt ?? 'Never'}"`,
      ].join(',');
    });

    return [
      header,
      ...rows,
      '',
      'Machine Summary',
      `Total Spindle Hours,${this.getTotalHours().toFixed(4)}`,
      `Total Tool Changes,${this.machine.totalToolChanges}`,
      `Total Z-Axis Strokes,${this.machine.totalZStrokes}`,
      `Total Carousel Degrees,${this.machine.totalMagDegrees.toFixed(1)}`,
    ].join('\n');
  }

  public resetAll(): void {
    this.initDefaults();
    this.activeSessionSeconds = 0;
    this.dirty = true;
    this.save(true);
  }
}
