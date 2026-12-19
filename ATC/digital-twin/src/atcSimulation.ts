import { KINEMATICS, TOOLS } from './atcData';
import type { PlanResult } from './slotPlanner';
import { UsageTracker } from './usageTracker';

export type MachineMode = 'DISARMED' | 'BENCH' | 'AUTO';

export interface SimStep {
  title: string;
  description: string;
  focusSubsystem?: string;
  kind:
    | 'crank'
    | 'mag'
    | 'latch'
    | 'wait'
    | 'attach'
    | 'release'
    | 'record_pocket'
    | 'log';
  targetDeg?: number;
  durationSec?: number;
  toolId?: number;
  pocketIdx?: number;
  logMsg?: string;
  transferMeta?: { toolId: number; fromPocket: number; toPocket: number };
}

export interface LogEntry {
  text: string;
  kind: 'info' | 'tx' | 'ok' | 'err';
}

export interface ToolPose {
  id: 1 | 2 | 3 | 4;
  x: number;
  y: number;
  z: number;
  rotY: number;
  visible: boolean;
}

const CRANK_PHI0 = Math.atan2(KINEMATICS.crankDy0, -KINEMATICS.crankDz0);

export function crankDegToDeltaY(deg: number): number {
  const rad = (deg * Math.PI) / 180;
  return KINEMATICS.crankRadius * (Math.sin(rad + CRANK_PHI0) - Math.sin(CRANK_PHI0));
}

export function normalizeDeg(deg: number): number {
  let d = ((deg % 360) + 360) % 360;
  if (d > 180) d -= 360;
  return d;
}

export function shortestAngleTarget(currentDeg: number, desiredMod360: number): number {
  const diff = normalizeDeg(desiredMod360 - currentDeg);
  return currentDeg + diff;
}

export class ATCSimulation {
  // Firmware state
  public mode: MachineMode = 'AUTO';
  public interlockEnabled = true;
  public faulted = false;
  public faultReason = '';
  public mapValid = true;
  public pocket = 0; // 0..3 -> P1..P4
  public pocketTools: (number | 0)[] = [1, 2, 3, 4]; // physical tools in each pocket
  public inventory: number[] = [1, 2, 3, 4]; // firmware RAM map
  public heldTool = 0; // 0 = empty, 1..4 = T1..T4
  public returnPocket = -1;
  public zEnabled = true;
  public speedMultiplier = 1.0;

  // Physical mechanism positions
  public magAngleDeg = 0.0; // 0 = P1 at (75,0); -90 = P2; -180 = P3; -270 = P4
  public crankAngleDeg: number = KINEMATICS.crankMaxDeg; // starts at Z_TOP
  public latchAngleDeg: number = KINEMATICS.latchOpenDeg; // 0 = OPEN, -53.5 = CLOSED
  public carriageDeltaY = crankDegToDeltaY(KINEMATICS.crankMaxDeg);

  // Derived physical sensor states
  public leverAnglesDeg: [number, number, number] = [0, 0, 0]; // [S0, S1, S2]
  public physicalBits: [0 | 1, 0 | 1, 0 | 1] = [0, 0, 1]; // [S2, S1, S0]
  public sensedTool = 1;
  public irActive = true;
  public zTopPressed = true;
  public zBottomPressed = false;
  public servoUs: number = KINEMATICS.latchOpenUs;
  public collisionWarning = '';

  // Sequence execution
  public queue: SimStep[] = [];
  public totalQueueSteps = 0;
  public completedQueueSteps = 0;
  public currentStep: SimStep | null = null;
  private stepElapsed = 0;
  private startMagDeg = 0;
  private startCrankDeg = 0;
  private startLatchDeg = 0;

  // Narration & Console
  public narrationBadge = 'READY';
  public narrationTitle = 'Ready to Change Tools';
  public narrationDesc =
    'Select any tool card (T1–T4) to run a full automated tool change, or click any 3D component to see how it works.';
  public activeSubsystem: string | null = null;
  public logs: LogEntry[] = [];
  public tracker: UsageTracker;

  private onLogCb?: (entry: LogEntry) => void;

  constructor(onLog?: (entry: LogEntry) => void, tracker?: UsageTracker) {
    this.onLogCb = onLog;
    this.tracker = tracker ?? new UsageTracker();
    this.evaluateSensors();
    this.log('HH4 Glyph C6 Digital Twin initialized | AUTO | Map synced (P1..P4)', 'ok');
  }

  public log(text: string, kind: LogEntry['kind'] = 'info'): void {
    const entry: LogEntry = { text, kind };
    this.logs.push(entry);
    if (this.logs.length > 200) this.logs.shift();
    this.onLogCb?.(entry);
  }

  public isBusy(): boolean {
    return this.currentStep !== null || this.queue.length > 0;
  }

  public getProgress(): number {
    if (this.totalQueueSteps === 0) return 0;
    return Math.min(100, Math.round((this.completedQueueSteps / this.totalQueueSteps) * 100));
  }

  public getToolPoses(): ToolPose[] {
    const poses: ToolPose[] = [];
    for (const t of TOOLS) {
      if (this.heldTool === t.id) {
        poses.push({
          id: t.id,
          x: KINEMATICS.changeStation[0],
          y: this.carriageDeltaY - KINEMATICS.zBottomDeltaY,
          z: KINEMATICS.changeStation[1],
          rotY: 0,
          visible: true,
        });
      } else {
        const pIdx = this.pocketTools.indexOf(t.id);
        if (pIdx < 0) {
          poses.push({ id: t.id, x: 0, y: 0, z: 0, rotY: 0, visible: false });
          continue;
        }
        const baseDeg = pIdx * 90;
        const worldDeg = baseDeg + this.magAngleDeg;
        const rad = (worldDeg * Math.PI) / 180;
        poses.push({
          id: t.id,
          x: KINEMATICS.magCenter[0] + KINEMATICS.magRadius * Math.cos(rad),
          y: 0,
          z: -KINEMATICS.magRadius * Math.sin(rad),
          rotY: (this.magAngleDeg * Math.PI) / 180,
          visible: true,
        });
      }
    }
    return poses;
  }

