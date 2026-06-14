export type UsageFrequency = "daily" | "weekly"

export type RendererKind = "webgpu" | "canvas2d"

export interface RendererStatus {
  readonly preferred: RendererKind
  readonly active: RendererKind
  readonly available: readonly RendererKind[]
  readonly summary: string
}

export type SemiconductorAnalysisFocus = "device-curves" | "biasing" | "switching" | "gain-stages"

export type SemiconductorPrimitiveKind = "source" | "device" | "load" | "probe" | "label"

export interface SemiconductorScenePrimitive {
  readonly id: string
  readonly kind: SemiconductorPrimitiveKind
  readonly x: number
  readonly y: number
  readonly label?: string
  readonly componentId?: string
}

export type SemiconductorComponentKind =
  | "voltage"
  | "resistance"
  | "current"
  | "transconductance"
  | "capacitance"
  | "ratio"

export type SemiconductorUnit = "V" | "mV" | "mA" | "A" | "kOhm" | "Ohm" | "mS" | "uF" | "ratio"

export interface SemiconductorComponentSpec {
  readonly id: string
  readonly label: string
  readonly kind: SemiconductorComponentKind
  readonly value: number
  readonly unit: SemiconductorUnit
}

export interface SemiconductorMetric {
  readonly label: string
  readonly value: number
  readonly unit: string
}

export interface SemiconductorWaveformProfile {
  readonly type: "diode-curve" | "bjt-bias" | "mosfet-switch" | "common-emitter"
  readonly signalOrder: readonly string[]
  readonly sampleRateHz: number
}

export interface SemiconductorMicroelectronicsPreset {
  readonly id: string
  readonly title: string
  readonly summary: string
  readonly usageFrequency: UsageFrequency
  readonly analysisFocus: SemiconductorAnalysisFocus
  readonly components: readonly SemiconductorComponentSpec[]
  readonly scene: readonly SemiconductorScenePrimitive[]
  readonly learningGoals: readonly string[]
  readonly waveform: SemiconductorWaveformProfile
}

export interface SemiconductorWaveformSample {
  readonly timeMs: number
  readonly signals: Readonly<Record<string, number>>
}

const DEFAULT_WAVEFORM_DURATION_MS = 6_000

const roundTo = (value: number, digits = 3): number => {
  const rounded = Number(value.toFixed(digits))
  return Object.is(rounded, -0) ? 0 : rounded
}

const clamp = (value: number, min: number, max: number): number =>
  Math.min(max, Math.max(min, value))

const formatComponentValue = (component: SemiconductorComponentSpec): string => {
  const suffix = component.unit === "ratio" ? "" : ` ${component.unit}`
  const decimals = Math.abs(component.value) >= 10 ? 1 : 2
  return `${component.label} ${component.value.toFixed(decimals)}${suffix}`.trim()
}

const findComponentValue = (
  preset: SemiconductorMicroelectronicsPreset,
  componentId: string,
): number => preset.components.find((component) => component.id === componentId)?.value ?? 0

const buildDiodeParameters = (preset: SemiconductorMicroelectronicsPreset) => {
  const sourceVoltage = findComponentValue(preset, "sourceVoltage")
  const seriesResistance = Math.max(0.05, findComponentValue(preset, "seriesResistance"))
  const junctionDrop = findComponentValue(preset, "junctionDrop")
  const thermalSlope = Math.max(12, findComponentValue(preset, "thermalSlope"))
  const forwardCurrentMa = clamp((sourceVoltage - junctionDrop) / seriesResistance, 0, 80)
  const powerMw = sourceVoltage * forwardCurrentMa
  const dynamicResistance = thermalSlope / Math.max(forwardCurrentMa, 0.2)
  const voltageHeadroomMv = Math.max(0, (sourceVoltage - junctionDrop) * 1000)
  const conductionRatio = clamp(
    (forwardCurrentMa / Math.max(sourceVoltage / seriesResistance, 0.1)) * 100,
    0,
    100,
  )

  return {
    sourceVoltage,
    seriesResistance,
    junctionDrop,
    forwardCurrentMa,
    powerMw,
    dynamicResistance,
    voltageHeadroomMv,
    conductionRatio,
  }
}

