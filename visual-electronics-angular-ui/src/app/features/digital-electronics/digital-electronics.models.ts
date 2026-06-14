export type UsageFrequency = "daily" | "weekly"

export type RendererKind = "webgpu" | "canvas2d"

export interface RendererStatus {
  readonly preferred: RendererKind
  readonly active: RendererKind
  readonly available: readonly RendererKind[]
  readonly summary: string
}

export type DigitalSignalLevel = 0 | 1

export type DigitalPrimitiveKind =
  | "wire"
  | "input"
  | "output"
  | "gate"
  | "clock"
  | "register"
  | "node"
  | "label"

export interface DigitalScenePrimitive {
  readonly id: string
  readonly kind: DigitalPrimitiveKind
  readonly x: number
  readonly y: number
  readonly x2?: number
  readonly y2?: number
  readonly label?: string
  readonly componentId?: string
}

export interface DigitalComponentSpec {
  readonly id: string
  readonly label: string
  readonly kind: "input" | "selector" | "clock" | "state"
  readonly value: number
  readonly unit: "bit" | "MHz" | "state"
}

export interface DigitalMetric {
  readonly label: string
  readonly value: number
  readonly unit: string
}

export interface DigitalWaveformProfile {
  readonly type:
    | "logic-gates"
    | "half-adder"
    | "full-adder"
    | "mux-selector"
    | "d-flip-flop"
    | "two-bit-counter"
  readonly signalOrder: readonly string[]
  readonly propagationDelayNs: number
  readonly clockPeriodNs?: number
}

export interface DigitalCircuitPreset {
  readonly id: string
  readonly title: string
  readonly summary: string
  readonly usageFrequency: UsageFrequency
  readonly analysisFocus: "combinational" | "sequential"
  readonly components: readonly DigitalComponentSpec[]
  readonly scene: readonly DigitalScenePrimitive[]
  readonly learningGoals: readonly string[]
  readonly waveform: DigitalWaveformProfile
}

export interface DigitalWaveformSample {
  readonly timeNs: number
  readonly signals: Readonly<Record<string, DigitalSignalLevel>>
}

