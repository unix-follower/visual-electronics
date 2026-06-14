export type UsageFrequency = "daily" | "weekly"

export type RendererKind = "webgpu" | "canvas2d"

export interface RendererStatus {
  readonly preferred: RendererKind
  readonly active: RendererKind
  readonly available: readonly RendererKind[]
  readonly summary: string
}

export type MixedSignalValue = number

export type MixedSignalPrimitiveKind =
  | "wire"
  | "input"
  | "output"
  | "block"
  | "comparator"
  | "adc"
  | "dac"
  | "timer"
  | "pll"
  | "node"
  | "label"

export interface MixedSignalScenePrimitive {
  readonly id: string
  readonly kind: MixedSignalPrimitiveKind
  readonly x: number
  readonly y: number
  readonly x2?: number
  readonly y2?: number
  readonly label?: string
  readonly componentId?: string
}

export interface MixedSignalComponentSpec {
  readonly id: string
  readonly label: string
  readonly kind:
    | "analog-input"
    | "threshold"
    | "state"
    | "clock"
    | "code-bit"
    | "resistor"
    | "capacitor"
    | "frequency"
  readonly value: number
  readonly unit: "V" | "bit" | "state" | "MHz" | "kHz" | "Ohm" | "uF"
}

export interface MixedSignalMetric {
  readonly label: string
  readonly value: number
  readonly unit: string
}

export interface MixedSignalWaveformProfile {
  readonly type:
    | "comparator-threshold"
    | "schmitt-trigger"
    | "adc-sampling"
    | "dac-reconstruction"
    | "555-astable"
    | "simple-pll"
  readonly signalOrder: readonly string[]
  readonly propagationDelayUs: number
}

export interface MixedSignalCircuitPreset {
  readonly id: string
  readonly title: string
  readonly summary: string
  readonly usageFrequency: UsageFrequency
  readonly analysisFocus: "threshold" | "conversion" | "timing"
  readonly components: readonly MixedSignalComponentSpec[]
  readonly scene: readonly MixedSignalScenePrimitive[]
  readonly learningGoals: readonly string[]
  readonly waveform: MixedSignalWaveformProfile
}

export interface MixedSignalWaveformSample {
  readonly timeUs: number
  readonly signals: Readonly<Record<string, MixedSignalValue>>
}

const DEFAULT_SUPPLY_VOLTAGE = 5
const ADC_MAX_CODE = 7