const buildBjtParameters = (preset: SemiconductorMicroelectronicsPreset) => {
  const sourceVoltage = findComponentValue(preset, "sourceVoltage")
  const baseBias = findComponentValue(preset, "baseBias")
  const beta = Math.max(20, findComponentValue(preset, "beta"))
  const collectorResistance = Math.max(0.2, findComponentValue(preset, "collectorResistance"))
  const emitterResistance = Math.max(0.1, findComponentValue(preset, "emitterResistance"))
  const emitterVoltage = clamp(baseBias - 0.68, 0, sourceVoltage)
  const collectorCurrentMa = clamp((emitterVoltage / emitterResistance) * (1 - 1 / beta), 0, 30)
  const collectorVoltage = clamp(
    sourceVoltage - collectorCurrentMa * collectorResistance,
    0,
    sourceVoltage,
  )
  const stageGain = collectorResistance / emitterResistance
  const headroom = clamp((collectorVoltage / Math.max(sourceVoltage, 0.1)) * 100, 0, 100)

  return {
    sourceVoltage,
    baseBias,
    collectorResistance,
    emitterResistance,
    emitterVoltage,
    collectorCurrentMa,
    collectorVoltage,
    stageGain,
    headroom,
  }
}

const buildMosfetParameters = (preset: SemiconductorMicroelectronicsPreset) => {
  const busVoltage = findComponentValue(preset, "busVoltage")
  const gateDrive = findComponentValue(preset, "gateDrive")
  const threshold = findComponentValue(preset, "threshold")
  const loadCurrent = Math.max(0, findComponentValue(preset, "loadCurrent"))
  const rdsOn = Math.max(0.001, findComponentValue(preset, "rdsOn"))
  const gateMargin = Math.max(0, gateDrive - threshold)
  const drainDrop = loadCurrent * rdsOn
  const conductionLoss = loadCurrent * drainDrop
  const channelUtilization = clamp((gateMargin / Math.max(gateDrive, 0.1)) * 100, 0, 100)
  const efficiency = clamp(
    (1 - conductionLoss / Math.max(busVoltage * loadCurrent, 0.1)) * 100,
    0,
    100,
  )

  return {
    busVoltage,
    gateDrive,
    threshold,
    loadCurrent,
    rdsOn,
    gateMargin,
    drainDrop,
    conductionLoss,
    channelUtilization,
    efficiency,
  }
}

const buildAmplifierParameters = (preset: SemiconductorMicroelectronicsPreset) => {
  const sourceVoltage = findComponentValue(preset, "sourceVoltage")
  const inputAmplitude = findComponentValue(preset, "inputAmplitude")
  const transconductance = Math.max(1, findComponentValue(preset, "transconductance"))
  const collectorResistance = Math.max(0.1, findComponentValue(preset, "collectorResistance"))
  const quiescentCurrent = Math.max(0.1, findComponentValue(preset, "quiescentCurrent"))
  const couplingCap = Math.max(0.05, findComponentValue(preset, "couplingCap"))
  const gainMagnitude = transconductance * collectorResistance
  const outputSwing = inputAmplitude * gainMagnitude
  const collectorBias = clamp(
    sourceVoltage - quiescentCurrent * collectorResistance,
    0,
    sourceVoltage,
  )
  const bandwidthKhz = clamp(180 / (collectorResistance * couplingCap), 8, 240)
  const linearity = clamp(
    (collectorBias / Math.max(sourceVoltage, 0.1)) * 100 - outputSwing * 4,
    0,
    100,
  )

  return {
    sourceVoltage,
    inputAmplitude,
    transconductance,
    collectorResistance,
    quiescentCurrent,
    gainMagnitude,
    outputSwing,
    collectorBias,
    bandwidthKhz,
    linearity,
  }
}