  public evaluateSensors(): void {
    this.carriageDeltaY = crankDegToDeltaY(this.crankAngleDeg);
    this.zTopPressed = this.carriageDeltaY >= 38.0;
    this.zBottomPressed = this.carriageDeltaY <= -35.8;

    // Servo pulse interpolation (0 deg -> 1100 us, -53.5 deg -> 1850 us)
    const latchRatio = Math.max(0, Math.min(1, this.latchAngleDeg / KINEMATICS.latchCloseDeg));
    this.servoUs = Math.round(
      KINEMATICS.latchOpenUs + latchRatio * (KINEMATICS.latchCloseUs - KINEMATICS.latchOpenUs),
    );

    // IR index hole sensor: holes align whenever magAngleDeg mod 90 is near 0
    const mod90 = ((this.magAngleDeg % 90) + 90) % 90;
    const dist90 = Math.min(mod90, 90 - mod90);
    this.irActive = dist90 <= KINEMATICS.irHoleHalfAngleDeg;

    // Determine nearest aligned pocket index (0..3) when IR active
    if (this.irActive) {
      const idx = Math.round(-this.magAngleDeg / 90);
      this.pocket = ((idx % 4) + 4) % 4;
    }

    // Physical 3-bit ID switches (S0 at y=51, S1 at y=64, S2 at y=77)
    // Lever tip sits at (88.7, y, 0); code disk radius = 16 mm
    const poses = this.getToolPoses();
    let s0: 0 | 1 = 0;
    let s1: 0 | 1 = 0;
    let s2: 0 | 1 = 0;
    let bestOverlap = 0;

    for (const pose of poses) {
      if (!pose.visible) continue;
      const distToTip = Math.hypot(pose.x - 88.7, pose.z);
      if (distToTip < 15.8 && pose.y < 26.0) {
        const spec = TOOLS[pose.id - 1];
        const overlap = 15.8 - distToTip;
        if (overlap > bestOverlap) {
          bestOverlap = overlap;
          // Check disk height overlap (disk heights ~50.4, 64.0, 77.0)
          if (spec.physicalBits[2] && pose.y < 14) s0 = 1;
          if (spec.physicalBits[1] && pose.y < 20) s1 = 1;
          if (spec.physicalBits[0] && pose.y < 24) s2 = 1;
        }
      }
    }

    this.physicalBits = [s2, s1, s0];
    // Target lever angles: S0=bits[2], S1=bits[1], S2=bits[0]
    this.leverAnglesDeg = [
      s0 ? KINEMATICS.leverPressDeg : 0,
      s1 ? KINEMATICS.leverPressDeg : 0,
      s2 ? KINEMATICS.leverPressDeg : 0,
    ];

    const codeNum = (s2 << 2) | (s1 << 1) | s0;
    const decodeMap: Record<number, number> = { 0: 0, 1: 1, 2: 2, 4: 3, 3: 4 };
    this.sensedTool = decodeMap[codeNum] ?? 255;

    // Check physical collision if head is lowered into magazine while carousel is off-station
    this.collisionWarning = '';
    if (!this.zTopPressed && this.carriageDeltaY < 14.0 && !this.irActive) {
      this.collisionWarning = 'Head is too low while carousel is rotating!';
    }
  }

  public triggerFault(reason: string): void {
    this.faulted = true;
    this.faultReason = reason;
    this.queue = [];
    this.currentStep = null;
    this.totalQueueSteps = 0;
    this.completedQueueSteps = 0;
    this.mapValid = false;
    if (this.mode !== 'AUTO') this.zEnabled = false;
    this.narrationBadge = 'FAULT';
    this.narrationTitle = 'Machine Stopped (Safety Fault)';
    this.narrationDesc = reason;
    this.log(`FAULT ${reason} | Z hold=${this.zEnabled ? 1 : 0} | latch=${this.servoUs} us`, 'err');
  }

  public recover(): void {
    this.faulted = false;
    this.faultReason = '';
    this.queue = [];
    this.currentStep = null;
    this.totalQueueSteps = 0;
    this.completedQueueSteps = 0;
    // Restore clean ready pose
    this.crankAngleDeg = KINEMATICS.crankMaxDeg;
    this.latchAngleDeg = this.heldTool ? KINEMATICS.latchCloseDeg : KINEMATICS.latchOpenDeg;
    this.mode = 'AUTO';
    this.zEnabled = true;
    this.mapValid = true;
    this.inventory = [...this.pocketTools];
    this.evaluateSensors();
    this.narrationBadge = 'READY';
    this.narrationTitle = 'Twin Reset & Ready';
    this.narrationDesc = 'All axes cleared and homed to Z_TOP. Ready for tool change commands.';
    this.log('RECOVER CONFIRM -> Twin reset at Z_TOP (AUTO mode)', 'ok');
  }

  public setManualMag(deg: number): void {
    if (this.faulted) return;
    if (this.interlockEnabled && !this.zTopPressed) {
      this.triggerFault('Z_TOP required during carousel movement');
      return;
    }
    this.cancelSequence();
    this.magAngleDeg = deg;
    this.evaluateSensors();
  }

