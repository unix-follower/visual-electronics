export type UsageFrequency = "daily" | "weekly"

export type RendererKind = "webgpu" | "canvas2d"

export interface RendererStatus {
  readonly preferred: RendererKind
  readonly active: RendererKind
  readonly available: readonly RendererKind[]
  readonly summary: string
}

export type AnalogPrimitiveKind =
  | "wire"
  | "resistor"
  | "capacitor"
  | "inductor"
  | "source"
  | "ground"
  | "op-amp"
  | "node"
  | "label"

export interface AnalogScenePrimitive {
  readonly id: string
  readonly kind: AnalogPrimitiveKind
  readonly x: number
  readonly y: number
  readonly x2?: number
  readonly y2?: number
  readonly label?: string
  readonly componentId?: string
}

export interface AnalogComponentSpec {
  readonly id: string
  readonly label: string
  readonly kind: "resistor" | "capacitor" | "inductor" | "source" | "op-amp"
  readonly value: number
  readonly unit: string
}

export interface AnalogMetric {
  readonly label: string
  readonly value: number
  readonly unit: string
}

export interface AnalogWaveformProfile {
  readonly type: "rc-step" | "rl-step" | "op-amp-sine"
  readonly amplitude: number
  readonly frequencyHz?: number
}

export interface AnalogCircuitPreset {
  readonly id: string
  readonly title: string
  readonly summary: string
  readonly usageFrequency: UsageFrequency
  readonly analysisFocus: "steady-state" | "transient"
  readonly components: readonly AnalogComponentSpec[]
  readonly scene: readonly AnalogScenePrimitive[]
  readonly learningGoals: readonly string[]
  readonly waveform: AnalogWaveformProfile
}

export interface WaveformSample {
  readonly timeMs: number
  readonly value: number
}

