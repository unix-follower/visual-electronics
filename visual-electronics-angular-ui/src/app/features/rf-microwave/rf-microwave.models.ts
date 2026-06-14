export type UsageFrequency = "daily" | "weekly"

export type RendererKind = "webgpu" | "canvas2d"

export interface RendererStatus {
  readonly preferred: RendererKind
  readonly active: RendererKind
  readonly available: readonly RendererKind[]
  readonly summary: string
}

export type RfAnalysisFocus =
  | "matching"
  | "filtering"
  | "propagation"
  | "gain"
  | "conversion"
  | "modulation"
  | "radiation"

export type RfPrimitiveKind = "port" | "block" | "transmission-line" | "antenna" | "label"

export interface RfScenePrimitive {
  readonly id: string
  readonly kind: RfPrimitiveKind
  readonly x: number
  readonly y: number
  readonly x2?: number
  readonly y2?: number
  readonly label?: string
  readonly componentId?: string
}

export type RfComponentKind =
  | "impedance"
  | "capacitance"
  | "inductance"
  | "frequency"
  | "bandwidth"
  | "length"
  | "velocity-factor"
  | "gain"
  | "noise-figure"
  | "power"
  | "modulation-index"
  | "efficiency"

export type RfUnit =
  | "Ohm"
  | "pF"
  | "nH"
  | "MHz"
  | "GHz"
  | "cm"
  | "%"
  | "dB"
  | "dBm"
  | "dBi"
  | "ns"
  | "ratio"

export interface RfComponentSpec {
  readonly id: string
  readonly label: string
  readonly kind: RfComponentKind
  readonly value: number
  readonly unit: RfUnit
}

export interface RfMetric {
  readonly label: string
  readonly value: number
  readonly unit: string
}

export interface RfWaveformProfile {
  readonly type:
    | "impedance-matching"
    | "band-pass-filter"
    | "transmission-line"
    | "rf-amplifier"
    | "rf-mixer"
    | "am-modulation"
    | "antenna-link"
  readonly signalOrder: readonly string[]
  readonly propagationDelayNs: number
}

export interface RfSweepProfile {
  readonly type:
    | "return-loss-sweep"
    | "filter-response"
    | "phase-delay"
    | "gain-response"
    | "conversion-response"
    | "spectrum-response"
    | "antenna-response"
  readonly startMHz: number
  readonly stopMHz: number
  readonly sampleCount: number
  readonly traceOrder: readonly string[]
}

export interface RfCircuitPreset {
  readonly id: string
  readonly title: string
  readonly summary: string
  readonly usageFrequency: UsageFrequency
  readonly analysisFocus: RfAnalysisFocus
  readonly components: readonly RfComponentSpec[]
  readonly scene: readonly RfScenePrimitive[]
  readonly learningGoals: readonly string[]
  readonly waveform: RfWaveformProfile
  readonly sweep: RfSweepProfile
}

export interface RfWaveformSample {
  readonly timeNs: number
  readonly signals: Readonly<Record<string, number>>
}

export interface RfSweepSample {
  readonly frequencyMHz: number
  readonly traces: Readonly<Record<string, number>>
}

const SPEED_OF_LIGHT_CM_PER_NS = 29.9792458