  public setManualCrank(deg: number): void {
    if (this.faulted) return;
    this.cancelSequence();
    this.crankAngleDeg = Math.max(KINEMATICS.crankMinDeg, Math.min(KINEMATICS.crankMaxDeg, deg));
    this.evaluateSensors();
  }

  public setManualLatch(deg: number): void {
    if (this.faulted) return;
    this.cancelSequence();
    this.latchAngleDeg = Math.max(KINEMATICS.latchCloseDeg, Math.min(KINEMATICS.latchOpenDeg, deg));
    this.evaluateSensors();
  }

  private cancelSequence(): void {
    this.queue = [];
    this.currentStep = null;
    this.totalQueueSteps = 0;
    this.completedQueueSteps = 0;
  }

  private enqueue(steps: SimStep[]): void {
    if (this.faulted) {
      this.log('FAULT active; press Clear & Reset Twin (or RECOVER CONFIRM) first.', 'err');
      return;
    }
    if (this.isBusy()) {
      this.log('BUSY; wait for current motion or press STOP.', 'err');
      return;
    }
    this.queue = [...steps];
    this.totalQueueSteps = steps.length;
    this.completedQueueSteps = 0;
    this.advanceQueue();
  }

  private advanceQueue(): void {
    if (this.queue.length === 0) {
      this.currentStep = null;
      this.activeSubsystem = null;
      this.narrationBadge = 'DONE';
      this.narrationTitle = this.heldTool
        ? `Tool T${this.heldTool} Loaded in Spindle`
        : 'Cycle Complete — Spindle Empty';
      this.narrationDesc = this.heldTool
        ? `T${this.heldTool} (${TOOLS[this.heldTool - 1].tipLabel}) is locked at Z_TOP. Pick another tool to swap automatically.`
        : 'Carousel and spindle are parked safely at Z_TOP.';
      return;
    }
    this.currentStep = this.queue.shift()!;
    this.stepElapsed = 0;
    this.startMagDeg = this.magAngleDeg;
    this.startCrankDeg = this.crankAngleDeg;
    this.startLatchDeg = this.latchAngleDeg;

    this.narrationBadge = `STEP ${this.completedQueueSteps + 1}/${this.totalQueueSteps}`;
    this.narrationTitle = this.currentStep.title;
    this.narrationDesc = this.currentStep.description;
    this.activeSubsystem = this.currentStep.focusSubsystem ?? null;

    if (this.currentStep.logMsg) {
      this.log(this.currentStep.logMsg);
    }

    // Instantaneous logical steps
    if (this.currentStep.kind === 'attach') {
      const tid = this.currentStep.toolId!;
      const pIdx = this.pocketTools.indexOf(tid);
      if (pIdx >= 0) this.pocketTools[pIdx] = 0;
      this.heldTool = tid;
      this.returnPocket = pIdx;
      this.inventory = [...this.pocketTools];
      this.tracker.recordLoad(tid, pIdx >= 0 ? pIdx : this.pocket);
      this.evaluateSensors();
      this.completedQueueSteps++;
      this.advanceQueue();
    } else if (this.currentStep.kind === 'release') {
      const tid = this.heldTool;
      const pIdx = this.currentStep.pocketIdx ?? this.pocket;
      if (tid > 0) {
        this.pocketTools[pIdx] = tid;
        this.heldTool = 0;
        this.returnPocket = -1;
        this.inventory = [...this.pocketTools];
        this.tracker.recordUnload(tid, pIdx);
      }
      this.evaluateSensors();
      this.completedQueueSteps++;
      this.advanceQueue();
    } else if (this.currentStep.kind === 'record_pocket') {
      const pIdx = this.pocket;
      this.inventory[pIdx] = this.sensedTool === 255 ? 0 : this.sensedTool;
      this.mapValid = true;
      this.log(`Scanned P${pIdx + 1} tool=${this.inventory[pIdx]} (IR=1)`, 'ok');
      this.completedQueueSteps++;
      this.advanceQueue();
    } else if (this.currentStep.kind === 'log') {
      if (this.currentStep.transferMeta) {
        const tm = this.currentStep.transferMeta;
        this.tracker.recordTransfer(tm.toolId, tm.fromPocket, tm.toPocket);
      }
      this.completedQueueSteps++;
      this.advanceQueue();
    }
  }

  public update(dtSec: number): void {
    // Accumulate active spindle usage hours whenever a tool is loaded & machine not faulted
    if (!this.faulted && this.heldTool > 0) {
      this.tracker.tick(dtSec, this.heldTool);
    }
    if (this.faulted || !this.currentStep) return;
    const step = this.currentStep;
    const dur = Math.max(0.05, (step.durationSec ?? 0.6) / this.speedMultiplier);
    this.stepElapsed += dtSec;
    const t = Math.min(1, this.stepElapsed / dur);
    // Smooth ease-in-out for visual clarity while crank follows Scotch-yoke law
    const ease = t < 0.5 ? 2 * t * t : 1 - Math.pow(-2 * t + 2, 2) / 2;

    if (step.kind === 'crank' && step.targetDeg !== undefined) {
      this.crankAngleDeg = this.startCrankDeg + (step.targetDeg - this.startCrankDeg) * t;
    } else if (step.kind === 'mag' && step.targetDeg !== undefined) {
      this.magAngleDeg = this.startMagDeg + (step.targetDeg - this.startMagDeg) * ease;
    } else if (step.kind === 'latch' && step.targetDeg !== undefined) {
      this.latchAngleDeg = this.startLatchDeg + (step.targetDeg - this.startLatchDeg) * ease;
    }

    this.evaluateSensors();

    if (t >= 1) {
      if (step.kind === 'crank') {
        this.tracker.recordZStroke(1);
      } else if (step.kind === 'mag' && step.targetDeg !== undefined) {
        this.tracker.recordMagRotation(step.targetDeg - this.startMagDeg);
      }
      this.completedQueueSteps++;
      this.advanceQueue();
    }
  }