export const MIXED_SIGNAL_PRESETS: readonly MixedSignalCircuitPreset[] = [
  {
    id: "comparator-threshold",
    title: "Comparator Threshold Demo",
    summary:
      "Daily mixed-signal baseline for threshold comparison between an analog input and a reference voltage.",
    usageFrequency: "daily",
    analysisFocus: "threshold",
    components: [
      { id: "vin", label: "Vin", kind: "analog-input", value: 3.2, unit: "V" },
      { id: "vref", label: "Vref", kind: "threshold", value: 2.5, unit: "V" },
    ],
    scene: [
      { id: "vin-in", kind: "input", x: 38, y: 82, label: "Vin 3.20 V", componentId: "vin" },
      { id: "vref-in", kind: "input", x: 38, y: 152, label: "Vref 2.50 V", componentId: "vref" },
      { id: "cmp", kind: "comparator", x: 212, y: 96, label: "COMP" },
      { id: "out", kind: "output", x: 366, y: 112, label: "OUT 1" },
      {
        id: "lbl",
        kind: "label",
        x: 30,
        y: 28,
        label: "Comparator output switches when Vin crosses the reference threshold",
      },
    ],
    learningGoals: [
      "Relate analog overdrive to a digital output transition.",
      "See why comparator thresholds matter at analog-to-digital boundaries.",
      "Use propagation delay to connect schematic intent to timing output.",
    ],
    waveform: {
      type: "comparator-threshold",
      signalOrder: ["vin", "vref", "out"],
      propagationDelayUs: 6,
    },
  },
  {
    id: "schmitt-trigger",
    title: "Schmitt Trigger Demo",
    summary: "Weekly hysteresis reference for noise rejection and threshold window behavior.",
    usageFrequency: "weekly",
    analysisFocus: "threshold",
    components: [
      { id: "vin", label: "Vin", kind: "analog-input", value: 2.2, unit: "V" },
      { id: "vlow", label: "Vlow", kind: "threshold", value: 1.2, unit: "V" },
      { id: "vhigh", label: "Vhigh", kind: "threshold", value: 2.0, unit: "V" },
      { id: "q", label: "Q", kind: "state", value: 0, unit: "state" },
    ],
    scene: [
      { id: "vin-in", kind: "input", x: 36, y: 84, label: "Vin 2.20 V", componentId: "vin" },
      { id: "vhigh-in", kind: "input", x: 36, y: 140, label: "Vhigh 2.00 V", componentId: "vhigh" },
      { id: "vlow-in", kind: "input", x: 36, y: 188, label: "Vlow 1.20 V", componentId: "vlow" },
      { id: "schmitt", kind: "block", x: 212, y: 96, label: "SCHMITT" },
      { id: "out", kind: "output", x: 366, y: 114, label: "Q 0", componentId: "q" },
      {
        id: "lbl",
        kind: "label",
        x: 30,
        y: 26,
        label: "Hysteresis preserves state until the input crosses a window boundary",
      },
    ],
    learningGoals: [
      "Separate upper and lower switching thresholds.",
      "See how hysteresis holds state within the dead band.",
      "Connect noise immunity to threshold window width.",
    ],
    waveform: {
      type: "schmitt-trigger",
      signalOrder: ["vin", "vlow", "vhigh", "out"],
      propagationDelayUs: 8,
    },
  },
  {
    id: "adc-sampling",
    title: "ADC Sampling Demo",
    summary:
      "Daily converter baseline for quantization from an analog input into a sampled digital code.",
    usageFrequency: "daily",
    analysisFocus: "conversion",
    components: [
      { id: "vin", label: "Vin", kind: "analog-input", value: 2.75, unit: "V" },
      { id: "vref", label: "Vref", kind: "threshold", value: 5, unit: "V" },
      { id: "fs", label: "Fs", kind: "clock", value: 2, unit: "MHz" },
    ],
    scene: [
      { id: "vin-in", kind: "input", x: 40, y: 84, label: "Vin 2.75 V", componentId: "vin" },
      { id: "vref-in", kind: "input", x: 40, y: 148, label: "Vref 5.00 V", componentId: "vref" },
      { id: "fs-in", kind: "input", x: 146, y: 196, label: "Fs 2.00 MHz", componentId: "fs" },
      { id: "adc", kind: "adc", x: 218, y: 96, label: "3-BIT ADC" },
      { id: "q2", kind: "output", x: 374, y: 92, label: "Q2 1" },
      { id: "q1", kind: "output", x: 374, y: 132, label: "Q1 0" },
      { id: "q0", kind: "output", x: 374, y: 172, label: "Q0 0" },
      {
        id: "lbl",
        kind: "label",
        x: 32,
        y: 28,
        label: "Quantization maps the analog input to the nearest representable output code",
      },
    ],
    learningGoals: [
      "Connect analog amplitude to quantized output code.",
      "Relate reference voltage to LSB size and code range.",
      "Use timing checkpoints to see when sampled bits become valid.",
    ],
    waveform: {
      type: "adc-sampling",
      signalOrder: ["vin", "q2", "q1", "q0"],
      propagationDelayUs: 6,
    },
  },
  {
    id: "dac-reconstruction",
    title: "DAC Reconstruction Demo",
    summary: "Weekly converter reference for turning a digital code back into an analog level.",
    usageFrequency: "weekly",
    analysisFocus: "conversion",
    components: [
      { id: "b2", label: "B2", kind: "code-bit", value: 1, unit: "bit" },
      { id: "b1", label: "B1", kind: "code-bit", value: 0, unit: "bit" },
      { id: "b0", label: "B0", kind: "code-bit", value: 1, unit: "bit" },
      { id: "vref", label: "Vref", kind: "threshold", value: 5, unit: "V" },
    ],
    scene: [
      { id: "b2-in", kind: "input", x: 42, y: 74, label: "B2 1", componentId: "b2" },
      { id: "b1-in", kind: "input", x: 42, y: 126, label: "B1 0", componentId: "b1" },
      { id: "b0-in", kind: "input", x: 42, y: 178, label: "B0 1", componentId: "b0" },
      { id: "dac", kind: "dac", x: 222, y: 98, label: "3-BIT DAC" },
      { id: "vout", kind: "output", x: 372, y: 116, label: "Vout 3.57 V" },
      {
        id: "lbl",
        kind: "label",
        x: 32,
        y: 26,
        label: "Digital code words reconstruct an analog output level after settling",
      },
    ],
    learningGoals: [
      "Decode a binary input word into an analog output voltage.",
      "See the role of Vref in setting full-scale output.",
      "Connect code changes to analog reconstruction delay.",
    ],
    waveform: {
      type: "dac-reconstruction",
      signalOrder: ["b2", "b1", "b0", "vout"],
      propagationDelayUs: 6,
    },
  },
  {
    id: "555-astable",
    title: "555 Astable Demo",
    summary:
      "Weekly timing reference for a free-running oscillator with a square output and capacitor ramp.",
    usageFrequency: "weekly",
    analysisFocus: "timing",
    components: [
      { id: "ra", label: "Ra", kind: "resistor", value: 1000, unit: "Ohm" },
      { id: "rb", label: "Rb", kind: "resistor", value: 2200, unit: "Ohm" },
      { id: "c1", label: "C1", kind: "capacitor", value: 1, unit: "uF" },
    ],
    scene: [
      { id: "ra", kind: "block", x: 120, y: 68, label: "Ra 1.00 kOhm", componentId: "ra" },
      { id: "rb", kind: "block", x: 120, y: 126, label: "Rb 2.20 kOhm", componentId: "rb" },
      { id: "timer", kind: "timer", x: 240, y: 94, label: "555" },
      { id: "cap", kind: "block", x: 240, y: 186, label: "C1 1.00 uF", componentId: "c1" },
      { id: "out", kind: "output", x: 382, y: 112, label: "OUT" },
      {
        id: "lbl",
        kind: "label",
        x: 32,
        y: 28,
        label: "Resistor and capacitor values set the oscillation period and duty cycle",
      },
    ],
    learningGoals: [
      "Relate resistor and capacitor values to oscillation frequency.",
      "Connect charge and discharge timing to duty cycle.",
      "Compare digital output state with analog capacitor voltage.",
    ],
    waveform: {
      type: "555-astable",
      signalOrder: ["out", "cap"],
      propagationDelayUs: 0,
    },
  },
  {
    id: "simple-pll",
    title: "Simple PLL Demo",
    summary: "Weekly mixed-signal reference for frequency error correction and lock acquisition.",
    usageFrequency: "weekly",
    analysisFocus: "timing",
    components: [
      { id: "fin", label: "Fin", kind: "frequency", value: 100, unit: "kHz" },
      { id: "fvco", label: "Free VCO", kind: "frequency", value: 92, unit: "kHz" },
      { id: "lock", label: "Lock", kind: "state", value: 0, unit: "state" },
    ],
    scene: [
      { id: "fin-in", kind: "input", x: 34, y: 102, label: "Fin 100.00 kHz", componentId: "fin" },
      { id: "pll", kind: "pll", x: 206, y: 92, label: "PLL" },
      {
        id: "fvco-out",
        kind: "output",
        x: 370,
        y: 106,
        label: "Fvco 92.00 kHz",
        componentId: "fvco",
      },
      { id: "lock-out", kind: "output", x: 370, y: 154, label: "Lock 0", componentId: "lock" },
      {
        id: "lbl",
        kind: "label",
        x: 28,
        y: 28,
        label: "Loop correction pulls the VCO toward the reference until lock is achieved",
      },
    ],
    learningGoals: [
      "Track frequency error as the loop approaches lock.",
      "Connect control action to VCO correction over time.",
      "Use lock state to see when the reference and VCO align.",
    ],
    waveform: {
      type: "simple-pll",
      signalOrder: ["fin", "fvco", "lock", "vctrl"],
      propagationDelayUs: 32,
    },
  },
]