export const ANALOG_PRESETS: readonly AnalogCircuitPreset[] = [
  {
    id: "rc-low-pass",
    title: "RC Low-Pass Filter",
    summary: "Daily analog baseline for cutoff, charging, and smoothing behavior.",
    usageFrequency: "daily",
    analysisFocus: "transient",
    components: [
      { id: "vin", label: "Vin", kind: "source", value: 5, unit: "V" },
      { id: "r1", label: "R1", kind: "resistor", value: 1000, unit: "Ohm" },
      { id: "c1", label: "C1", kind: "capacitor", value: 0.000001, unit: "F" },
    ],
    scene: [
      { id: "w1", kind: "wire", x: 40, y: 90, x2: 90, y2: 90 },
      { id: "source", kind: "source", x: 90, y: 90, label: "Vin", componentId: "vin" },
      { id: "w2", kind: "wire", x: 115, y: 90, x2: 180, y2: 90 },
      {
        id: "r1",
        kind: "resistor",
        x: 180,
        y: 90,
        x2: 270,
        y2: 90,
        label: "1 kOhm",
        componentId: "r1",
      },
      { id: "node-out", kind: "node", x: 300, y: 90, label: "Vout" },
      { id: "w3", kind: "wire", x: 300, y: 90, x2: 370, y2: 90 },
      {
        id: "c1",
        kind: "capacitor",
        x: 300,
        y: 90,
        x2: 300,
        y2: 180,
        label: "1 uF",
        componentId: "c1",
      },
      { id: "g1", kind: "ground", x: 300, y: 200 },
      { id: "lbl", kind: "label", x: 38, y: 48, label: "Transient response and cutoff preview" },
    ],
    learningGoals: [
      "Estimate cutoff frequency from R and C values.",
      "Relate the time constant to the charging waveform.",
      "Compare the schematic view with measured output behavior.",
    ],
    waveform: {
      type: "rc-step",
      amplitude: 5,
    },
  },
  {
    id: "rl-step",
    title: "RL Step Network",
    summary: "Weekly analog check for inductor current rise and stored energy.",
    usageFrequency: "weekly",
    analysisFocus: "transient",
    components: [
      { id: "vin", label: "Vin", kind: "source", value: 12, unit: "V" },
      { id: "r1", label: "R1", kind: "resistor", value: 220, unit: "Ohm" },
      { id: "l1", label: "L1", kind: "inductor", value: 0.01, unit: "H" },
    ],
    scene: [
      { id: "w1", kind: "wire", x: 40, y: 90, x2: 90, y2: 90 },
      { id: "source", kind: "source", x: 90, y: 90, label: "Vin", componentId: "vin" },
      { id: "w2", kind: "wire", x: 115, y: 90, x2: 190, y2: 90 },
      {
        id: "l1",
        kind: "inductor",
        x: 190,
        y: 90,
        x2: 280,
        y2: 90,
        label: "10 mH",
        componentId: "l1",
      },
      { id: "w3", kind: "wire", x: 280, y: 90, x2: 360, y2: 90 },
      {
        id: "r1",
        kind: "resistor",
        x: 360,
        y: 90,
        x2: 430,
        y2: 90,
        label: "220 Ohm",
        componentId: "r1",
      },
      { id: "w4", kind: "wire", x: 430, y: 90, x2: 430, y2: 180 },
      { id: "g1", kind: "ground", x: 430, y: 200 },
      { id: "lbl", kind: "label", x: 38, y: 48, label: "Current ramp and stored energy preview" },
    ],
    learningGoals: [
      "Observe current rise versus the RL time constant.",
      "Estimate steady-state current from source voltage and resistance.",
      "Connect inductor energy to waveform settling time.",
    ],
    waveform: {
      type: "rl-step",
      amplitude: 12,
    },
  },
  {
    id: "op-amp-stage",
    title: "Non-Inverting Op-Amp Stage",
    summary: "Daily gain-stage reference for feedback intuition and sinusoidal response.",
    usageFrequency: "daily",
    analysisFocus: "steady-state",
    components: [
      { id: "vin", label: "Vin", kind: "source", value: 0.5, unit: "V" },
      { id: "rg", label: "Rg", kind: "resistor", value: 1000, unit: "Ohm" },
      { id: "rf", label: "Rf", kind: "resistor", value: 4000, unit: "Ohm" },
      { id: "u1", label: "U1", kind: "op-amp", value: 1, unit: "stage" },
    ],
    scene: [
      { id: "w1", kind: "wire", x: 40, y: 120, x2: 130, y2: 120 },
      { id: "source", kind: "source", x: 130, y: 120, label: "Vin", componentId: "vin" },
      { id: "w2", kind: "wire", x: 155, y: 120, x2: 220, y2: 120 },
      { id: "op1", kind: "op-amp", x: 260, y: 120, label: "U1", componentId: "u1" },
      { id: "w3", kind: "wire", x: 315, y: 120, x2: 400, y2: 120 },
      { id: "node-out", kind: "node", x: 400, y: 120, label: "Vout" },
      {
        id: "rf",
        kind: "resistor",
        x: 370,
        y: 78,
        x2: 250,
        y2: 78,
        label: "4 kOhm",
        componentId: "rf",
      },
      { id: "w4", kind: "wire", x: 250, y: 78, x2: 250, y2: 104 },
      {
        id: "rg",
        kind: "resistor",
        x: 230,
        y: 144,
        x2: 230,
        y2: 205,
        label: "1 kOhm",
        componentId: "rg",
      },
      { id: "g1", kind: "ground", x: 230, y: 225 },
      {
        id: "lbl",
        kind: "label",
        x: 38,
        y: 48,
        label: "Closed-loop gain and sinusoidal response preview",
      },
    ],
    learningGoals: [
      "Relate resistor ratio to closed-loop gain.",
      "Inspect feedback paths directly on the schematic preview.",
      "Use sinusoidal input to verify output amplitude scaling.",
    ],
    waveform: {
      type: "op-amp-sine",
      amplitude: 0.5,
      frequencyHz: 120,
    },
  },
]

export function calculateMetrics(preset: AnalogCircuitPreset): readonly AnalogMetric[] {
  switch (preset.id) {
    case "rc-low-pass": {
      const resistance = getComponentValue(preset, "r1")
      const capacitance = getComponentValue(preset, "c1")
      const cutoffHz = 1 / (2 * Math.PI * resistance * capacitance)
      const tauMs = resistance * capacitance * 1000

      return [
        { label: "Cutoff", value: cutoffHz, unit: "Hz" },
        { label: "Time Constant", value: tauMs, unit: "ms" },
        { label: "Input Step", value: getComponentValue(preset, "vin"), unit: "V" },
      ]
    }
    case "rl-step": {
      const resistance = getComponentValue(preset, "r1")
      const inductance = getComponentValue(preset, "l1")
      const sourceVoltage = getComponentValue(preset, "vin")
      const tauMs = (inductance / resistance) * 1000
      const steadyCurrent = sourceVoltage / resistance
      const storedEnergy = 0.5 * inductance * steadyCurrent * steadyCurrent

      return [
        { label: "Time Constant", value: tauMs, unit: "ms" },
        { label: "Steady Current", value: steadyCurrent * 1000, unit: "mA" },
        { label: "Stored Energy", value: storedEnergy * 1000, unit: "mJ" },
      ]
    }
    case "op-amp-stage": {
      const rg = getComponentValue(preset, "rg")
      const rf = getComponentValue(preset, "rf")
      const gain = 1 + rf / rg
      const inputAmplitude = getComponentValue(preset, "vin")

      return [
        { label: "Closed-Loop Gain", value: gain, unit: "V/V" },
        { label: "Input Amplitude", value: inputAmplitude, unit: "Vpk" },
        { label: "Output Amplitude", value: inputAmplitude * gain, unit: "Vpk" },
      ]
    }
    default:
      return []
  }
}

