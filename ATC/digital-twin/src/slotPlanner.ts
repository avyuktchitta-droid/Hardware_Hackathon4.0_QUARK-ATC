export interface PlanMove {
  kind: 'transfer' | 'pick' | 'return';
  toolId: number;
  fromPocket?: number; // 0..3
  toPocket?: number; // 0..3
  firmwareCmd: string;
  description: string;
  resultingPockets: [number, number, number, number];
  resultingHeld: number;
  quarterTurns: number;
}

export interface PlanResult {
  ok: boolean;
  alreadyDone?: boolean;
  error?: string;
  moves: PlanMove[];
  totalQuarterTurns: number;
  totalZStrokes: number;
}

interface SearchNode {
  pockets: [number, number, number, number];
  held: number;
  head: number;
  cost: number;
  parent: string | null;
  action: {
    kind: 'pick' | 'return';
    toolId: number;
    pocket: number;
    turns: number;
  } | null;
}

function encodeState(pockets: number[], held: number, head: number): string {
  return `${pockets[0]},${pockets[1]},${pockets[2]},${pockets[3]}|${held}|${head}`;
}

function forwardTurns(from: number, to: number): number {
  return (to - from + 4) % 4;
}

function toolAlias(id: number): string {
  const letters = ['', 'A', 'B', 'C', 'D'];
  return `T${id} (${letters[id] ?? id})`;
}