export const RF_MICROWAVE_PRESETS: readonly RfCircuitPreset[] = [
  {
    id: "impedance-matching-l-network",
    title: "Impedance Matching Network",
    summary:
      "Daily RF baseline for return loss, VSWR, and matched power transfer near a target frequency.",
    usageFrequency: "daily",
    analysisFocus: "matching",
    components: [
      { id: "zs", label: "Zs", kind: "impedance", value: 75, unit: "Ohm" },
      { id: "zl", label: "Zl", kind: "impedance", value: 50, unit: "Ohm" },
      { id: "f0", label: "F0", kind: "frequency", value: 2400, unit: "MHz" },
      { id: "cmatch", label: "Cmatch", kind: "capacitance", value: 1.2, unit: "pF" },
      { id: "lmatch", label: "Lmatch", kind: "inductance", value: 4.7, unit: "nH" },
    ],
    scene: [
      { id: "src", kind: "port", x: 44, y: 96, label: "Zs 75.00 Ohm", componentId: "zs" },
      { id: "net", kind: "block", x: 178, y: 84, label: "L-MATCH" },
      { id: "cap", kind: "block", x: 178, y: 154, label: "Cmatch 1.20 pF", componentId: "cmatch" },
      { id: "ind", kind: "block", x: 296, y: 154, label: "Lmatch 4.70 nH", componentId: "lmatch" },
      { id: "load", kind: "port", x: 356, y: 96, label: "Zl 50.00 Ohm", componentId: "zl" },
      {
        id: "lbl",
        kind: "label",
        x: 34,
        y: 28,
        label: "Matching narrows reflection around the tuned band and improves delivered power.",
      },
    ],
    learningGoals: [
      "Relate return loss and VSWR to impedance mismatch.",
      "See how a tuned network improves reflection near a target band.",
      "Compare source and load impedance directly in the circuit view.",
    ],
    waveform: {
      type: "impedance-matching",
      signalOrder: ["incident", "reflected", "delivered"],
      propagationDelayNs: 0.8,
    },
    sweep: {
      type: "return-loss-sweep",
      startMHz: 2100,
      stopMHz: 2700,
      sampleCount: 11,
      traceOrder: ["returnLossDb"],
    },
  },
  {
    id: "rf-band-pass-filter",
    title: "Passive RF Band-Pass Filter",
    summary:
      "Daily filter reference for center frequency, bandwidth, and insertion loss across a sweep.",
    usageFrequency: "daily",
    analysisFocus: "filtering",
    components: [
      { id: "fc", label: "Fc", kind: "frequency", value: 915, unit: "MHz" },
      { id: "bw", label: "BW", kind: "bandwidth", value: 120, unit: "MHz" },
      { id: "il", label: "IL", kind: "gain", value: 1.8, unit: "dB" },
    ],
    scene: [
      { id: "in", kind: "port", x: 44, y: 104, label: "Fc 915.00 MHz", componentId: "fc" },
      { id: "filter", kind: "block", x: 190, y: 88, label: "BAND-PASS" },
      { id: "bw-card", kind: "block", x: 190, y: 156, label: "BW 120.00 MHz", componentId: "bw" },
      { id: "out", kind: "port", x: 360, y: 104, label: "IL 1.80 dB", componentId: "il" },
      {
        id: "lbl",
        kind: "label",
        x: 34,
        y: 28,
        label: "The pass-band keeps desired channels while attenuation rises away from center.",
      },
    ],
    learningGoals: [
      "Connect center frequency and bandwidth to Q.",
      "See insertion loss at the pass-band peak.",
      "Compare pass-band and stop-band behavior from one preset.",
    ],
    waveform: {
      type: "band-pass-filter",
      signalOrder: ["vin", "vout"],
      propagationDelayNs: 1.2,
    },
    sweep: {
      type: "filter-response",
      startMHz: 780,
      stopMHz: 1050,
      sampleCount: 11,
      traceOrder: ["gainDb"],
    },
  },
  {
    id: "transmission-line-mismatch",
    title: "Transmission Line Mismatch",
    summary:
      "Weekly propagation reference for delay, reflections, and load mismatch on a finite line.",
    usageFrequency: "weekly",
    analysisFocus: "propagation",
    components: [
      { id: "length", label: "Length", kind: "length", value: 30, unit: "cm" },
      { id: "vf", label: "VF", kind: "velocity-factor", value: 66, unit: "%" },
      { id: "z0", label: "Z0", kind: "impedance", value: 50, unit: "Ohm" },
      { id: "zl", label: "Zl", kind: "impedance", value: 100, unit: "Ohm" },
    ],
    scene: [
      { id: "src", kind: "port", x: 40, y: 102, label: "Z0 50.00 Ohm", componentId: "z0" },
      {
        id: "line",
        kind: "transmission-line",
        x: 140,
        y: 114,
        x2: 326,
        y2: 114,
        label: "Line 30.00 cm",
        componentId: "length",
      },
      { id: "vf-card", kind: "block", x: 186, y: 162, label: "VF 66.00 %", componentId: "vf" },
      { id: "load", kind: "port", x: 352, y: 102, label: "Zl 100.00 Ohm", componentId: "zl" },
      {
        id: "lbl",
        kind: "label",
        x: 34,
        y: 28,
        label: "Delay and reflection rise with line length and load mismatch.",
      },
    ],
    learningGoals: [
      "Connect physical length and velocity factor to propagation delay.",
      "Use load mismatch to explain reflected energy.",
      "Read both delay and reflection from one time-domain view.",
    ],
    waveform: {
      type: "transmission-line",
      signalOrder: ["vin", "vload", "vrefl"],
      propagationDelayNs: 1.5,
    },
    sweep: {
      type: "phase-delay",
      startMHz: 500,
      stopMHz: 1500,
      sampleCount: 11,
      traceOrder: ["phaseDeg", "returnLossDb"],
    },
  },
  {
    id: "rf-gain-stage",
    title: "RF Gain Stage",
    summary:
      "Weekly gain reference for small-signal amplification, output power, and bandwidth roll-off.",
    usageFrequency: "weekly",
    analysisFocus: "gain",
    components: [
      { id: "fin", label: "Fin", kind: "frequency", value: 2400, unit: "MHz" },
      { id: "gain", label: "Gain", kind: "gain", value: 14, unit: "dB" },
      { id: "nf", label: "NF", kind: "noise-figure", value: 2.1, unit: "dB" },
      { id: "pin", label: "Pin", kind: "power", value: -10, unit: "dBm" },
      { id: "p1db", label: "P1dB", kind: "power", value: 8, unit: "dBm" },
    ],
    scene: [
      { id: "in", kind: "port", x: 44, y: 102, label: "Pin -10.00 dBm", componentId: "pin" },
      { id: "amp", kind: "block", x: 194, y: 86, label: "LNA / GAIN" },
      {
        id: "gain-card",
        kind: "block",
        x: 194,
        y: 154,
        label: "Gain 14.00 dB",
        componentId: "gain",
      },
      { id: "out", kind: "port", x: 362, y: 102, label: "P1dB 8.00 dBm", componentId: "p1db" },
      {
        id: "lbl",
        kind: "label",
        x: 34,
        y: 28,
        label:
          "Gain lifts desired signals, but bandwidth and compression still constrain performance.",
      },
    ],
    learningGoals: [
      "Connect input power, gain, and output power in the linear region.",
      "Use noise figure as a front-end quality indicator.",
      "See how gain rolls off away from the tuned band.",
    ],
    waveform: {
      type: "rf-amplifier",
      signalOrder: ["vin", "vout"],
      propagationDelayNs: 0.6,
    },
    sweep: {
      type: "gain-response",
      startMHz: 2000,
      stopMHz: 2800,
      sampleCount: 11,
      traceOrder: ["gainDb"],
    },
  },
  {
    id: "mixer-downconversion",
    title: "Mixer Downconversion",
    summary: "Weekly conversion reference for LO injection, IF generation, and conversion loss.",
    usageFrequency: "weekly",
    analysisFocus: "conversion",
    components: [
      { id: "rf", label: "RF", kind: "frequency", value: 2450, unit: "MHz" },
      { id: "lo", label: "LO", kind: "frequency", value: 2400, unit: "MHz" },
      { id: "loss", label: "Loss", kind: "gain", value: 6, unit: "dB" },
    ],
    scene: [
      { id: "rf-port", kind: "port", x: 40, y: 84, label: "RF 2450.00 MHz", componentId: "rf" },
      { id: "lo-port", kind: "port", x: 40, y: 148, label: "LO 2400.00 MHz", componentId: "lo" },
      { id: "mixer", kind: "block", x: 202, y: 92, label: "MIXER" },
      { id: "if-port", kind: "port", x: 360, y: 104, label: "Loss 6.00 dB", componentId: "loss" },
      {
        id: "lbl",
        kind: "label",
        x: 32,
        y: 28,
        label: "The mixer translates RF energy to an intermediate frequency set by RF minus LO.",
      },
    ],
    learningGoals: [
      "Connect RF, LO, and IF frequencies.",
      "Use conversion loss as the mixer performance metric.",
      "See why downconversion changes frequency but not information content.",
    ],
    waveform: {
      type: "rf-mixer",
      signalOrder: ["rf", "lo", "if"],
      propagationDelayNs: 6,
    },
    sweep: {
      type: "conversion-response",
      startMHz: 2350,
      stopMHz: 2550,
      sampleCount: 11,
      traceOrder: ["conversionGainDb"],
    },
  },
  {
    id: "am-modulation-link",
    title: "AM Modulation Demo",
    summary: "Daily modulation reference for carrier, envelope depth, and sideband spacing.",
    usageFrequency: "daily",
    analysisFocus: "modulation",
    components: [
      { id: "carrier", label: "Carrier", kind: "frequency", value: 100, unit: "MHz" },
      { id: "tone", label: "Tone", kind: "frequency", value: 1, unit: "MHz" },
      { id: "depth", label: "Depth", kind: "modulation-index", value: 40, unit: "%" },
    ],
    scene: [
      { id: "tone-port", kind: "port", x: 42, y: 146, label: "Tone 1.00 MHz", componentId: "tone" },
      {
        id: "carrier-port",
        kind: "port",
        x: 42,
        y: 82,
        label: "Carrier 100.00 MHz",
        componentId: "carrier",
      },
      { id: "mod", kind: "block", x: 206, y: 92, label: "AM MOD" },
      {
        id: "depth-card",
        kind: "block",
        x: 206,
        y: 156,
        label: "Depth 40.00 %",
        componentId: "depth",
      },
      { id: "out", kind: "port", x: 366, y: 104, label: "AM OUT" },
      {
        id: "lbl",
        kind: "label",
        x: 34,
        y: 28,
        label: "Envelope depth sets sideband strength and visible amplitude variation over time.",
      },
    ],
    learningGoals: [
      "Connect modulation depth to envelope variation.",
      "Relate tone frequency to sideband spacing.",
      "Use both time and frequency views to explain AM behavior.",
    ],
    waveform: {
      type: "am-modulation",
      signalOrder: ["envelope", "rf"],
      propagationDelayNs: 0,
    },
    sweep: {
      type: "spectrum-response",
      startMHz: 96,
      stopMHz: 104,
      sampleCount: 9,
      traceOrder: ["levelDb"],
    },
  },
  {
    id: "antenna-match-basics",
    title: "Antenna Match Basics",
    summary:
      "Weekly radiation reference for gain, efficiency, and feed mismatch near an ISM band center.",
    usageFrequency: "weekly",
    analysisFocus: "radiation",
    components: [
      { id: "freq", label: "Freq", kind: "frequency", value: 2450, unit: "MHz" },
      { id: "gain", label: "Gain", kind: "gain", value: 2.1, unit: "dBi" },
      { id: "eff", label: "Eff", kind: "efficiency", value: 72, unit: "%" },
      { id: "swr", label: "SWR", kind: "efficiency", value: 1.8, unit: "ratio" },
    ],
    scene: [
      { id: "feed", kind: "port", x: 54, y: 104, label: "Freq 2450.00 MHz", componentId: "freq" },
      {
        id: "match-card",
        kind: "block",
        x: 176,
        y: 148,
        label: "Gain 2.10 dBi",
        componentId: "gain",
      },
      { id: "antenna", kind: "antenna", x: 268, y: 92, label: "PATCH ANT" },
      { id: "eff-card", kind: "block", x: 286, y: 162, label: "Eff 72.00 %", componentId: "eff" },
      {
        id: "lbl",
        kind: "label",
        x: 32,
        y: 28,
        label:
          "Feed mismatch reduces delivered power before the antenna can radiate it efficiently.",
      },
    ],
    learningGoals: [
      "Connect SWR and return loss to antenna feed quality.",
      "Relate efficiency and gain without treating them as the same quantity.",
      "See why a tuned feed matters before field energy can radiate.",
    ],
    waveform: {
      type: "antenna-link",
      signalOrder: ["feed", "reflected", "field"],
      propagationDelayNs: 1,
    },
    sweep: {
      type: "antenna-response",
      startMHz: 2300,
      stopMHz: 2600,
      sampleCount: 11,
      traceOrder: ["gainDbi", "returnLossDb"],
    },
  },
]