export function calculateMetrics(preset: MixedSignalCircuitPreset): readonly MixedSignalMetric[] {
  switch (preset.id) {
    case "comparator-threshold": {
      const vin = getComponentValue(preset, "vin")
      const vref = getComponentValue(preset, "vref")
      const output = vin >= vref ? 1 : 0

      return [
        { label: "Input", value: vin, unit: "V" },
        { label: "Threshold", value: vref, unit: "V" },
        { label: "Output", value: output, unit: "bit" },
        { label: "Overdrive", value: vin - vref, unit: "V" },
      ]
    }
    case "schmitt-trigger": {
      const vin = getComponentValue(preset, "vin")
      const lower = getComponentValue(preset, "vlow")
      const upper = getComponentValue(preset, "vhigh")
      const output = getSchmittOutput(preset)

      return [
        { label: "Input", value: vin, unit: "V" },
        { label: "Lower Threshold", value: lower, unit: "V" },
        { label: "Upper Threshold", value: upper, unit: "V" },
        { label: "Output", value: output, unit: "bit" },
      ]
    }
    case "adc-sampling": {
      const vin = getComponentValue(preset, "vin")
      const vref = getComponentValue(preset, "vref")
      const code = quantizeAnalogInput(vin, vref)
      const lsb = vref / ADC_MAX_CODE

      return [
        { label: "Input", value: vin, unit: "V" },
        { label: "Quantized Code", value: code, unit: "count" },
        { label: "Quantized Voltage", value: (code / ADC_MAX_CODE) * vref, unit: "V" },
        { label: "LSB Size", value: lsb, unit: "V" },
      ]
    }
    case "dac-reconstruction": {
      const vref = getComponentValue(preset, "vref")
      const code = decodeDacCode(preset)
      const lsb = vref / ADC_MAX_CODE

      return [
        { label: "Input Code", value: code, unit: "count" },
        { label: "Output Voltage", value: (code / ADC_MAX_CODE) * vref, unit: "V" },
        { label: "LSB Size", value: lsb, unit: "V" },
        { label: "Settling Delay", value: preset.waveform.propagationDelayUs, unit: "us" },
      ]
    }
    case "555-astable": {
      const astable = getAstableProperties(preset)

      return [
        { label: "Frequency", value: astable.frequencyHz / 1000, unit: "kHz" },
        { label: "Duty Cycle", value: astable.dutyCycle * 100, unit: "%" },
        { label: "Period", value: astable.periodUs, unit: "us" },
        { label: "High Time", value: astable.highTimeUs, unit: "us" },
      ]
    }
    case "simple-pll": {
      const inputFrequency = getComponentValue(preset, "fin")
      const freeVcoFrequency = getComponentValue(preset, "fvco")
      const lockState = getComponentValue(preset, "lock")

      return [
        { label: "Input Frequency", value: inputFrequency, unit: "kHz" },
        { label: "Free-Run Frequency", value: freeVcoFrequency, unit: "kHz" },
        { label: "Frequency Error", value: inputFrequency - freeVcoFrequency, unit: "kHz" },
        { label: "Lock State", value: lockState, unit: "state" },
      ]
    }
    default:
      return []
  }
}