  // --- High-Level Operations matching HH4_GlyphC6.ino ---

  public runInitScan(): void {
    if (this.heldTool !== 0) {
      this.log('INIT requires an empty spindle (return held tool first).', 'err');
      return;
    }
    this.mapValid = false;
    const steps: SimStep[] = [];
    if (!this.zTopPressed) {
      steps.push({
        kind: 'crank',
        targetDeg: KINEMATICS.crankMaxDeg,
        durationSec: 0.9,
        title: 'Homing Z-Axis to Z_TOP',
        description: 'Rotating NEMA 17 crank so the carriage clears the magazine and trips Z_TOP.',
        focusSubsystem: 'z_axis',
        logMsg: 'Z homing -> seeking Z_TOP...',
      });
    }
    if (Math.abs(this.latchAngleDeg - KINEMATICS.latchOpenDeg) > 1) {
      steps.push({
        kind: 'latch',
        targetDeg: KINEMATICS.latchOpenDeg,
        durationSec: 0.4,
        title: 'Opening Keyhole Latch',
        description: 'Commanding MG90S servo open (1100 µs) before scanning.',
        focusSubsystem: 'latch_head',
      });
    }

    // Rotate through P1 -> P2 -> P3 -> P4 -> P1
    let curAngle = Math.round(this.magAngleDeg / 90) * 90;
    for (let i = 0; i < 4; i++) {
      const targetAngle = i === 0 ? curAngle : curAngle - i * 90;
      const pIdx = ((Math.round(-targetAngle / 90) % 4) + 4) % 4;
      if (i > 0 || Math.abs(this.magAngleDeg - targetAngle) > 1) {
        steps.push({
          kind: 'mag',
          targetDeg: targetAngle,
          durationSec: 0.85,
          title: `Indexing to Pocket P${pIdx + 1}`,
          description: '28BYJ-48 turns the black disc until the IR sensor detects the next index hole.',
          focusSubsystem: 'ir_sensor',
        });
      }
      steps.push({
        kind: 'wait',
        durationSec: 0.35,
        title: `Reading Tool at P${pIdx + 1}`,
        description: 'Checking the 3 stacked microswitches (S0, S1, S2) against the tool code rings.',
        focusSubsystem: 'id_reader',
      });
      steps.push({
        kind: 'record_pocket',
        title: `Recorded P${pIdx + 1}`,
        description: 'Saving verified tool ID into controller inventory.',
        focusSubsystem: 'id_reader',
      });
    }
    // Wrap back to P1
    steps.push({
      kind: 'mag',
      targetDeg: curAngle - 360,
      durationSec: 0.85,
      title: 'Completing 360° Wrap Check',
      description: 'Returning to P1 to confirm all 4 index pitches match calibration.',
      focusSubsystem: 'ir_sensor',
      logMsg: 'Scan done at P1, inventory verified.',
    });

    this.enqueue(steps);
  }

  private buildReturnSteps(destPocket: number): SimStep[] {
    const tid = this.heldTool;
    const targetMag = shortestAngleTarget(this.magAngleDeg, -destPocket * 90);
    const steps: SimStep[] = [];
    if (!this.zTopPressed) {
      steps.push({
        kind: 'crank',
        targetDeg: KINEMATICS.crankMaxDeg,
        durationSec: 0.8,
        title: 'Raising Head to Z_TOP',
        description: 'Ensuring safe clearance before moving carousel.',
        focusSubsystem: 'z_axis',
      });
    }
    if (Math.abs(this.magAngleDeg - targetMag) > 0.5) {
      steps.push({
        kind: 'mag',
        targetDeg: targetMag,
        durationSec: 1.0,
        title: `Rotating Empty Pocket P${destPocket + 1} Under Head`,
        description: `Carousel aligns empty pocket P${destPocket + 1} using the IR index hole.`,
        focusSubsystem: 'magazine',
        logMsg: `GOTO P${destPocket + 1} (empty slot verified 000)`,
      });
    }
    steps.push(
      {
        kind: 'crank',
        targetDeg: KINEMATICS.crankMinDeg,
        durationSec: 1.25,
        title: `Lowering Tool T${tid} into Pocket P${destPocket + 1}`,
        description: 'NEMA 17 rotates the Scotch-yoke crank -158° to seat the tool back into the magazine.',
        focusSubsystem: 'z_axis',
        logMsg: 'Z stroke DOWN -> Z_BOTTOM',
      },
      {
        kind: 'latch',
        targetDeg: KINEMATICS.latchOpenDeg,
        durationSec: 0.45,
        title: 'Releasing Keyhole Latch',
        description: 'MG90S servo swings the keyhole back to 0° (wide bore) so the pull-stud is free.',
        focusSubsystem: 'latch_head',
        logMsg: `Latch commanded ${KINEMATICS.latchOpenUs} us (OPEN)`,
      },
      {
        kind: 'release',
        pocketIdx: destPocket,
        title: 'Tool Seated in Magazine',
        description: `T${tid} now rests in pocket P${destPocket + 1}.`,
        focusSubsystem: 'id_reader',
      },
      {
        kind: 'crank',
        targetDeg: KINEMATICS.crankMaxDeg,
        durationSec: 1.25,
        title: 'Lifting Empty Head to Z_TOP',
        description: 'Carriage lifts clear and the ID reader verifies T' + tid + ' returned safely.',
        focusSubsystem: 'z_axis',
      },
      {
        kind: 'log',
        title: 'Return Verified',
        description: `T${tid} confirmed seated in P${destPocket + 1}.`,
        logMsg: `RETURNED T${tid} to P${destPocket + 1}`,
      },
    );
    return steps;
  }