export const SEMICONDUCTOR_MICROELECTRONICS_PRESETS: readonly SemiconductorMicroelectronicsPreset[] =
  [
    {
      id: "silicon-diode-forward-bias",
      title: "Silicon Diode Forward Bias",
      summary:
        "Inspect how a junction knee and series resistance shape a simple diode conduction curve.",
      usageFrequency: "daily",
      analysisFocus: "device-curves",
      components: [
        { id: "sourceVoltage", label: "Source", kind: "voltage", value: 0.92, unit: "V" },
        {
          id: "seriesResistance",
          label: "Series resistor",
          kind: "resistance",
          value: 0.33,
          unit: "kOhm",
        },
        { id: "junctionDrop", label: "Junction knee", kind: "voltage", value: 0.62, unit: "V" },
        { id: "thermalSlope", label: "Thermal slope", kind: "voltage", value: 26, unit: "mV" },
      ],
      scene: [
        {
          id: "source",
          kind: "source",
          x: 28,
          y: 92,
          label: "Source bias 0.92 V",
          componentId: "sourceVoltage",
        },
        {
          id: "load",
          kind: "load",
          x: 178,
          y: 92,
          label: "Series resistor 0.33 kOhm",
          componentId: "seriesResistance",
        },
        {
          id: "device",
          kind: "device",
          x: 338,
          y: 92,
          label: "Junction knee 0.62 V",
          componentId: "junctionDrop",
        },
        {
          id: "probe",
          kind: "probe",
          x: 492,
          y: 92,
          label: "Thermal slope 26.0 mV",
          componentId: "thermalSlope",
        },
        {
          id: "label",
          kind: "label",
          x: 24,
          y: 28,
          label:
            "A diode stays near its knee until source headroom and series resistance allow current to rise.",
        },
      ],
      learningGoals: [
        "Correlate source voltage headroom with the onset of forward conduction.",
        "See how series resistance trades higher current for lower junction stress.",
        "Use the curve viewer to compare current, power, and conduction ratio at each checkpoint.",
      ],
      waveform: {
        type: "diode-curve",
        signalOrder: ["voltage", "current", "power", "conduction"],
        sampleRateHz: 18,
      },
    },
    {
      id: "bjt-bias-network",
      title: "BJT Bias Network",
      summary:
        "Bias a common-emitter stage and inspect emitter lift, collector current, and headroom.",
      usageFrequency: "daily",
      analysisFocus: "biasing",
      components: [
        { id: "sourceVoltage", label: "Vcc", kind: "voltage", value: 12, unit: "V" },
        { id: "baseBias", label: "Base bias", kind: "voltage", value: 2.1, unit: "V" },
        { id: "beta", label: "Beta", kind: "ratio", value: 120, unit: "ratio" },
        {
          id: "collectorResistance",
          label: "Collector resistor",
          kind: "resistance",
          value: 2.2,
          unit: "kOhm",
        },
        {
          id: "emitterResistance",
          label: "Emitter resistor",
          kind: "resistance",
          value: 0.82,
          unit: "kOhm",
        },
      ],
      scene: [
        {
          id: "source",
          kind: "source",
          x: 28,
          y: 92,
          label: "Supply 12.0 V",
          componentId: "sourceVoltage",
        },
        {
          id: "probe-base",
          kind: "probe",
          x: 178,
          y: 92,
          label: "Base bias 2.10 V",
          componentId: "baseBias",
        },
        { id: "device", kind: "device", x: 338, y: 92, label: "Beta 120.0", componentId: "beta" },
        {
          id: "load",
          kind: "load",
          x: 492,
          y: 92,
          label: "Collector resistor 2.20 kOhm",
          componentId: "collectorResistance",
        },
        {
          id: "label",
          kind: "label",
          x: 24,
          y: 28,
          label:
            "Bias networks hold a transistor in its linear region only when collector headroom stays available.",
        },
      ],
      learningGoals: [
        "Observe how base-bias changes move the emitter operating point.",
        "Compare collector voltage against resistor sizing to detect saturation risk.",
        "Use the gain proxy to see how emitter degeneration stabilizes the stage.",
      ],
      waveform: {
        type: "bjt-bias",
        signalOrder: ["base", "emitter", "collector", "collectorCurrent"],
        sampleRateHz: 20,
      },
    },
    {
      id: "mosfet-gate-drive-cell",
      title: "MOSFET Gate-Drive Cell",
      summary: "Track how gate-drive margin determines channel utilization and switching loss.",
      usageFrequency: "weekly",
      analysisFocus: "switching",
      components: [
        { id: "busVoltage", label: "Bus voltage", kind: "voltage", value: 24, unit: "V" },
        { id: "gateDrive", label: "Gate drive", kind: "voltage", value: 9, unit: "V" },
        { id: "threshold", label: "Threshold", kind: "voltage", value: 3.1, unit: "V" },
        { id: "loadCurrent", label: "Load current", kind: "current", value: 4.2, unit: "A" },
        { id: "rdsOn", label: "Rds(on)", kind: "resistance", value: 0.045, unit: "Ohm" },
      ],
      scene: [
        {
          id: "source",
          kind: "source",
          x: 28,
          y: 92,
          label: "Drain supply 24.0 V",
          componentId: "busVoltage",
        },
        {
          id: "probe-gate",
          kind: "probe",
          x: 178,
          y: 92,
          label: "Gate drive 9.00 V",
          componentId: "gateDrive",
        },
        {
          id: "device",
          kind: "device",
          x: 338,
          y: 92,
          label: "Threshold 3.10 V",
          componentId: "threshold",
        },
        {
          id: "load",
          kind: "load",
          x: 492,
          y: 92,
          label: "Rds(on) 0.04 Ohm",
          componentId: "rdsOn",
        },
        {
          id: "label",
          kind: "label",
          x: 24,
          y: 28,
          label:
            "Gate margin, load current, and on-resistance together set the conduction-loss floor.",
        },
      ],
      learningGoals: [
        "Watch channel utilization improve as gate overdrive rises above threshold.",
        "Compare conduction loss against bus power to estimate switching efficiency.",
        "Use the load-current lane to see how gate-drive headroom changes transient settling.",
      ],
      waveform: {
        type: "mosfet-switch",
        signalOrder: ["gate", "drainCurrent", "loss", "margin"],
        sampleRateHz: 22,
      },
    },
    {
      id: "common-emitter-amplifier",
      title: "Common-Emitter Amplifier",
      summary:
        "Inspect small-signal gain, collector bias, and output swing in a microelectronics gain stage.",
      usageFrequency: "weekly",
      analysisFocus: "gain-stages",
      components: [
        { id: "sourceVoltage", label: "Vcc", kind: "voltage", value: 9, unit: "V" },
        { id: "inputAmplitude", label: "Input amplitude", kind: "voltage", value: 0.09, unit: "V" },
        { id: "transconductance", label: "gm", kind: "transconductance", value: 36, unit: "mS" },
        {
          id: "collectorResistance",
          label: "Collector resistor",
          kind: "resistance",
          value: 3.3,
          unit: "kOhm",
        },
        {
          id: "quiescentCurrent",
          label: "Quiescent current",
          kind: "current",
          value: 1.5,
          unit: "mA",
        },
        { id: "couplingCap", label: "Coupling cap", kind: "capacitance", value: 0.68, unit: "uF" },
      ],
      scene: [
        {
          id: "source",
          kind: "source",
          x: 28,
          y: 92,
          label: "Supply 9.0 V",
          componentId: "sourceVoltage",
        },
        {
          id: "probe-input",
          kind: "probe",
          x: 178,
          y: 92,
          label: "Input amplitude 0.09 V",
          componentId: "inputAmplitude",
        },
        {
          id: "device",
          kind: "device",
          x: 338,
          y: 92,
          label: "gm 36.0 mS",
          componentId: "transconductance",
        },
        {
          id: "load",
          kind: "load",
          x: 492,
          y: 92,
          label: "Collector resistor 3.30 kOhm",
          componentId: "collectorResistance",
        },
        {
          id: "label",
          kind: "label",
          x: 24,
          y: 28,
          label:
            "A gain stage needs both transconductance and collector headroom to deliver usable swing.",
        },
      ],
      learningGoals: [
        "Compare transconductance and collector resistance to estimate gain magnitude.",
        "Use collector bias and quiescent current to judge available swing.",
        "Inspect how coupling capacitance shifts the bandwidth proxy without changing bias.",
      ],
      waveform: {
        type: "common-emitter",
        signalOrder: ["input", "output", "collector", "gain"],
        sampleRateHz: 30,
      },
    },
  ]