export function generateWaveformSamples(
  preset: AnalogCircuitPreset,
  durationMs: number,
  sampleCount: number,
): readonly WaveformSample[] {
  const safeDurationMs = Math.max(durationMs, 1)
  const safeSampleCount = Math.max(sampleCount, 32)
  const step = safeDurationMs / (safeSampleCount - 1)
  const metrics = calculateMetrics(preset)

  return Array.from({ length: safeSampleCount }, (_, index) => {
    const timeMs = index * step

    switch (preset.waveform.type) {
      case "rc-step": {
        const tauMs = getMetricValue(metrics, "Time Constant")
        const amplitude = getComponentValue(preset, "vin")

        return {
          timeMs,
          value: amplitude * (1 - Math.exp(-timeMs / tauMs)),
        }
      }
      case "rl-step": {
        const targetCurrent = getMetricValue(metrics, "Steady Current") / 1000
        const tauMs = getMetricValue(metrics, "Time Constant")

        return {
          timeMs,
          value: targetCurrent * (1 - Math.exp(-timeMs / tauMs)) * 1000,
        }
      }
      case "op-amp-sine": {
        const gain = getMetricValue(metrics, "Closed-Loop Gain")
        const frequencyHz = preset.waveform.frequencyHz ?? 60
        const radians = (2 * Math.PI * frequencyHz * timeMs) / 1000

        return {
          timeMs,
          value: getComponentValue(preset, "vin") * gain * Math.sin(radians),
        }
      }
    }
  })
}

export function buildWorkingCircuit(
  preset: AnalogCircuitPreset,
  componentValues: Partial<Record<string, number>>,
): AnalogCircuitPreset {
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

function sanitizeComponentValue(kind: AnalogComponentSpec["kind"], value: number): number {
  if (kind === "op-amp") {
    return value
  }

  return Math.max(value, 0.000001)
}

function describeComponent(component: AnalogComponentSpec): string {
  if (component.kind === "op-amp" || component.unit === "stage") {
    return component.label
  }

  return `${component.label} ${formatEngineeringValue(component.value, component.unit)}`
}

function formatEngineeringValue(value: number, unit: string): string {
  const magnitude = Math.abs(value)

  if (unit === "Ohm") {
    if (magnitude >= 1_000_000) {
      return `${(value / 1_000_000).toFixed(2)} MOhm`
    }

    if (magnitude >= 1000) {
      return `${(value / 1000).toFixed(2)} kOhm`
    }

    return `${value.toFixed(0)} Ohm`
  }

  if (unit === "F") {
    if (magnitude < 0.000001) {
      return `${(value * 1_000_000_000).toFixed(2)} nF`
    }

    if (magnitude < 0.001) {
      return `${(value * 1_000_000).toFixed(2)} uF`
    }

    return `${value.toFixed(3)} F`
  }

  if (unit === "H") {
    if (magnitude < 1) {
      return `${(value * 1000).toFixed(2)} mH`
    }

    return `${value.toFixed(3)} H`
  }

  return `${value.toFixed(3)} ${unit}`
}

function getComponentValue(preset: AnalogCircuitPreset, componentId: string): number {
  const component = preset.components.find((entry) => entry.id === componentId)

  if (!component) {
    throw new Error(`Unknown component ${componentId} for preset ${preset.id}`)
  }

  return component.value
}

function getMetricValue(metrics: readonly AnalogMetric[], label: string): number {
  const metric = metrics.find((entry) => entry.label === label)

  if (!metric) {
    throw new Error(`Unknown metric ${label}`)
  }

  return metric.value
}