export const DIGITAL_PRESETS: readonly DigitalCircuitPreset[] = [
  {
    id: "logic-gates",
    title: "Logic Gate Playground",
    summary: "Daily digital baseline for AND, OR, XOR, and inversion behavior from shared inputs.",
    usageFrequency: "daily",
    analysisFocus: "combinational",
    components: [
      { id: "a", label: "A", kind: "input", value: 1, unit: "bit" },
      { id: "b", label: "B", kind: "input", value: 0, unit: "bit" },
    ],
    scene: [
      { id: "a-in", kind: "input", x: 46, y: 66, label: "A 1", componentId: "a" },
      { id: "b-in", kind: "input", x: 46, y: 134, label: "B 0", componentId: "b" },
      { id: "w1", kind: "wire", x: 86, y: 66, x2: 150, y2: 66 },
      { id: "w2", kind: "wire", x: 86, y: 134, x2: 150, y2: 134 },
      { id: "and", kind: "gate", x: 166, y: 54, label: "AND" },
      { id: "or", kind: "gate", x: 266, y: 54, label: "OR" },
      { id: "xor", kind: "gate", x: 366, y: 54, label: "XOR" },
      {
        id: "lbl",
        kind: "label",
        x: 34,
        y: 28,
        label: "Shared inputs fan out across multiple combinational gates",
      },
    ],
    learningGoals: [
      "Compare how the same inputs drive different gate families.",
      "Relate binary input changes to propagated output states.",
      "Use the timing preview to spot combinational settling.",
    ],
    waveform: {
      type: "logic-gates",
      signalOrder: ["a", "b", "and", "or", "xor"],
      propagationDelayNs: 8,
    },
  },
  {
    id: "half-adder",
    title: "Half Adder",
    summary: "Weekly arithmetic reference for sum and carry generation from two inputs.",
    usageFrequency: "weekly",
    analysisFocus: "combinational",
    components: [
      { id: "a", label: "A", kind: "input", value: 1, unit: "bit" },
      { id: "b", label: "B", kind: "input", value: 1, unit: "bit" },
    ],
    scene: [
      { id: "a-in", kind: "input", x: 46, y: 78, label: "A 1", componentId: "a" },
      { id: "b-in", kind: "input", x: 46, y: 146, label: "B 1", componentId: "b" },
      { id: "w1", kind: "wire", x: 88, y: 78, x2: 168, y2: 78 },
      { id: "w2", kind: "wire", x: 88, y: 146, x2: 168, y2: 146 },
      { id: "ha", kind: "gate", x: 190, y: 84, label: "HALF ADDER" },
      { id: "sum", kind: "output", x: 338, y: 92, label: "SUM" },
      { id: "carry", kind: "output", x: 338, y: 140, label: "CARRY" },
      { id: "lbl", kind: "label", x: 34, y: 30, label: "Binary addition without carry-in" },
    ],
    learningGoals: [
      "Map XOR to sum generation and AND to carry generation.",
      "See why half adders are sufficient only for the least-significant stage.",
      "Connect truth-table rows to waveform checkpoints.",
    ],
    waveform: {
      type: "half-adder",
      signalOrder: ["a", "b", "sum", "carry"],
      propagationDelayNs: 8,
    },
  },
  {
    id: "full-adder",
    title: "Full Adder",
    summary: "Daily arithmetic stage with carry-in and carry-out propagation.",
    usageFrequency: "daily",
    analysisFocus: "combinational",
    components: [
      { id: "a", label: "A", kind: "input", value: 1, unit: "bit" },
      { id: "b", label: "B", kind: "input", value: 1, unit: "bit" },
      { id: "cin", label: "Cin", kind: "input", value: 1, unit: "bit" },
    ],
    scene: [
      { id: "a-in", kind: "input", x: 42, y: 62, label: "A 1", componentId: "a" },
      { id: "b-in", kind: "input", x: 42, y: 118, label: "B 1", componentId: "b" },
      { id: "cin-in", kind: "input", x: 42, y: 174, label: "Cin 1", componentId: "cin" },
      { id: "adder", kind: "gate", x: 196, y: 90, label: "FULL ADDER" },
      { id: "sum", kind: "output", x: 354, y: 98, label: "SUM" },
      { id: "cout", kind: "output", x: 354, y: 148, label: "COUT" },
      {
        id: "lbl",
        kind: "label",
        x: 34,
        y: 28,
        label: "Carry-in extends the arithmetic truth table",
      },
    ],
    learningGoals: [
      "Track how carry-in changes both sum and carry-out.",
      "Relate full-adder outputs to chained arithmetic stages.",
      "Use the timing preview to spot when all outputs settle.",
    ],
    waveform: {
      type: "full-adder",
      signalOrder: ["a", "b", "cin", "sum", "cout"],
      propagationDelayNs: 12,
    },
  },
  {
    id: "mux-selector",
    title: "2:1 Multiplexer",
    summary: "Weekly routing check for data selection and selector-driven output changes.",
    usageFrequency: "weekly",
    analysisFocus: "combinational",
    components: [
      { id: "d0", label: "D0", kind: "input", value: 1, unit: "bit" },
      { id: "d1", label: "D1", kind: "input", value: 0, unit: "bit" },
      { id: "sel", label: "Sel", kind: "selector", value: 1, unit: "bit" },
    ],
    scene: [
      { id: "d0-in", kind: "input", x: 40, y: 74, label: "D0 1", componentId: "d0" },
      { id: "d1-in", kind: "input", x: 40, y: 146, label: "D1 0", componentId: "d1" },
      { id: "sel-in", kind: "input", x: 156, y: 196, label: "Sel 1", componentId: "sel" },
      { id: "mux", kind: "gate", x: 212, y: 92, label: "MUX" },
      { id: "y", kind: "output", x: 364, y: 110, label: "Y" },
      {
        id: "lbl",
        kind: "label",
        x: 32,
        y: 26,
        label: "Selector input routes one data line to the output",
      },
    ],
    learningGoals: [
      "Connect select-line changes to routed output data.",
      "Identify the active input path on the schematic preview.",
      "Compare stable input lines with switched output timing.",
    ],
    waveform: {
      type: "mux-selector",
      signalOrder: ["d0", "d1", "sel", "y"],
      propagationDelayNs: 10,
    },
  },
  {
    id: "d-flip-flop",
    title: "D Flip-Flop Capture",
    summary: "Daily sequential reference for edge-triggered capture and state hold behavior.",
    usageFrequency: "daily",
    analysisFocus: "sequential",
    components: [
      { id: "d", label: "D", kind: "input", value: 1, unit: "bit" },
      { id: "q", label: "Q", kind: "state", value: 0, unit: "state" },
      { id: "clk", label: "CLK", kind: "clock", value: 50, unit: "MHz" },
    ],
    scene: [
      { id: "d-in", kind: "input", x: 38, y: 102, label: "D 1", componentId: "d" },
      { id: "clk-in", kind: "clock", x: 38, y: 164, label: "CLK 50 MHz", componentId: "clk" },
      { id: "ff", kind: "register", x: 196, y: 98, label: "D FF" },
      { id: "q-out", kind: "output", x: 340, y: 110, label: "Q 0", componentId: "q" },
      {
        id: "lbl",
        kind: "label",
        x: 34,
        y: 30,
        label: "Output captures D on the next rising clock edge",
      },
    ],
    learningGoals: [
      "Relate the rising clock edge to captured state.",
      "Separate current state from next state timing.",
      "Use waveform checkpoints to verify edge-triggered behavior.",
    ],
    waveform: {
      type: "d-flip-flop",
      signalOrder: ["d", "clk", "q"],
      propagationDelayNs: 3,
      clockPeriodNs: 20,
    },
  },
  {
    id: "two-bit-counter",
    title: "2-Bit Counter Stage",
    summary: "Weekly sequential check for edge-driven state transitions across two output bits.",
    usageFrequency: "weekly",
    analysisFocus: "sequential",
    components: [
      { id: "q0", label: "Q0", kind: "state", value: 1, unit: "state" },
      { id: "q1", label: "Q1", kind: "state", value: 0, unit: "state" },
      { id: "enable", label: "EN", kind: "selector", value: 1, unit: "bit" },
      { id: "clk", label: "CLK", kind: "clock", value: 25, unit: "MHz" },
    ],
    scene: [
      { id: "clk-in", kind: "clock", x: 40, y: 172, label: "CLK 25 MHz", componentId: "clk" },
      { id: "en-in", kind: "input", x: 40, y: 110, label: "EN 1", componentId: "enable" },
      { id: "counter", kind: "register", x: 196, y: 96, label: "2-BIT COUNTER" },
      { id: "q0-out", kind: "output", x: 356, y: 98, label: "Q0 1", componentId: "q0" },
      { id: "q1-out", kind: "output", x: 356, y: 144, label: "Q1 0", componentId: "q1" },
      {
        id: "lbl",
        kind: "label",
        x: 34,
        y: 28,
        label: "Counter advances on enabled rising clock edges",
      },
    ],
    learningGoals: [
      "Watch binary state advance over successive clock edges.",
      "Connect enable gating to held or advanced state.",
      "Interpret a two-bit state transition as a simple state machine.",
    ],
    waveform: {
      type: "two-bit-counter",
      signalOrder: ["enable", "clk", "q0", "q1"],
      propagationDelayNs: 4,
      clockPeriodNs: 40,
    },
  },
]