export function calculateMetrics(preset: RfCircuitPreset): readonly RfMetric[] {
  switch (preset.id) {
    case "impedance-matching-l-network": {
      const sourceImpedance = getComponentValue(preset, "zs")
      const loadImpedance = getComponentValue(preset, "zl")
      const centerFrequency = getComponentValue(preset, "f0")
      const returnLoss = roundValue(24 - Math.abs(sourceImpedance - loadImpedance) * 0.1)
      const reflection = 10 ** (-returnLoss / 20)
      const vswr = roundValue((1 + reflection) / (1 - reflection))

      return [
        { label: "Source Impedance", value: sourceImpedance, unit: "Ohm" },
        { label: "Load Impedance", value: loadImpedance, unit: "Ohm" },
        { label: "Center Frequency", value: centerFrequency, unit: "MHz" },
        { label: "Return Loss", value: returnLoss, unit: "dB" },
        { label: "VSWR", value: vswr, unit: "ratio" },
      ]
    }
    case "rf-band-pass-filter": {
      const centerFrequency = getComponentValue(preset, "fc")
      const bandwidth = getComponentValue(preset, "bw")
      const insertionLoss = getComponentValue(preset, "il")

      return [
        { label: "Center Frequency", value: centerFrequency, unit: "MHz" },
        { label: "Bandwidth", value: bandwidth, unit: "MHz" },
        { label: "Loaded Q", value: roundValue(centerFrequency / bandwidth), unit: "ratio" },
        { label: "Insertion Loss", value: insertionLoss, unit: "dB" },
      ]
    }
    case "transmission-line-mismatch": {
      const lengthCm = getComponentValue(preset, "length")
      const velocityFactor = getComponentValue(preset, "vf") / 100
      const characteristicImpedance = getComponentValue(preset, "z0")
      const loadImpedance = getComponentValue(preset, "zl")
      const delayNs = roundValue(
        lengthCm / (Math.max(velocityFactor, 0.01) * SPEED_OF_LIGHT_CM_PER_NS),
      )
      const reflection = roundValue(
        Math.abs(
          (loadImpedance - characteristicImpedance) / (loadImpedance + characteristicImpedance),
        ),
      )
      const vswr = roundValue((1 + reflection) / Math.max(1 - reflection, 0.001))

      return [
        { label: "Delay", value: delayNs, unit: "ns" },
        { label: "Reflection Magnitude", value: reflection, unit: "ratio" },
        { label: "VSWR", value: vswr, unit: "ratio" },
        { label: "Characteristic Impedance", value: characteristicImpedance, unit: "Ohm" },
      ]
    }
    case "rf-gain-stage": {
      const inputPower = getComponentValue(preset, "pin")
      const gain = getComponentValue(preset, "gain")
      const noiseFigure = getComponentValue(preset, "nf")
      const p1db = getComponentValue(preset, "p1db")

      return [
        { label: "Input Power", value: inputPower, unit: "dBm" },
        { label: "Small-Signal Gain", value: gain, unit: "dB" },
        { label: "Output Power", value: Math.min(inputPower + gain, p1db), unit: "dBm" },
        { label: "Noise Figure", value: noiseFigure, unit: "dB" },
      ]
    }
    case "mixer-downconversion": {
      const rfFrequency = getComponentValue(preset, "rf")
      const loFrequency = getComponentValue(preset, "lo")
      const conversionLoss = getComponentValue(preset, "loss")

      return [
        { label: "RF Frequency", value: rfFrequency, unit: "MHz" },
        { label: "LO Frequency", value: loFrequency, unit: "MHz" },
        { label: "IF Frequency", value: Math.abs(rfFrequency - loFrequency), unit: "MHz" },
        { label: "Conversion Loss", value: conversionLoss, unit: "dB" },
      ]
    }
    case "am-modulation-link": {
      const carrierFrequency = getComponentValue(preset, "carrier")
      const toneFrequency = getComponentValue(preset, "tone")
      const modulationDepth = getComponentValue(preset, "depth")

      return [
        { label: "Carrier Frequency", value: carrierFrequency, unit: "MHz" },
        { label: "Tone Frequency", value: toneFrequency, unit: "MHz" },
        { label: "Modulation Depth", value: modulationDepth, unit: "%" },
        { label: "Sideband Spacing", value: toneFrequency, unit: "MHz" },
      ]
    }
    case "antenna-match-basics": {
      const frequency = getComponentValue(preset, "freq")
      const gain = getComponentValue(preset, "gain")
      const efficiency = getComponentValue(preset, "eff")
      const swr = getComponentValue(preset, "swr")
      const reflection = (swr - 1) / Math.max(swr + 1, 0.001)

      return [
        { label: "Center Frequency", value: frequency, unit: "MHz" },
        { label: "Gain", value: gain, unit: "dBi" },
        { label: "Efficiency", value: efficiency, unit: "%" },
        {
          label: "Return Loss",
          value: roundValue(-20 * Math.log10(Math.max(reflection, 0.0001))),
          unit: "dB",
        },
      ]
    }
    default:
      return []
  }
}

