// Exact mechanical dimensions, joint coordinates, and subsystem explanations
// derived directly from Fusion 360 (`itration-2`) and firmware `HH4_GlyphC6.ino`.

export const KINEMATICS = {
  magCenter: [20.0, 40.5, 0.0] as const,
  magRadius: 55.0,
  changeStation: [75.0, 0.0] as const,

  // Scotch-Yoke Crank & Z-Slider (Fusion Y-up mm)
  crankPivot: [142.0, 115.21, 26.0] as const,
  crankPinAtRest: [124.6, 113.69, -13.47] as const,
  crankDy0: -1.52,
  crankDz0: -39.47,
  crankRadius: 39.5,
  // Angle extremes matching Z_BOTTOM (-37.52 mm -> pull-stud neck) & Z_TOP (+40.0 mm)
  crankMinDeg: -79.05,
  crankMaxDeg: 79.16,
  zBottomDeltaY: -37.52,
  zTopDeltaY: 40.0,
  zStrokeMm: 77.52,

  // Latch (MG90S + A07 Keyhole Plate)
  latchPivot: [95.0, 133.08, 0.0] as const,
  latchOpenDeg: 0.0,
  latchCloseDeg: -53.5,
  latchOpenUs: 1100,
  latchCloseUs: 1850,

  // Reader switch lever deflection when pressed by r=16 mm code disk
  leverPressDeg: 10.0,

  // IR Index Sensor under magazine disc (x=-6.87, z=-26.87 -> r=38 mm, -135 deg)
  irSpot: [-6.87, 25.0, -26.87] as const,
  irDiscY: 42.0,
  irHoleHalfAngleDeg: 10.5,
} as const;

export interface ToolSpec {
  id: 1 | 2 | 3 | 4;
  name: string;
  alias: string;
  tipLabel: string;
  colorHex: string;
  nodeName: string;
  // Physical disks: [S2 (top, y=77), S1 (mid, y=64), S0 (bot, y=51)]
  physicalBits: [0 | 1, 0 | 1, 0 | 1];
  codeText: string;
  // Firmware ID[0..2] mapping (TOOL_FROM_CODE)
  firmwareCode: string;
}

export const TOOLS: ToolSpec[] = [
  {
    id: 1,
    name: 'T1',
    alias: 'Tool A',
    tipLabel: 'Flat End Mill',
    colorHex: '#d63434',
    nodeName: 'Tool_1',
    physicalBits: [0, 0, 1],
    codeText: '001 (Lower disk)',
    firmwareCode: '100',
  },
  {
    id: 2,
    name: 'T2',
    alias: 'Tool B',
    tipLabel: 'Drill Point',
    colorHex: '#2a70de',
    nodeName: 'Tool_2',
    physicalBits: [0, 1, 0],
    codeText: '010 (Middle disk)',
    firmwareCode: '010',
  },
  {
    id: 3,
    name: 'T3',
    alias: 'Tool C',
    tipLabel: 'Ball Nose Mill',
    colorHex: '#34a854',
    nodeName: 'Tool_3',
    physicalBits: [1, 0, 0],
    codeText: '100 (Upper disk)',
    firmwareCode: '001',
  },
  {
    id: 4,
    name: 'T4',
    alias: 'Tool D',
    tipLabel: '90° Chamfer Mill',
    colorHex: '#eebc22',
    nodeName: 'Tool_4',
    physicalBits: [0, 1, 1],
    codeText: '011 (Low + Mid disks)',
    firmwareCode: '011',
  },
];

export interface SubsystemInfo {
  id: string;
  code: string;
  title: string;
  category: string;
  manufacturing: string;
  gpio: string;
  summary: string;
  howItWorks: string;
  nodes: string[];
  calloutPos?: [number, number, number];
  calloutLabel?: string;
}