export function calculateMetrics(preset: DigitalCircuitPreset): readonly DigitalMetric[] {
  switch (preset.id) {
    case "logic-gates": {
      const a = getSignalLevel(preset, "a")
      const b = getSignalLevel(preset, "b")

      return [
        { label: "AND Output", value: a & b, unit: "bit" },
        { label: "OR Output", value: a | b, unit: "bit" },
        { label: "XOR Output", value: a ^ b, unit: "bit" },
        { label: "Propagation Delay", value: preset.waveform.propagationDelayNs, unit: "ns" },
      ]
    }
    case "half-adder": {
      const a = getSignalLevel(preset, "a")
      const b = getSignalLevel(preset, "b")

      return [
        { label: "Sum", value: a ^ b, unit: "bit" },
        { label: "Carry", value: a & b, unit: "bit" },
        { label: "Active Inputs", value: a + b, unit: "count" },
        { label: "Propagation Delay", value: preset.waveform.propagationDelayNs, unit: "ns" },
      ]
    }
    case "full-adder": {
      const a = getSignalLevel(preset, "a")
      const b = getSignalLevel(preset, "b")
      const carryIn = getSignalLevel(preset, "cin")
      const sum = a ^ b ^ carryIn
      const carryOut = (a & b) | (carryIn & (a ^ b))

      return [
        { label: "Sum", value: sum, unit: "bit" },
        { label: "Carry Out", value: carryOut, unit: "bit" },
        { label: "Active Inputs", value: a + b + carryIn, unit: "count" },
        { label: "Propagation Delay", value: preset.waveform.propagationDelayNs, unit: "ns" },
      ]
    }
    case "mux-selector": {
      const d0 = getSignalLevel(preset, "d0")
      const d1 = getSignalLevel(preset, "d1")
      const selector = getSignalLevel(preset, "sel")

      return [
        { label: "Selected Line", value: selector, unit: "bit" },
        { label: "Output", value: selector === 0 ? d0 : d1, unit: "bit" },
        { label: "High Inputs", value: d0 + d1, unit: "count" },
        { label: "Propagation Delay", value: preset.waveform.propagationDelayNs, unit: "ns" },
      ]
    }
    case "d-flip-flop": {
      const currentQ = getSignalLevel(preset, "q")
      const nextQ = getSignalLevel(preset, "d")

      return [
        { label: "Current Q", value: currentQ, unit: "state" },
        { label: "Next Q", value: nextQ, unit: "state" },
        { label: "Clock Frequency", value: getComponentValue(preset, "clk"), unit: "MHz" },
        { label: "Capture Delay", value: preset.waveform.propagationDelayNs, unit: "ns" },
      ]
    }
    case "two-bit-counter": {
      const q0 = getSignalLevel(preset, "q0")
      const q1 = getSignalLevel(preset, "q1")
      const enable = getSignalLevel(preset, "enable")
      const currentCount = q1 * 2 + q0
      const nextCount = enable === 1 ? (currentCount + 1) % 4 : currentCount

      return [
        { label: "Current Count", value: currentCount, unit: "count" },
        { label: "Next Count", value: nextCount, unit: "count" },
        { label: "Enable", value: enable, unit: "bit" },
        { label: "Clock Frequency", value: getComponentValue(preset, "clk"), unit: "MHz" },
      ]
    }
    default:
      return []
  }
}