  private buildPickSteps(toolId: number, sourcePocket: number): SimStep[] {
    const spec = TOOLS[toolId - 1];
    const targetMag = shortestAngleTarget(this.magAngleDeg, -sourcePocket * 90);
    const steps: SimStep[] = [];
    if (!this.zTopPressed) {
      steps.push({
        kind: 'crank',
        targetDeg: KINEMATICS.crankMaxDeg,
        durationSec: 0.8,
        title: 'Raising Head to Z_TOP',
        description: 'Moving carriage to top switch before carousel indexing.',
        focusSubsystem: 'z_axis',
      });
    }
    if (Math.abs(this.magAngleDeg - targetMag) > 0.5) {
      steps.push({
        kind: 'mag',
        targetDeg: targetMag,
        durationSec: 1.0,
        title: `Indexing Pocket P${sourcePocket + 1} (T${toolId})`,
        description: `Rotating carousel to bring T${toolId} (${spec.tipLabel}) under the head. IR confirms alignment.`,
        focusSubsystem: 'magazine',
        logMsg: `Indexing to P${sourcePocket + 1} -> IR=1 | ID=${spec.physicalBits.join('')} (T${toolId})`,
      });
    } else {
      steps.push({
        kind: 'wait',
        durationSec: 0.35,
        title: `Verifying Tool T${toolId} with 3-Bit Switches`,
        description: `Code disks press switches S2,S1,S0 = ${spec.physicalBits.join('')} confirming T${toolId}.`,
        focusSubsystem: 'id_reader',
      });
    }
    if (Math.abs(this.latchAngleDeg - KINEMATICS.latchOpenDeg) > 1) {
      steps.push({
        kind: 'latch',
        targetDeg: KINEMATICS.latchOpenDeg,
        durationSec: 0.4,
        title: 'Opening Keyhole Latch',
        description: 'Opening A07 keyhole plate so the pull-stud enters the socket freely.',
        focusSubsystem: 'latch_head',
      });
    }
    steps.push(
      {
        kind: 'crank',
        targetDeg: KINEMATICS.crankMinDeg,
        durationSec: 1.25,
        title: 'Lowering Head onto Tool Pull-Stud',
        description: 'Scotch-yoke lowers the head 77.5 mm until flag P17 hits Z_BOTTOM and the pull-stud sits inside the keyhole.',
        focusSubsystem: 'z_axis',
        logMsg: 'Z stroke DOWN -> Z_BOTTOM',
      },
      {
        kind: 'latch',
        targetDeg: KINEMATICS.latchCloseDeg,
        durationSec: 0.5,
        title: 'Locking Keyhole Around Pull-Stud',
        description: 'MG90S servo rotates A07 by -53.5°, trapping the 8 mm pull-stud neck in the narrow keyhole slot.',
        focusSubsystem: 'latch_head',
        logMsg: `Latch commanded ${KINEMATICS.latchCloseUs} us (CLOSED)`,
      },
      {
        kind: 'attach',
        toolId,
        title: 'Engaged Tool in Spindle',
        description: `Keyhole locked around T${toolId}.`,
        focusSubsystem: 'latch_head',
      },
      {
        kind: 'crank',
        targetDeg: KINEMATICS.crankMaxDeg,
        durationSec: 1.25,
        title: `Lifting T${toolId} Clear to Z_TOP`,
        description: `Carriage pulls T${toolId} 77.5 mm upward out of pocket P${sourcePocket + 1}. ID switches return to 000 (empty).`,
        focusSubsystem: 'z_axis',
      },
      {
        kind: 'log',
        title: 'Pickup Verified',
        description: `T${toolId} secured at Z_TOP; source P${sourcePocket + 1} reads 000.`,
        logMsg: `HELD T${toolId} | source P${sourcePocket + 1} verified empty (000)`,
      },
    );
    return steps;
  }

  public requestTool(toolId: number): void {
    if (this.heldTool === toolId) {
      this.log(`T${toolId} is already held in the spindle.`, 'info');
      return;
    }
    const sourcePocket = this.pocketTools.indexOf(toolId);
    if (sourcePocket < 0) {
      this.log(`T${toolId} not found in magazine.`, 'err');
      return;
    }

    const steps: SimStep[] = [];
    if (this.heldTool !== 0) {
      const destPocket =
        this.returnPocket >= 0 && this.pocketTools[this.returnPocket] === 0
          ? this.returnPocket
          : this.pocketTools.indexOf(0);
      if (destPocket < 0) {
        this.log('No empty pocket available to return held tool.', 'err');
        return;
      }
      steps.push(...this.buildReturnSteps(destPocket));
      // After returning, update start angle for pick calculation
      const magAfterReturn = shortestAngleTarget(this.magAngleDeg, -destPocket * 90);
      const savedMag = this.magAngleDeg;
      this.magAngleDeg = magAfterReturn;
      steps.push(...this.buildPickSteps(toolId, sourcePocket));
      this.magAngleDeg = savedMag;
    } else {
      steps.push(...this.buildPickSteps(toolId, sourcePocket));
    }

    this.enqueue(steps);
  }

  public requestReturn(explicitPocket?: number): void {
    if (this.heldTool === 0) {
      this.log('Spindle is already empty.', 'info');
      return;
    }
    const dest =
      explicitPocket !== undefined
        ? explicitPocket
        : this.returnPocket >= 0 && this.pocketTools[this.returnPocket] === 0
          ? this.returnPocket
          : this.pocketTools.indexOf(0);
    if (dest < 0 || this.pocketTools[dest] !== 0) {
      this.log(`Destination pocket P${dest + 1} is not empty.`, 'err');
      return;
    }
    this.enqueue(this.buildReturnSteps(dest));
  }