export function generateWaveformSamples(
  preset: MixedSignalCircuitPreset,
  durationUs: number,
  sampleCount: number,
): readonly MixedSignalWaveformSample[] {
  const safeDurationUs = Math.max(durationUs, 1)
  const safeSampleCount = Math.max(sampleCount, 8)
  const step = safeDurationUs / (safeSampleCount - 1)

  return Array.from({ length: safeSampleCount }, (_, index) => {
    const timeUs = index * step

    return {
      timeUs,
      signals: sampleSignalsAtTime(preset, timeUs),
    }
  })
}

export function buildWorkingCircuit(
  preset: MixedSignalCircuitPreset,
  componentValues: Partial<Record<string, number>>,
): MixedSignalCircuitPreset {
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
  preset: MixedSignalCircuitPreset,
  timeUs: number,
): Readonly<Record<string, MixedSignalValue>> {
  switch (preset.waveform.type) {
    case "comparator-threshold": {
      const vin = getComponentValue(preset, "vin")
      const vref = getComponentValue(preset, "vref")
      const out = timeUs >= preset.waveform.propagationDelayUs ? (vin >= vref ? 1 : 0) : 0

      return {
        vin,
        vref,
        out,
      }
    }
    case "schmitt-trigger": {
      const vin = getComponentValue(preset, "vin")
      const vlow = getComponentValue(preset, "vlow")
      const vhigh = getComponentValue(preset, "vhigh")
      const out =
        timeUs >= preset.waveform.propagationDelayUs
          ? getSchmittOutput(preset)
          : getComponentValue(preset, "q")

      return {
        vin,
        vlow,
        vhigh,
        out,
      }
    }
    case "adc-sampling": {
      const vin = getComponentValue(preset, "vin")
      const code =
        timeUs >= preset.waveform.propagationDelayUs
          ? quantizeAnalogInput(vin, getComponentValue(preset, "vref"))
          : 0

      return {
        vin,
        q2: (code >> 2) & 1,
        q1: (code >> 1) & 1,
        q0: code & 1,
      }
    }
    case "dac-reconstruction": {
      const b2 = getComponentValue(preset, "b2")
      const b1 = getComponentValue(preset, "b1")
      const b0 = getComponentValue(preset, "b0")
      const vout =
        timeUs >= preset.waveform.propagationDelayUs
          ? roundValue((decodeDacCode(preset) / ADC_MAX_CODE) * getComponentValue(preset, "vref"))
          : 0

      return {
        b2,
        b1,
        b0,
        vout,
      }
    }
    case "555-astable": {
      const astable = getAstableProperties(preset)
      const normalizedTime = timeUs % astable.periodUs
      const output = normalizedTime < astable.highTimeUs ? 1 : 0
      const capacitorVoltage = getAstableCapacitorVoltage(
        normalizedTime,
        astable.highTimeUs,
        astable.periodUs,
      )

      return {
        out: output,
        cap: roundValue(capacitorVoltage),
      }
    }
    case "simple-pll": {
      const fin = getComponentValue(preset, "fin")
      const fvcoFree = getComponentValue(preset, "fvco")
      const convergence = Math.min(timeUs / preset.waveform.propagationDelayUs, 1)
      const lock = timeUs >= preset.waveform.propagationDelayUs ? 1 : 0
      const fvco = roundValue(fvcoFree + (fin - fvcoFree) * convergence)
      const vctrl = roundValue(0.2 + 0.2 * convergence)

      return {
        fin,
        fvco,
        lock,
        vctrl,
      }
    }
  }
}