export const SUBSYSTEMS: SubsystemInfo[] = [
  {
    id: 'magazine',
    code: 'A05 · A08/A09 · P03 · 28BYJ',
    title: '4-Position Tool Carousel',
    category: 'Rotary Indexing',
    manufacturing: '3 mm Black Acrylic + PLA Hub',
    gpio: 'GPIO 18, 19, 20, 21 (ULN2003)',
    summary:
      'Holds four tools at 90° intervals on a 110 mm diameter pitch circle and rotates them to the change station under the spindle head.',
    howItWorks:
      'A 28BYJ-48 stepper directly drives hub P03 and twin spider plates A08/A09. The opaque black A05 disc blocks ambient light except at four 14 mm index holes.',
    nodes: ['Magazine_Rotor', 'Actuator_28BYJ', 'Tool_1', 'Tool_2', 'Tool_3', 'Tool_4'],
    calloutPos: [20, 48, 68],
    calloutLabel: '1. Carousel (4 Tools)',
  },
  {
    id: 'ir_sensor',
    code: 'P10 · IR Module · P22 Caps',
    title: 'IR Optical Index Sensor',
    category: 'Homing & Alignment',
    manufacturing: '3D Printed Post + Reflective IR',
    gpio: 'GPIO 4 (Data_IR)',
    summary:
      'Looks upward under the black disc to detect when one of the four index holes passes overhead, aligning each pocket to the head.',
    howItWorks:
      'Opaque acrylic reflects IR light, while an index hole lets the beam pass into black cap P22 (no reflection). During INIT, the first hole found becomes P1.',
    nodes: ['Sensor_IR'],
    calloutPos: [-28, 22, -46],
    calloutLabel: '2. IR Index Sensor',
  },
  {
    id: 'id_reader',
    code: 'P09 Stack · 3× D2F-L',
    title: '3-Bit Mechanical ID Reader',
    category: 'Tool Identification',
    manufacturing: 'PLA Tower + 3 Microswitches',
    gpio: 'GPIO 3, 2, 1 (Active LOW)',
    summary:
      'Three stacked lever switches physically feel the binary rings molded onto each tool shaft so the machine always knows which tool is present.',
    howItWorks:
      'Each tool carries 16 mm radius code rings only at its "1" bit heights (51, 64, 77 mm). Levers sit 13.7 mm from the tool axis so rings press them cleanly; 000 means empty.',
    nodes: ['Sensor_ID_Tower', 'Lever_S0', 'Lever_S1', 'Lever_S2'],
    calloutPos: [106, 70, -14],
    calloutLabel: '3. 3-Bit ID Reader',
  },
  {
    id: 'z_axis',
    code: 'NEMA 17 · P12 Crank · A06 Yoke',
    title: 'Scotch-Yoke Z-Axis Lift',
    category: 'Linear Motion',
    manufacturing: 'PLA Crank + 3 mm Acrylic Rails',
    gpio: 'STEP 22 · DIR 23 · EN 7 · Z_TOP 0 · Z_BOT 14',
    summary:
      'Converts smooth rotary motion of the NEMA 17 crank into straight vertical travel along dual guide rails to lower and lift the head.',
    howItWorks:
      'Crank pin P13 (radius 39.5 mm) slides inside the horizontal yoke slot of carriage A06. Flag P17 trips Z_TOP and Z_BOTTOM limit switches at each end of the 77.5 mm stroke.',
    nodes: ['Crank', 'Carriage_Plate', 'Actuator_NEMA17', 'Frame_Rails', 'Sensor_Z_TOP', 'Sensor_Z_BOTTOM'],
    calloutPos: [148, 122, 42],
    calloutLabel: '4. Scotch-Yoke Lift',
  },
  {
    id: 'latch_head',
    code: 'P15 · A07 Keyhole · MG90S',
    title: 'Keyhole Latch Spindle Head',
    category: 'Tool Retention',
    manufacturing: 'PLA Head + Laser Acrylic Latch',
    gpio: 'GPIO 6 (50 Hz Servo PWM)',
    summary:
      'Captures and releases the tool pull-stud mechanically using a rotating keyhole slot inside the orange head housing.',
    howItWorks:
      'Open (0°) aligns the wide 20 mm bore so the pull-stud enters freely. Rotating -53.5° swings the narrow 9 mm slot around the 8 mm neck to lock the tool before lifting.',
    nodes: ['Carriage_Head', 'Actuator_Servo', 'Latch'],
    calloutPos: [76, 152, 26],
    calloutLabel: '5. Keyhole Latch',
  },
  {
    id: 'pcb',
    code: 'tool-new · Glyph ESP32-C6',
    title: 'Controller Carrier PCB',
    category: 'Electronics & Power',
    manufacturing: '2-Layer FR4 (70.25 × 116.1 mm)',
    gpio: '12 V (A4988) · 5 V Buck (Servo/ULN) · 3.3 V MCU',
    summary:
      'Connects the USB-powered Glyph ESP32-C6 microcontroller to both stepper drivers, the latch servo, five limit switches, and the IR sensor.',
    howItWorks:
      '12 V powers the NEMA 17 via A4988 (1/8 microstep) and steps down via MP1584 buck to 5 V for the 28BYJ-48 and MG90S servo, sharing a common ground.',
    nodes: ['Electronics_PCB'],
    calloutPos: [115, 22, 54],
    calloutLabel: '6. Controller PCB',
  },
  {
    id: 'frame',
    code: 'A01 · A02 · A03/A04 · P25 · P20',
    title: 'Structural Frame & Base',
    category: 'Chassis',
    manufacturing: '3 mm White Acrylic + PLA Brackets',
    gpio: 'Passive Structure',
    summary:
      'Rigid laser-cut acrylic base and vertical spine supporting the magazine, Z-rails, ID tower, and controller PCB.',
    howItWorks:
      'A02 upright slots interlock with rail plates A11/A12 and brace onto base A01 via gussets A03/A04 and brackets P25.',
    nodes: ['Frame_Base'],
  },
];