export const calculateMetrics = (
  preset: SemiconductorMicroelectronicsPreset,
): readonly SemiconductorMetric[] => {
  switch (preset.waveform.type) {
    case "diode-curve": {
      const diode = buildDiodeParameters(preset)
      return [
        { label: "Forward Current", value: roundTo(diode.forwardCurrentMa), unit: "mA" },
        { label: "Junction Power", value: roundTo(diode.powerMw), unit: "mW" },
        { label: "Dynamic Resistance", value: roundTo(diode.dynamicResistance), unit: "Ohm" },
        { label: "Conduction Ratio", value: roundTo(diode.conductionRatio), unit: "%" },
        { label: "Voltage Headroom", value: roundTo(diode.voltageHeadroomMv), unit: "mV" },
      ]
    }
    case "bjt-bias": {
      const bjt = buildBjtParameters(preset)
      return [
        { label: "Emitter Bias", value: roundTo(bjt.emitterVoltage), unit: "V" },
        { label: "Collector Current", value: roundTo(bjt.collectorCurrentMa), unit: "mA" },
        { label: "Collector Voltage", value: roundTo(bjt.collectorVoltage), unit: "V" },
        { label: "Stage Gain", value: roundTo(bjt.stageGain), unit: "V/V" },
        { label: "Headroom", value: roundTo(bjt.headroom), unit: "%" },
      ]
    }
    case "mosfet-switch": {
      const mosfet = buildMosfetParameters(preset)
      return [
        { label: "Gate Margin", value: roundTo(mosfet.gateMargin), unit: "V" },
        { label: "Drain Drop", value: roundTo(mosfet.drainDrop), unit: "V" },
        { label: "Conduction Loss", value: roundTo(mosfet.conductionLoss), unit: "W" },
        { label: "Channel Utilization", value: roundTo(mosfet.channelUtilization), unit: "%" },
        { label: "Efficiency", value: roundTo(mosfet.efficiency), unit: "%" },
      ]
    }
    case "common-emitter": {
      const amplifier = buildAmplifierParameters(preset)
      return [
        { label: "Gain Magnitude", value: roundTo(amplifier.gainMagnitude), unit: "V/V" },
        { label: "Output Swing", value: roundTo(amplifier.outputSwing), unit: "V" },
        { label: "Collector Bias", value: roundTo(amplifier.collectorBias), unit: "V" },
        { label: "Bandwidth Proxy", value: roundTo(amplifier.bandwidthKhz), unit: "kHz" },
        { label: "Linearity", value: roundTo(amplifier.linearity), unit: "%" },
      ]
    }
  }
}