function getSchmittOutput(preset: MixedSignalCircuitPreset): number {
  const vin = getComponentValue(preset, "vin")
  const lower = getComponentValue(preset, "vlow")
  const upper = getComponentValue(preset, "vhigh")
  const currentState = getComponentValue(preset, "q")

  if (vin >= upper) {
    return 1
  }

  if (vin <= lower) {
    return 0
  }

  return currentState
}

function quantizeAnalogInput(inputVoltage: number, referenceVoltage: number): number {
  const normalizedInput = clamp(inputVoltage / Math.max(referenceVoltage, 0.0001), 0, 1)

  return Math.round(normalizedInput * ADC_MAX_CODE)
}

function decodeDacCode(preset: MixedSignalCircuitPreset): number {
  return (
    getComponentValue(preset, "b2") * 4 +
    getComponentValue(preset, "b1") * 2 +
    getComponentValue(preset, "b0")
  )
}

function getAstableProperties(preset: MixedSignalCircuitPreset): {
  readonly frequencyHz: number
  readonly dutyCycle: number
  readonly periodUs: number
  readonly highTimeUs: number
} {
  const ra = getComponentValue(preset, "ra")
  const rb = getComponentValue(preset, "rb")
  const capacitanceFarads = getComponentValue(preset, "c1") * 1e-6
  const frequencyHz = 1.44 / ((ra + 2 * rb) * capacitanceFarads)
  const dutyCycle = (ra + rb) / (ra + 2 * rb)
  const periodUs = (1 / frequencyHz) * 1e6
  const highTimeUs = periodUs * dutyCycle

  return {
    frequencyHz,
    dutyCycle,
    periodUs,
    highTimeUs,
  }
}