  public setPocketLayout(pockets: [number, number, number, number]): void {
    if (this.isBusy()) {
      this.log('Wait for active motion to finish before changing magazine setup.', 'err');
      return;
    }
    this.faulted = false;
    this.faultReason = '';
    this.heldTool = 0;
    this.returnPocket = -1;
    this.pocketTools = [...pockets];
    this.inventory = [...pockets];
    this.mapValid = true;
    this.crankAngleDeg = KINEMATICS.crankMaxDeg;
    this.latchAngleDeg = KINEMATICS.latchOpenDeg;
    this.magAngleDeg = 0;
    this.evaluateSensors();
    this.narrationBadge = 'READY';
    this.narrationTitle = 'Magazine Setup Updated';
    this.narrationDesc = pockets
      .map((t, i) => `P${i + 1}: ${t ? TOOLS[t - 1].alias : 'Empty'}`)
      .join(' · ');
    this.log(`Magazine layout set -> ${this.narrationDesc}`, 'ok');
  }

  public executePlan(plan: PlanResult): void {
    if (!plan.ok || plan.moves.length === 0) return;
    if (this.faulted) {
      this.log('Clear FAULT before executing plan.', 'err');
      return;
    }
    if (this.isBusy()) {
      this.log('Wait for current motion to complete.', 'err');
      return;
    }

    const steps: SimStep[] = [];
    let simMag = this.magAngleDeg;
    let simPocket = this.pocket;
    let simZTop = this.zTopPressed;
    let simLatchOpen = Math.abs(this.latchAngleDeg - KINEMATICS.latchOpenDeg) <= 1;

    const total = plan.moves.length;

    const appendIndexTo = (destPocket: number, label: string, subFocus = 'magazine') => {
      const turns = (destPocket - simPocket + 4) % 4;
      if (turns > 0) {
        simMag -= turns * 90;
        simPocket = destPocket;
        steps.push({
          kind: 'mag',
          targetDeg: simMag,
          durationSec: 0.55 + turns * 0.35,
          title: label,
          description: `28BYJ-48 steps ${turns * 90}° forward; IR sensor locks Pocket P${destPocket + 1}.`,
          focusSubsystem: subFocus,
        });
      }
    };

    if (!simZTop) {
      simZTop = true;
      steps.push({
        kind: 'crank',
        targetDeg: KINEMATICS.crankMaxDeg,
        durationSec: 0.8,
        title: 'Homing Head to Z_TOP',
        description: 'Raising spindle to clear the carousel before rearranging.',
        focusSubsystem: 'z_axis',
      });
    }

    plan.moves.forEach((mv, idx) => {
      const spec = TOOLS[mv.toolId - 1];
      const prefix = `Plan ${idx + 1}/${total}`;

      if (mv.kind === 'transfer' && mv.fromPocket !== undefined && mv.toPocket !== undefined) {
        appendIndexTo(
          mv.fromPocket,
          `${prefix} · Indexing to Slot ${mv.fromPocket + 1} (${spec.alias})`,
          'magazine',
        );
        if (!simLatchOpen) {
          simLatchOpen = true;
          steps.push({
            kind: 'latch',
            targetDeg: KINEMATICS.latchOpenDeg,
            durationSec: 0.35,
            title: `${prefix} · Opening Latch`,
            description: 'Opening keyhole latch before dropping onto tool.',
            focusSubsystem: 'latch_head',
          });
        }
        steps.push(
          {
            kind: 'crank',
            targetDeg: KINEMATICS.crankMinDeg,
            durationSec: 1.05,
            title: `${prefix} · Picking ${spec.alias} from Slot ${mv.fromPocket + 1}`,
            description: `Lowering carriage to pull-stud of ${spec.name} (${spec.alias}) in Slot ${mv.fromPocket + 1}.`,
            focusSubsystem: 'z_axis',
            logMsg: `Executing ${mv.firmwareCmd} (Pick from P${mv.fromPocket + 1})`,
          },
          {
            kind: 'latch',
            targetDeg: KINEMATICS.latchCloseDeg,
            durationSec: 0.4,
            title: `${prefix} · Locking ${spec.alias}`,
            description: `MG90S closes keyhole (-53.5°) around ${spec.alias}'s pull-stud.`,
            focusSubsystem: 'latch_head',
          },
          {
            kind: 'attach',
            toolId: mv.toolId,
            title: `${prefix} · Attached ${spec.alias}`,
            description: 'Tool captured in spindle.',
            focusSubsystem: 'latch_head',
          },
          {
            kind: 'crank',
            targetDeg: KINEMATICS.crankMaxDeg,
            durationSec: 1.05,
            title: `${prefix} · Lifting ${spec.alias} Clear`,
            description: `Raising ${spec.alias} to Z_TOP so Slot ${mv.fromPocket + 1} reads 000 (Empty).`,
            focusSubsystem: 'z_axis',
          },
        );
        simLatchOpen = false;
        appendIndexTo(
          mv.toPocket,
          `${prefix} · Rotating Empty Slot ${mv.toPocket + 1} Under Head`,
          'ir_sensor',
        );
        steps.push(
          {
            kind: 'crank',
            targetDeg: KINEMATICS.crankMinDeg,
            durationSec: 1.05,
            title: `${prefix} · Placing ${spec.alias} into Slot ${mv.toPocket + 1}`,
            description: `Lowering ${spec.alias} into target Slot ${mv.toPocket + 1}.`,
            focusSubsystem: 'z_axis',
          },
          {
            kind: 'latch',
            targetDeg: KINEMATICS.latchOpenDeg,
            durationSec: 0.4,
            title: `${prefix} · Releasing ${spec.alias}`,
            description: `Opening keyhole latch to deposit ${spec.alias} in Slot ${mv.toPocket + 1}.`,
            focusSubsystem: 'latch_head',
          },
          {
            kind: 'release',
            pocketIdx: mv.toPocket,
            title: `${prefix} · Released in Slot ${mv.toPocket + 1}`,
            description: `${spec.alias} seated in Slot ${mv.toPocket + 1}.`,
            focusSubsystem: 'id_reader',
          },
          {
            kind: 'crank',
            targetDeg: KINEMATICS.crankMaxDeg,
            durationSec: 1.05,
            title: `${prefix} · Lifting Clear & Verifying`,
            description: `Raising head to Z_TOP; ID reader verifies ${spec.alias} in Slot ${mv.toPocket + 1}.`,
            focusSubsystem: 'id_reader',
          },
          {
            kind: 'log',
            title: `${prefix} Complete`,
            description: mv.description,
            logMsg: `DONE ${mv.firmwareCmd}`,
            transferMeta: { toolId: mv.toolId, fromPocket: mv.fromPocket, toPocket: mv.toPocket },
          },
        );
        simLatchOpen = true;
      } else if (mv.kind === 'pick' && mv.fromPocket !== undefined) {
        appendIndexTo(mv.fromPocket, `${prefix} · Indexing to Slot ${mv.fromPocket + 1}`, 'magazine');
        if (!simLatchOpen) {
          simLatchOpen = true;
          steps.push({
            kind: 'latch',
            targetDeg: KINEMATICS.latchOpenDeg,
            durationSec: 0.35,
            title: `${prefix} · Opening Latch`,
            description: 'Opening latch before pick.',
            focusSubsystem: 'latch_head',
          });
        }
        steps.push(
          {
            kind: 'crank',
            targetDeg: KINEMATICS.crankMinDeg,
            durationSec: 1.05,
            title: `${prefix} · Picking ${spec.alias}`,
            description: mv.description,
            focusSubsystem: 'z_axis',
          },
          {
            kind: 'latch',
            targetDeg: KINEMATICS.latchCloseDeg,
            durationSec: 0.4,
            title: `${prefix} · Locking ${spec.alias}`,
            description: 'Closing keyhole latch.',
            focusSubsystem: 'latch_head',
          },
          {
            kind: 'attach',
            toolId: mv.toolId,
            title: `${prefix} · Attached`,
            description: mv.description,
            focusSubsystem: 'latch_head',
          },
          {
            kind: 'crank',
            targetDeg: KINEMATICS.crankMaxDeg,
            durationSec: 1.05,
            title: `${prefix} · Lifting to Z_TOP`,
            description: 'Raising tool to Z_TOP.',
            focusSubsystem: 'z_axis',
          },
        );
        simLatchOpen = false;
      } else if (mv.kind === 'return' && mv.toPocket !== undefined) {
        appendIndexTo(mv.toPocket, `${prefix} · Indexing to Slot ${mv.toPocket + 1}`, 'ir_sensor');
        steps.push(
          {
            kind: 'crank',
            targetDeg: KINEMATICS.crankMinDeg,
            durationSec: 1.05,
            title: `${prefix} · Lowering into Slot ${mv.toPocket + 1}`,
            description: mv.description,
            focusSubsystem: 'z_axis',
          },
          {
            kind: 'latch',
            targetDeg: KINEMATICS.latchOpenDeg,
            durationSec: 0.4,
            title: `${prefix} · Releasing Latch`,
            description: 'Opening keyhole latch.',
            focusSubsystem: 'latch_head',
          },
          {
            kind: 'release',
            pocketIdx: mv.toPocket,
            title: `${prefix} · Seated`,
            description: mv.description,
            focusSubsystem: 'id_reader',
          },
          {
            kind: 'crank',
            targetDeg: KINEMATICS.crankMaxDeg,
            durationSec: 1.05,
            title: `${prefix} · Lifting to Z_TOP`,
            description: 'Returning head to Z_TOP.',
            focusSubsystem: 'z_axis',
          },
        );
        simLatchOpen = true;
      }
    });

    this.enqueue(steps);
  }