export function generateWaveformSamples(
  preset: DigitalCircuitPreset,
  durationNs: number,
  sampleCount: number,
): readonly DigitalWaveformSample[] {
  const safeDurationNs = Math.max(durationNs, 1)
  const safeSampleCount = Math.max(sampleCount, 16)
  const step = safeDurationNs / (safeSampleCount - 1)

  return Array.from({ length: safeSampleCount }, (_, index) => {
    const timeNs = index * step

    return {
      timeNs,
      signals: sampleSignalsAtTime(preset, timeNs),
    }
  })
}

export function buildWorkingCircuit(
  preset: DigitalCircuitPreset,
  componentValues: Partial<Record<string, number>>,
): DigitalCircuitPreset {
  const components = preset.components.map((component) => {
    const overrideValue = componentValues[component.id]

    if (overrideValue === undefined || Number.isNaN(overrideValue)) {
      return component
    }

    return {
      ...component,
      value: sanitizeComponentValue(component.kind, overrideValue),
    }
  })
  const componentMap = new Map(components.map((component) => [component.id, component]))

  return {
    ...preset,
    components,
    scene: preset.scene.map((primitive) => {
      if (!primitive.componentId) {
        return primitive
      }

      const component = componentMap.get(primitive.componentId)

      if (!component) {
        return primitive
      }

      return {
        ...primitive,
        label: describeComponent(component),
      }
    }),
  }
}