export const generateWaveformSamples = (
  preset: SemiconductorMicroelectronicsPreset,
  durationMs = DEFAULT_WAVEFORM_DURATION_MS,
  sampleCount = 9,
): readonly SemiconductorWaveformSample[] => {
  const boundedSampleCount = Math.max(2, sampleCount)

  return Array.from({ length: boundedSampleCount }, (_, index): SemiconductorWaveformSample => {
    const phase = boundedSampleCount === 1 ? 1 : index / (boundedSampleCount - 1)
    const timeMs = roundTo(durationMs * phase)

    switch (preset.waveform.type) {
      case "diode-curve": {
        const diode = buildDiodeParameters(preset)
        const voltage = roundTo(diode.sourceVoltage * phase)
        const current = roundTo(
          clamp((voltage - diode.junctionDrop) / diode.seriesResistance, 0, 80),
        )
        const power = roundTo(voltage * current)
        const conduction = roundTo(
          clamp((current / Math.max(diode.forwardCurrentMa, 0.1)) * 100, 0, 100),
        )
        const signals: Record<string, number> = {
          voltage,
          current,
          power,
          conduction,
        }

        return {
          timeMs,
          signals,
        }
      }
      case "bjt-bias": {
        const bjt = buildBjtParameters(preset)
        const base = roundTo(bjt.baseBias * (0.78 + 0.22 * Math.sin(Math.PI * phase)))
        const emitter = roundTo(clamp(base - 0.68, 0, bjt.sourceVoltage))
        const collectorCurrent = roundTo(
          clamp((emitter / Math.max(bjt.emitterResistance, 0.1)) * (0.94 + phase * 0.06), 0, 30),
        )
        const collector = roundTo(
          clamp(
            bjt.sourceVoltage - collectorCurrent * bjt.collectorResistance,
            0,
            bjt.sourceVoltage,
          ),
        )
        const signals: Record<string, number> = {
          base,
          emitter,
          collector,
          collectorCurrent,
        }

        return {
          timeMs,
          signals,
        }
      }
      case "mosfet-switch": {
        const mosfet = buildMosfetParameters(preset)
        const gate = roundTo(mosfet.gateDrive * Math.min(1, phase * 1.25))
        const margin = roundTo(Math.max(0, gate - mosfet.threshold))
        const drainCurrent = roundTo(
          clamp(
            mosfet.loadCurrent * (1 - Math.exp(-(margin + phase) / 2.2)),
            0,
            mosfet.loadCurrent,
          ),
        )
        const loss = roundTo(drainCurrent * drainCurrent * mosfet.rdsOn)
        const signals: Record<string, number> = {
          gate,
          drainCurrent,
          loss,
          margin,
        }

        return {
          timeMs,
          signals,
        }
      }
      case "common-emitter": {
        const amplifier = buildAmplifierParameters(preset)
        const input = roundTo(amplifier.inputAmplitude * Math.sin(phase * Math.PI * 2))
        const unclampedOutput = input * amplifier.gainMagnitude
        const output = roundTo(
          clamp(unclampedOutput, -amplifier.sourceVoltage * 0.45, amplifier.sourceVoltage * 0.45),
        )
        const collector = roundTo(
          clamp(amplifier.collectorBias - output, 0, amplifier.sourceVoltage),
        )
        const gain = roundTo(amplifier.gainMagnitude)
        const signals: Record<string, number> = {
          input,
          output,
          collector,
          gain,
        }

        return {
          timeMs,
          signals,
        }
      }
    }
  })
}

export const buildWorkingCircuit = (
  preset: SemiconductorMicroelectronicsPreset,
  overrides: Readonly<Record<string, number>>,
): SemiconductorMicroelectronicsPreset => {
  const components = preset.components.map((component) => ({
    ...component,
    value: overrides[component.id] ?? component.value,
  }))
  const componentById = new Map(components.map((component) => [component.id, component]))

  const scene = preset.scene.map((primitive) => {
    if (!primitive.componentId) {
      return primitive
    }

    const component = componentById.get(primitive.componentId)
    if (!component) {
      return primitive
    }

    return {
      ...primitive,
      label: formatComponentValue(component),
    }
  })

  return {
    ...preset,
    components,
    scene,
  }
}