export function planSlotRearrangement(
  startPockets: readonly number[],
  startHeld: number,
  startHeadPocket: number,
  goalPockets: readonly number[],
  goalHeld = 0,
): PlanResult {
  const sP: [number, number, number, number] = [
    startPockets[0] ?? 0,
    startPockets[1] ?? 0,
    startPockets[2] ?? 0,
    startPockets[3] ?? 0,
  ];
  const gP: [number, number, number, number] = [
    goalPockets[0] ?? 0,
    goalPockets[1] ?? 0,
    goalPockets[2] ?? 0,
    goalPockets[3] ?? 0,
  ];

  // Validate uniqueness & matching tool sets
  const startSet: number[] = [];
  for (const t of sP) {
    if (t > 0) {
      if (startSet.includes(t)) {
        return { ok: false, error: `Duplicate ${toolAlias(t)} in Start layout.`, moves: [], totalQuarterTurns: 0, totalZStrokes: 0 };
      }
      startSet.push(t);
    }
  }
  if (startHeld > 0) {
    if (startSet.includes(startHeld)) {
      return { ok: false, error: `${toolAlias(startHeld)} cannot be both in spindle and in a slot.`, moves: [], totalQuarterTurns: 0, totalZStrokes: 0 };
    }
    startSet.push(startHeld);
  }

  const goalSet: number[] = [];
  for (const t of gP) {
    if (t > 0) {
      if (goalSet.includes(t)) {
        return { ok: false, error: `Duplicate ${toolAlias(t)} in Target layout.`, moves: [], totalQuarterTurns: 0, totalZStrokes: 0 };
      }
      goalSet.push(t);
    }
  }
  if (goalHeld > 0) {
    if (goalSet.includes(goalHeld)) {
      return { ok: false, error: `${toolAlias(goalHeld)} cannot be both held and in a slot.`, moves: [], totalQuarterTurns: 0, totalZStrokes: 0 };
    }
    goalSet.push(goalHeld);
  }

  const sSorted = [...startSet].sort((a, b) => a - b);
  const gSorted = [...goalSet].sort((a, b) => a - b);
  if (sSorted.length !== gSorted.length || sSorted.some((v, i) => v !== gSorted[i])) {
    const missing = sSorted.filter((t) => !gSorted.includes(t)).map(toolAlias);
    const extra = gSorted.filter((t) => !sSorted.includes(t)).map(toolAlias);
    const parts: string[] = [];
    if (missing.length) parts.push(`place ${missing.join(', ')} in Target`);
    if (extra.length) parts.push(`${extra.join(', ')} not present in Start`);
    return {
      ok: false,
      error: `Tools must match between Start and Target (${parts.join('; ')}).`,
      moves: [],
      totalQuarterTurns: 0,
      totalZStrokes: 0,
    };
  }

  const isGoal = (p: number[], h: number) =>
    h === goalHeld && p[0] === gP[0] && p[1] === gP[1] && p[2] === gP[2] && p[3] === gP[3];

  if (isGoal(sP, startHeld)) {
    return { ok: true, alreadyDone: true, moves: [], totalQuarterTurns: 0, totalZStrokes: 0 };
  }

  if (startSet.length >= 4 && startHeld === 0 && goalHeld === 0) {
    return {
      ok: false,
      error:
        'All 4 slots are occupied. At least 1 slot must be Empty (≤ 3 tools) so displaced tools have a buffer pocket.',
      moves: [],
      totalQuarterTurns: 0,
      totalZStrokes: 0,
    };
  }

  // Dijkstra shortest-path search over (pockets, held, head)
  const startKey = encodeState(sP, startHeld, startHeadPocket);
  const nodes = new Map<string, SearchNode>();
  nodes.set(startKey, {
    pockets: sP,
    held: startHeld,
    head: startHeadPocket,
    cost: 0,
    parent: null,
    action: null,
  });

  const bestCost = new Map<string, number>([[startKey, 0]]);
  const queue: string[] = [startKey];
  let goalKey: string | null = null;

  while (queue.length > 0) {
    // Pop lowest-cost state
    let bestIdx = 0;
    let lowest = bestCost.get(queue[0]) ?? Infinity;
    for (let i = 1; i < queue.length; i++) {
      const c = bestCost.get(queue[i]) ?? Infinity;
      if (c < lowest) {
        lowest = c;
        bestIdx = i;
      }
    }
    const curKey = queue.splice(bestIdx, 1)[0];
    const cur = nodes.get(curKey)!;
    if (cur.cost > (bestCost.get(curKey) ?? Infinity)) continue;

    if (isGoal(cur.pockets, cur.held)) {
      goalKey = curKey;
      break;
    }

    if (cur.held === 0) {
      // Can PICK from any occupied pocket
      for (let src = 0; src < 4; src++) {
        const tid = cur.pockets[src];
        if (tid === 0) continue;
        const turns = forwardTurns(cur.head, src);
        const nextCost = cur.cost + 100 + turns * 10;
        const nextP: [number, number, number, number] = [...cur.pockets];
        nextP[src] = 0;
        const nKey = encodeState(nextP, tid, src);
        if (nextCost < (bestCost.get(nKey) ?? Infinity)) {
          bestCost.set(nKey, nextCost);
          nodes.set(nKey, {
            pockets: nextP,
            held: tid,
            head: src,
            cost: nextCost,
            parent: curKey,
            action: { kind: 'pick', toolId: tid, pocket: src, turns },
          });
          queue.push(nKey);
        }
      }
    } else {
      // Can RETURN held tool into any empty pocket
      for (let dst = 0; dst < 4; dst++) {
        if (cur.pockets[dst] !== 0) continue;
        const turns = forwardTurns(cur.head, dst);
        const nextCost = cur.cost + 100 + turns * 10;
        const nextP: [number, number, number, number] = [...cur.pockets];
        nextP[dst] = cur.held;
        const nKey = encodeState(nextP, 0, dst);
        if (nextCost < (bestCost.get(nKey) ?? Infinity)) {
          bestCost.set(nKey, nextCost);
          nodes.set(nKey, {
            pockets: nextP,
            held: 0,
            head: dst,
            cost: nextCost,
            parent: curKey,
            action: { kind: 'return', toolId: cur.held, pocket: dst, turns },
          });
          queue.push(nKey);
        }
      }
    }
  }

  if (!goalKey) {
    return {
      ok: false,
      error: 'No valid rearrangement path found for this configuration.',
      moves: [],
      totalQuarterTurns: 0,
      totalZStrokes: 0,
    };
  }

  // Reconstruct atomic steps
  const atomic: SearchNode[] = [];
  let cursor: string | null = goalKey;
  while (cursor) {
    const n: SearchNode = nodes.get(cursor)!;
    if (n.action) atomic.push(n);
    cursor = n.parent;
  }
  atomic.reverse();

  // Group PICK + RETURN pairs into crisp TRANSFER moves where applicable
  const moves: PlanMove[] = [];
  let totalTurns = 0;
  let totalZ = 0;

  for (let i = 0; i < atomic.length; i++) {
    const step = atomic[i];
    const act = step.action!;
    const next = atomic[i + 1];

    if (act.kind === 'pick' && next && next.action?.kind === 'return' && next.action.toolId === act.toolId) {
      const retAct = next.action;
      const turns = act.turns + retAct.turns;
      totalTurns += turns;
      totalZ += 4; // Z down+up for pick, Z down+up for return
      moves.push({
        kind: 'transfer',
        toolId: act.toolId,
        fromPocket: act.pocket,
        toPocket: retAct.pocket,
        firmwareCmd: `TRANSFER T${act.toolId} P${retAct.pocket + 1}`,
        description: `Pick ${toolAlias(act.toolId)} from Slot ${act.pocket + 1} → place into Slot ${retAct.pocket + 1}`,
        resultingPockets: [...next.pockets],
        resultingHeld: next.held,
        quarterTurns: turns,
      });
      i++; // consume pair
    } else if (act.kind === 'pick') {
      totalTurns += act.turns;
      totalZ += 2;
      moves.push({
        kind: 'pick',
        toolId: act.toolId,
        fromPocket: act.pocket,
        firmwareCmd: `PICK T${act.toolId}`,
        description: `Pick ${toolAlias(act.toolId)} from Slot ${act.pocket + 1} into Spindle`,
        resultingPockets: [...step.pockets],
        resultingHeld: step.held,
        quarterTurns: act.turns,
      });
    } else {
      totalTurns += act.turns;
      totalZ += 2;
      moves.push({
        kind: 'return',
        toolId: act.toolId,
        toPocket: act.pocket,
        firmwareCmd: `RETURN P${act.pocket + 1}`,
        description: `Return ${toolAlias(act.toolId)} from Spindle → Slot ${act.pocket + 1}`,
        resultingPockets: [...step.pockets],
        resultingHeld: step.held,
        quarterTurns: act.turns,
      });
    }
  }

  return {
    ok: true,
    moves,
    totalQuarterTurns: totalTurns,
    totalZStrokes: totalZ,
  };
}