  public requestDemoCycle(): void {
    // Picks T2, swaps to T4, then returns T4 so user sees full automatic cycle!
    if (this.heldTool !== 0) {
      this.requestReturn();
      return;
    }
    const p2 = this.pocketTools.indexOf(2);
    const p4 = this.pocketTools.indexOf(4);
    if (p2 < 0 || p4 < 0) {
      this.runInitScan();
      return;
    }
    const savedMag = this.magAngleDeg;
    const steps: SimStep[] = [];
    steps.push(...this.buildPickSteps(2, p2));
    this.magAngleDeg = shortestAngleTarget(savedMag, -p2 * 90);
    steps.push(...this.buildReturnSteps(p2));
    steps.push(...this.buildPickSteps(4, p4));
    this.magAngleDeg = savedMag;
    this.enqueue(steps);
  }

  public runSerialCommand(rawLine: string): void {
    const line = rawLine.trim();
    if (!line) return;
    this.log(`> ${line}`, 'tx');
    const tokens = line.toUpperCase().split(/\s+/);
    const cmd = tokens[0];

    if (cmd === 'STOP') {
      this.triggerFault('Serial STOP');
      return;
    }
    if (cmd === 'RECOVER' && tokens[1] === 'CONFIRM') {
      this.recover();
      return;
    }
    if (this.faulted) {
      this.log('FAULT; inspect hardware, then RECOVER CONFIRM', 'err');
      return;
    }
    if (cmd === 'HELP') {
      this.log(
        'HELP | STATUS | READ | LIST | INIT | SCAN | GOTO P1..4 | PICK T1..4 | RETURN [Pn] | CHANGE T1..4 | ARM BENCH | ARM AUTO CONFIRM | STOP | RECOVER CONFIRM',
      );
      return;
    }
    if (cmd === 'STATUS') {
      this.log(
        `Mode=${this.mode} fault=${this.faulted ? 1 : 0} map=${this.mapValid ? 1 : 0} pocket=${this.pocket + 1} Zhold=${this.zEnabled ? 1 : 0} latch=${this.servoUs} us held=${this.heldTool}`,
      );
      return;
    }
    if (cmd === 'READ') {
      const b = this.physicalBits.join('');
      const lbl = this.sensedTool === 0 ? 'empty' : this.sensedTool === 255 ? 'invalid' : `T${this.sensedTool}`;
      this.log(
        `ID=${b} (${lbl}) TOP=${this.zTopPressed ? 1 : 0} BOTTOM=${this.zBottomPressed ? 1 : 0} IR_active=${this.irActive ? 1 : 0}`,
      );
      return;
    }
    if (cmd === 'LIST') {
      this.pocketTools.forEach((t, i) => {
        this.log(`P${i + 1}: ${t ? `T${t}` : 'EMPTY'}`);
      });
      return;
    }
    if (cmd === 'ARM' && tokens[1] === 'BENCH') {
      this.mode = 'BENCH';
      this.interlockEnabled = false;
      this.log('BENCH armed; interlock relaxed for manual testing.', 'ok');
      return;
    }
    if (cmd === 'ARM' && tokens[1] === 'AUTO' && tokens[2] === 'CONFIRM') {
      this.mode = 'AUTO';
      this.interlockEnabled = true;
      this.zEnabled = true;
      this.log('AUTO armed; safety interlocks active.', 'ok');
      return;
    }
    if (cmd === 'INIT' || cmd === 'SCAN') {
      this.runInitScan();
      return;
    }
    if (cmd === 'GOTO' && tokens[1]) {
      const p = parseInt(tokens[1].replace('P', ''), 10);
      if (p >= 1 && p <= 4) {
        if (this.interlockEnabled && !this.zTopPressed) {
          this.triggerFault('Z_TOP required during carousel movement');
          return;
        }
        const target = shortestAngleTarget(this.magAngleDeg, -(p - 1) * 90);
        this.enqueue([
          {
            kind: 'mag',
            targetDeg: target,
            durationSec: 0.9,
            title: `Moving Carousel to Pocket P${p}`,
            description: `Stepping 28BYJ-48 until IR sensor indexes P${p}.`,
            focusSubsystem: 'magazine',
            logMsg: `At P${p}`,
          },
        ]);
      } else {
        this.log('Use GOTO P1..P4', 'err');
      }
      return;
    }
    if ((cmd === 'PICK' || cmd === 'CHANGE') && tokens[1]) {
      const t = parseInt(tokens[1].replace('T', ''), 10);
      if (t >= 1 && t <= 4) {
        if (cmd === 'PICK' && this.heldTool !== 0) {
          this.log('Held tool must be returned first (or use CHANGE Tn).', 'err');
          return;
        }
        this.requestTool(t);
      } else {
        this.log('Use T1..T4', 'err');
      }
      return;
    }
    if (cmd === 'TRANSFER' && tokens[1] && tokens[2]) {
      const t = parseInt(tokens[1].replace('T', ''), 10);
      const p = parseInt(tokens[2].replace('P', ''), 10) - 1;
      const src = this.pocketTools.indexOf(t);
      if (t >= 1 && t <= 4 && p >= 0 && p <= 3 && src >= 0 && this.pocketTools[p] === 0 && this.heldTool === 0) {
        this.executePlan({
          ok: true,
          totalQuarterTurns: ((src - this.pocket + 4) % 4) + ((p - src + 4) % 4),
          totalZStrokes: 4,
          moves: [
            {
              kind: 'transfer',
              toolId: t,
              fromPocket: src,
              toPocket: p,
              firmwareCmd: `TRANSFER T${t} P${p + 1}`,
              description: `Transfer T${t} from P${src + 1} to P${p + 1}`,
              resultingPockets: [0, 0, 0, 0],
              resultingHeld: 0,
              quarterTurns: ((src - this.pocket + 4) % 4) + ((p - src + 4) % 4),
            },
          ],
        });
      } else {
        this.log('TRANSFER requires empty spindle, valid T1..T4 in carousel, and empty destination P1..P4.', 'err');
      }
      return;
    }
    if (cmd === 'RETURN') {
      const p = tokens[1] ? parseInt(tokens[1].replace('P', ''), 10) - 1 : undefined;
      this.requestReturn(p);
      return;
    }
    if (cmd === 'LATCH' && tokens[1] === 'OPEN') {
      this.setManualLatch(KINEMATICS.latchOpenDeg);
      this.log(`Latch commanded ${KINEMATICS.latchOpenUs} us`, 'ok');
      return;
    }
    if (cmd === 'LATCH' && tokens[1] === 'CLOSE') {
      this.setManualLatch(KINEMATICS.latchCloseDeg);
      this.log(`Latch commanded ${KINEMATICS.latchCloseUs} us`, 'ok');
      return;
    }
    this.log(`Unknown or incomplete command "${line}". Type HELP for commands.`, 'err');
  }
}