function getAstableCapacitorVoltage(
  normalizedTimeUs: number,
  highTimeUs: number,
  periodUs: number,
): number {
  const lowThreshold = DEFAULT_SUPPLY_VOLTAGE / 3
  const highThreshold = (DEFAULT_SUPPLY_VOLTAGE * 2) / 3
  const span = highThreshold - lowThreshold

  if (normalizedTimeUs < highTimeUs) {
    return lowThreshold + span * (normalizedTimeUs / highTimeUs)
  }

  const lowTimeUs = periodUs - highTimeUs
  const dischargeFraction = (normalizedTimeUs - highTimeUs) / Math.max(lowTimeUs, 0.0001)

  return highThreshold - span * dischargeFraction
}

function sanitizeComponentValue(kind: MixedSignalComponentSpec["kind"], value: number): number {
  switch (kind) {
    case "code-bit":
    case "state":
      return value >= 0.5 ? 1 : 0
    case "analog-input":
    case "threshold":
      return roundValue(clamp(value, 0, DEFAULT_SUPPLY_VOLTAGE))
    case "clock":
    case "frequency":
      return roundValue(Math.max(value, 0.1))
    case "resistor":
    case "capacitor":
      return roundValue(Math.max(value, 0.001))
    default:
      return roundValue(value)
  }
}

function describeComponent(component: MixedSignalComponentSpec): string {
  return `${component.label} ${formatComponentValue(component.value, component.unit)}`
}

function formatComponentValue(value: number, unit: MixedSignalComponentSpec["unit"]): string {
  switch (unit) {
    case "bit":
    case "state":
      return `${Math.round(value)}`
    case "Ohm":
      return value >= 1000
        ? `${roundValue(value / 1000, 2).toFixed(2)} kOhm`
        : `${roundValue(value, 2).toFixed(2)} Ohm`
    case "uF":
      return `${roundValue(value, 2).toFixed(2)} uF`
    case "V":
    case "MHz":
    case "kHz":
      return `${roundValue(value, 2).toFixed(2)} ${unit}`
    default:
      return `${roundValue(value, 2).toFixed(2)} ${unit}`
  }
}

function getComponentValue(preset: MixedSignalCircuitPreset, componentId: string): number {
  return preset.components.find((component) => component.id === componentId)?.value ?? 0
}

function roundValue(value: number, digits = 3): number {
  const multiplier = 10 ** digits
  return Math.round(value * multiplier) / multiplier
}

function clamp(value: number, min: number, max: number): number {
  return Math.min(Math.max(value, min), max)
}