function sampleSignalsAtTime(
  preset: DigitalCircuitPreset,
  timeNs: number,
): Readonly<Record<string, DigitalSignalLevel>> {
  switch (preset.waveform.type) {
    case "logic-gates": {
      const a = getSignalLevel(preset, "a")
      const b = getSignalLevel(preset, "b")
      const outputsVisible = timeNs >= preset.waveform.propagationDelayNs

      return {
        a,
        b,
        and: outputsVisible ? ((a & b) as DigitalSignalLevel) : 0,
        or: outputsVisible ? ((a | b) as DigitalSignalLevel) : 0,
        xor: outputsVisible ? ((a ^ b) as DigitalSignalLevel) : 0,
      }
    }
    case "half-adder": {
      const a = getSignalLevel(preset, "a")
      const b = getSignalLevel(preset, "b")
      const outputsVisible = timeNs >= preset.waveform.propagationDelayNs

      return {
        a,
        b,
        sum: outputsVisible ? ((a ^ b) as DigitalSignalLevel) : 0,
        carry: outputsVisible ? ((a & b) as DigitalSignalLevel) : 0,
      }
    }
    case "full-adder": {
      const a = getSignalLevel(preset, "a")
      const b = getSignalLevel(preset, "b")
      const carryIn = getSignalLevel(preset, "cin")
      const outputsVisible = timeNs >= preset.waveform.propagationDelayNs
      const sum = (a ^ b ^ carryIn) as DigitalSignalLevel
      const carryOut = ((a & b) | (carryIn & (a ^ b))) as DigitalSignalLevel

      return {
        a,
        b,
        cin: carryIn,
        sum: outputsVisible ? sum : 0,
        cout: outputsVisible ? carryOut : 0,
      }
    }
    case "mux-selector": {
      const d0 = getSignalLevel(preset, "d0")
      const d1 = getSignalLevel(preset, "d1")
      const selector = getSignalLevel(preset, "sel")
      const outputsVisible = timeNs >= preset.waveform.propagationDelayNs

      return {
        d0,
        d1,
        sel: selector,
        y: outputsVisible ? (selector === 0 ? d0 : d1) : 0,
      }
    }
    case "d-flip-flop": {
      const d = getSignalLevel(preset, "d")
      const currentQ = getSignalLevel(preset, "q")
      const clockPeriodNs = preset.waveform.clockPeriodNs ?? 20
      const firstCaptureTime = clockPeriodNs / 2 + preset.waveform.propagationDelayNs

      return {
        d,
        clk: getClockLevel(timeNs, clockPeriodNs),
        q: timeNs >= firstCaptureTime ? d : currentQ,
      }
    }
    case "two-bit-counter": {
      const enable = getSignalLevel(preset, "enable")
      const q0 = getSignalLevel(preset, "q0")
      const q1 = getSignalLevel(preset, "q1")
      const clockPeriodNs = preset.waveform.clockPeriodNs ?? 40
      const currentCount = q1 * 2 + q0
      const transitionCount = getCounterTransitionCount(
        timeNs,
        clockPeriodNs,
        preset.waveform.propagationDelayNs,
        enable,
      )
      const state = (currentCount + transitionCount) % 4

      return {
        enable,
        clk: getClockLevel(timeNs, clockPeriodNs),
        q0: (state % 2) as DigitalSignalLevel,
        q1: (Math.floor(state / 2) % 2) as DigitalSignalLevel,
      }
    }
  }
}

function getCounterTransitionCount(
  timeNs: number,
  clockPeriodNs: number,
  propagationDelayNs: number,
  enable: DigitalSignalLevel,
): number {
  if (enable === 0) {
    return 0
  }

  const firstTransitionTime = clockPeriodNs / 2 + propagationDelayNs
  if (timeNs < firstTransitionTime) {
    return 0
  }

  return Math.floor((timeNs - firstTransitionTime) / clockPeriodNs) + 1
}

function getClockLevel(timeNs: number, periodNs: number): DigitalSignalLevel {
  const normalizedTime = timeNs % periodNs
  return normalizedTime >= periodNs / 2 ? 1 : 0
}

function sanitizeComponentValue(kind: DigitalComponentSpec["kind"], value: number): number {
  if (kind === "clock") {
    return Math.max(value, 1)
  }

  return toSignalLevel(value)
}

function describeComponent(component: DigitalComponentSpec): string {
  if (component.unit === "MHz") {
    return `${component.label} ${formatClockValue(component.value)} MHz`
  }

  return `${component.label} ${Math.round(component.value)}`
}

function formatClockValue(value: number): string {
  return Number.isInteger(value) ? value.toFixed(0) : value.toFixed(1)
}

function getComponentValue(preset: DigitalCircuitPreset, componentId: string): number {
  const component = preset.components.find((candidate) => candidate.id === componentId)

  if (!component) {
    throw new Error(`Missing digital component ${componentId} for preset ${preset.id}`)
  }

  return component.value
}

function getSignalLevel(preset: DigitalCircuitPreset, componentId: string): DigitalSignalLevel {
  return toSignalLevel(getComponentValue(preset, componentId))
}

function toSignalLevel(value: number): DigitalSignalLevel {
  return value >= 0.5 ? 1 : 0
}