export function generateWaveformSamples(
  preset: RfCircuitPreset,
  durationNs: number,
  sampleCount: number,
): readonly RfWaveformSample[] {
  const safeDurationNs = Math.max(durationNs, 1)
  const safeSampleCount = Math.max(sampleCount, 8)
  const step = safeDurationNs / (safeSampleCount - 1)

  return Array.from({ length: safeSampleCount }, (_, index) => {
    const timeNs = index * step

    return {
      timeNs,
      signals: sampleSignalsAtTime(preset, timeNs),
    }
  })
}

export function generateSweepSamples(
  preset: RfCircuitPreset,
  sampleCount = preset.sweep.sampleCount,
): readonly RfSweepSample[] {
  const safeSampleCount = Math.max(sampleCount, 3)
  const step = (preset.sweep.stopMHz - preset.sweep.startMHz) / (safeSampleCount - 1)

  return Array.from({ length: safeSampleCount }, (_, index) => {
    const frequencyMHz = preset.sweep.startMHz + step * index

    return {
      frequencyMHz,
      traces: sampleSweepAtFrequency(preset, frequencyMHz),
    }
  })
}

export function buildWorkingCircuit(
  preset: RfCircuitPreset,
  componentValues: Partial<Record<string, number>>,
): RfCircuitPreset {
  const components = preset.components.map((component) => {
    const overrideValue = componentValues[component.id]

    if (overrideValue === undefined || Number.isNaN(overrideValue)) {
      return component
    }

    return {
      ...component,
      value: sanitizeComponentValue(component.kind, component.unit, overrideValue),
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
  preset: RfCircuitPreset,
  timeNs: number,
): Readonly<Record<string, number>> {
  const signalSamplers: Record<
    RfWaveformProfile["type"],
    (currentPreset: RfCircuitPreset, currentTimeNs: number) => Readonly<Record<string, number>>
  > = {
    "impedance-matching": sampleImpedanceMatchingSignals,
    "band-pass-filter": sampleBandPassSignals,
    "transmission-line": sampleTransmissionLineSignals,
    "rf-amplifier": sampleAmplifierSignals,
    "rf-mixer": sampleMixerSignals,
    "am-modulation": sampleModulationSignals,
    "antenna-link": sampleAntennaSignals,
  }

  return signalSamplers[preset.waveform.type](preset, timeNs)
}

function sampleImpedanceMatchingSignals(
  preset: RfCircuitPreset,
  timeNs: number,
): Readonly<Record<string, number>> {
  const returnLoss =
    calculateMetrics(preset).find((metric) => metric.label === "Return Loss")?.value ?? 20
  const reflection = roundValue(10 ** (-returnLoss / 20))
  const delivered = roundValue(1 - reflection)

  return {
    incident: 1,
    reflected: timeNs >= preset.waveform.propagationDelayNs ? reflection : 0,
    delivered: timeNs >= preset.waveform.propagationDelayNs ? delivered : 0,
  }
}

function sampleBandPassSignals(
  preset: RfCircuitPreset,
  timeNs: number,
): Readonly<Record<string, number>> {
  const centerFrequencyMHz = getComponentValue(preset, "fc")
  const insertionLoss = getComponentValue(preset, "il")
  const amplitudeScale = 10 ** (-insertionLoss / 20)
  const radians = ((2 * Math.PI * centerFrequencyMHz) / 1000) * timeNs
  const input = roundValue(Math.sin(radians), 4)

  return {
    vin: input,
    vout: timeNs >= preset.waveform.propagationDelayNs ? roundValue(input * amplitudeScale, 4) : 0,
  }
}

function sampleTransmissionLineSignals(
  preset: RfCircuitPreset,
  timeNs: number,
): Readonly<Record<string, number>> {
  const delayNs = calculateMetrics(preset).find((metric) => metric.label === "Delay")?.value ?? 1
  const reflection =
    calculateMetrics(preset).find((metric) => metric.label === "Reflection Magnitude")?.value ??
    0.333

  return {
    vin: 1,
    vload: timeNs >= delayNs ? roundValue(1 + reflection, 3) : 0,
    vrefl: timeNs >= delayNs * 2 ? reflection : 0,
  }
}

function sampleAmplifierSignals(
  preset: RfCircuitPreset,
  timeNs: number,
): Readonly<Record<string, number>> {
  const frequencyMHz = getComponentValue(preset, "fin")
  const gainLinear = 10 ** (getComponentValue(preset, "gain") / 20)
  const radians = ((2 * Math.PI * frequencyMHz) / 1000) * timeNs
  const input = roundValue(0.2 * Math.sin(radians), 4)

  return {
    vin: input,
    vout: timeNs >= preset.waveform.propagationDelayNs ? roundValue(input * gainLinear, 4) : 0,
  }
}

function sampleMixerSignals(
  preset: RfCircuitPreset,
  timeNs: number,
): Readonly<Record<string, number>> {
  const rfFrequency = getComponentValue(preset, "rf")
  const loFrequency = getComponentValue(preset, "lo")
  const ifFrequency = Math.abs(rfFrequency - loFrequency)
  const rf = roundValue(Math.sin(((2 * Math.PI * rfFrequency) / 1000) * timeNs), 4)
  const lo = roundValue(Math.sin(((2 * Math.PI * loFrequency) / 1000) * timeNs), 4)
  const ifAmplitude = 10 ** (-getComponentValue(preset, "loss") / 20)

  return {
    rf,
    lo,
    if:
      timeNs >= preset.waveform.propagationDelayNs
        ? roundValue(ifAmplitude * Math.cos(((2 * Math.PI * ifFrequency) / 1000) * timeNs), 4)
        : 0,
  }
}

function sampleModulationSignals(
  preset: RfCircuitPreset,
  timeNs: number,
): Readonly<Record<string, number>> {
  const carrierFrequency = getComponentValue(preset, "carrier")
  const toneFrequency = getComponentValue(preset, "tone")
  const modulationDepth = getComponentValue(preset, "depth") / 100
  const envelope = roundValue(
    1 + modulationDepth * Math.cos(((2 * Math.PI * toneFrequency) / 1000) * timeNs),
    4,
  )

  return {
    envelope,
    rf: roundValue(envelope * Math.cos(((2 * Math.PI * carrierFrequency) / 1000) * timeNs), 4),
  }
}

function sampleAntennaSignals(
  preset: RfCircuitPreset,
  timeNs: number,
): Readonly<Record<string, number>> {
  const efficiency = getComponentValue(preset, "eff") / 100
  const swr = getComponentValue(preset, "swr")
  const reflection = roundValue((swr - 1) / (swr + 1))

  return {
    feed: 1,
    reflected: timeNs >= preset.waveform.propagationDelayNs ? reflection : 0,
    field:
      timeNs >= preset.waveform.propagationDelayNs ? roundValue((1 - reflection) * efficiency) : 0,
  }
}

function sampleSweepAtFrequency(
  preset: RfCircuitPreset,
  frequencyMHz: number,
): Readonly<Record<string, number>> {
  switch (preset.sweep.type) {
    case "return-loss-sweep": {
      const centerFrequency = getComponentValue(preset, "f0")
      const targetReturnLoss =
        calculateMetrics(preset).find((metric) => metric.label === "Return Loss")?.value ?? 20
      const normalizedOffset = (frequencyMHz - centerFrequency) / 180

      return {
        returnLossDb: roundValue(
          8 + (targetReturnLoss - 8) * Math.exp(-(normalizedOffset ** 2) / 2),
        ),
      }
    }
    case "filter-response": {
      const centerFrequency = getComponentValue(preset, "fc")
      const bandwidth = getComponentValue(preset, "bw")
      const insertionLoss = getComponentValue(preset, "il")
      const normalizedOffset = Math.abs(frequencyMHz - centerFrequency) / Math.max(bandwidth, 1)

      return {
        gainDb: roundValue(insertionLoss * -1 - 12 * Math.min(normalizedOffset, 1.5)),
      }
    }
    case "phase-delay": {
      const delayNs =
        calculateMetrics(preset).find((metric) => metric.label === "Delay")?.value ?? 1
      const reflection =
        calculateMetrics(preset).find((metric) => metric.label === "Reflection Magnitude")?.value ??
        0.333

      return {
        phaseDeg: roundValue((-360 * frequencyMHz * delayNs) / 1000, 3),
        returnLossDb: roundValue(-20 * Math.log10(Math.max(reflection, 0.0001)), 3),
      }
    }
    case "gain-response": {
      const centerFrequency = getComponentValue(preset, "fin")
      const gain = getComponentValue(preset, "gain")
      const normalizedOffset = Math.abs(frequencyMHz - centerFrequency) / 400

      return {
        gainDb: roundValue(gain - 3 * normalizedOffset),
      }
    }
    case "conversion-response": {
      const rfFrequency = getComponentValue(preset, "rf")
      const loss = getComponentValue(preset, "loss")
      const normalizedOffset = (frequencyMHz - rfFrequency) / 50

      return {
        conversionGainDb: roundValue(-loss - Math.abs(normalizedOffset) * 3),
      }
    }
    case "spectrum-response": {
      const carrier = getComponentValue(preset, "carrier")
      const tone = getComponentValue(preset, "tone")
      const modulationDepth = getComponentValue(preset, "depth") / 100
      const sidebandLevelDb = roundValue(20 * Math.log10(Math.max(modulationDepth / 2, 0.0001)), 3)

      if (Math.abs(frequencyMHz - carrier) < 0.001) {
        return { levelDb: 0 }
      }

      if (
        Math.abs(frequencyMHz - (carrier - tone)) < 0.001 ||
        Math.abs(frequencyMHz - (carrier + tone)) < 0.001
      ) {
        return { levelDb: sidebandLevelDb }
      }

      return { levelDb: -40 }
    }
    case "antenna-response": {
      const centerFrequency = getComponentValue(preset, "freq")
      const peakGain = getComponentValue(preset, "gain")
      const peakReturnLoss =
        calculateMetrics(preset).find((metric) => metric.label === "Return Loss")?.value ?? 10
      const normalizedOffset = (frequencyMHz - centerFrequency) / 120
      const shape = Math.exp(-(normalizedOffset ** 2) / 2)

      return {
        gainDbi: roundValue(1.4 + (peakGain - 1.4) * shape),
        returnLossDb: roundValue(7 + (peakReturnLoss - 7) * shape),
      }
    }
  }
}

function sanitizeComponentValue(kind: RfComponentKind, unit: RfUnit, value: number): number {
  switch (kind) {
    case "impedance":
    case "capacitance":
    case "inductance":
    case "frequency":
    case "bandwidth":
    case "length":
      return roundValue(Math.max(value, 0.001))
    case "velocity-factor":
    case "modulation-index":
    case "efficiency":
      if (unit === "ratio") {
        return roundValue(Math.max(value, 1))
      }

      return roundValue(clamp(value, 0, 100))
    default:
      return roundValue(value)
  }
}

function describeComponent(component: RfComponentSpec): string {
  return `${component.label} ${formatComponentValue(component.value, component.unit)}`
}

function formatComponentValue(value: number, unit: RfUnit): string {
  switch (unit) {
    case "ratio":
      return `${roundValue(value, 2).toFixed(2)}`
    case "%":
      return `${roundValue(value, 2).toFixed(2)} %`
    default:
      return `${roundValue(value, 2).toFixed(2)} ${unit}`
  }
}

function getComponentValue(preset: RfCircuitPreset, componentId: string): number {
  return preset.components.find((component) => component.id === componentId)?.value ?? 0
}

function roundValue(value: number, digits = 3): number {
  const multiplier = 10 ** digits
  return Math.round(value * multiplier) / multiplier
}

function clamp(value: number, min: number, max: number): number {
  return Math.min(Math.max(value, min), max)
}