// Exploded-view displacement vectors in mm at explode = 100%
export const EXPLODE_OFFSETS: Record<string, [number, number, number]> = {
  Frame_Base: [0, 0, 0],
  Frame_Rails: [0, 0, 35],
  Actuator_NEMA17: [58, 0, 0],
  Actuator_28BYJ: [0, -14, 0],
  Sensor_Z_TOP: [22, 18, 20],
  Sensor_Z_BOTTOM: [22, -14, 20],
  Sensor_ID_Tower: [36, 0, -24],
  Sensor_IR: [-28, 0, -28],
  Electronics_PCB: [0, 22, 42],
  Magazine_Rotor: [0, 36, 0],
  Tool_1: [0, 72, 0],
  Tool_2: [0, 72, 0],
  Tool_3: [0, 72, 0],
  Tool_4: [0, 72, 0],
  Crank: [24, 0, 0],
  Carriage_Plate: [-18, 0, 0],
  Carriage_Head: [-56, 0, 0],
  Actuator_Servo: [-56, 34, 0],
  Latch: [-56, 12, 0],
  Lever_S0: [36, 0, -24],
  Lever_S1: [36, 0, -24],
  Lever_S2: [36, 0, -24],
};

export interface CameraPreset {
  pos: [number, number, number];
  target: [number, number, number];
}

export const CAMERA_PRESETS: Record<string, CameraPreset> = {
  iso: { pos: [-185, 220, 255], target: [60, 74, 0] },
  front: { pos: [-240, 105, 0], target: [65, 85, 0] },
  side: { pos: [70, 130, 260], target: [90, 95, 0] },
  top: { pos: [55, 340, 20], target: [55, 42, 0] },
  latch: { pos: [-15, 168, 125], target: [84, 125, 0] },
  reader: { pos: [15, 88, -118], target: [84, 62, -5] },
};
