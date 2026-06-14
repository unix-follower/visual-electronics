export type UsageFrequency = "daily" | "weekly"

export type RendererKind = "webgpu" | "canvas2d"

export interface RendererStatus {
  readonly preferred: RendererKind
  readonly active: RendererKind
  readonly available: readonly RendererKind[]
  readonly summary: string
}

export type OptoelectronicsAnalysisFocus = "emitters" | "sensing" | "laser-drive" | "optical-links"

export type OptoelectronicsPrimitiveKind =
  | "source"
  | "driver"
  | "emitter"
  | "sensor"
  | "link"
  | "probe"
  | "label"

export interface OptoelectronicsScenePrimitive {
  readonly id: string
  readonly kind: OptoelectronicsPrimitiveKind
  readonly x: number
  readonly y: number
  readonly label?: string
  readonly componentId?: string
}

export type OptoelectronicsComponentKind =
  | "voltage"
  | "current"
  | "resistance"
  | "responsivity"
  | "efficiency"
  | "power"
  | "attenuation"
  | "ratio"

export type OptoelectronicsUnit =
  | "V"
  | "mA"
  | "A"
  | "Ohm"
  | "kOhm"
  | "A/W"
  | "%"
  | "mW"
  | "dB"
  | "ratio"

export interface OptoelectronicsComponentSpec {
  readonly id: string
  readonly label: string
  readonly kind: OptoelectronicsComponentKind
  readonly value: number
  readonly unit: OptoelectronicsUnit
}

export interface OptoelectronicsMetric {
  readonly label: string
  readonly value: number
  readonly unit: string
}

export interface OptoelectronicsWaveformProfile {
  readonly type: "led-output" | "photodiode-sense" | "laser-driver" | "optical-link"
  readonly signalOrder: readonly string[]
  readonly sampleRateHz: number
}

export interface OptoelectronicsPhotonicsPreset {
  readonly id: string
  readonly title: string
  readonly summary: string
  readonly usageFrequency: UsageFrequency
  readonly analysisFocus: OptoelectronicsAnalysisFocus
  readonly components: readonly OptoelectronicsComponentSpec[]
  readonly scene: readonly OptoelectronicsScenePrimitive[]
  readonly learningGoals: readonly string[]
  readonly waveform: OptoelectronicsWaveformProfile
}

export interface OptoelectronicsWaveformSample {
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

const formatComponentValue = (component: OptoelectronicsComponentSpec): string => {
  const suffix = component.unit === "ratio" ? "" : ` ${component.unit}`
  const decimals = Math.abs(component.value) >= 10 ? 1 : 2
  return `${component.label} ${component.value.toFixed(decimals)}${suffix}`.trim()
}

const findComponentValue = (preset: OptoelectronicsPhotonicsPreset, componentId: string): number =>
  preset.components.find((component) => component.id === componentId)?.value ?? 0

const buildLedParameters = (preset: OptoelectronicsPhotonicsPreset) => {
  const sourceVoltage = findComponentValue(preset, "sourceVoltage")
  const driveCurrent = Math.max(0, findComponentValue(preset, "driveCurrent"))
  const luminousEfficiency = clamp(findComponentValue(preset, "luminousEfficiency"), 5, 95)
  const junctionDrop = findComponentValue(preset, "junctionDrop")
  const opticalPowerMw = driveCurrent * luminousEfficiency * 0.12
  const electricalPowerMw = sourceVoltage * driveCurrent
  const wallPlugEfficiency = clamp(
    (opticalPowerMw / Math.max(electricalPowerMw, 0.1)) * 100,
    0,
    100,
  )
  const thermalLoadMw = Math.max(0, electricalPowerMw - opticalPowerMw)
  const headroom = Math.max(0, sourceVoltage - junctionDrop)

  return {
    sourceVoltage,
    driveCurrent,
    luminousEfficiency,
    junctionDrop,
    opticalPowerMw,
    electricalPowerMw,
    wallPlugEfficiency,
    thermalLoadMw,
    headroom,
  }
}

const buildPhotodiodeParameters = (preset: OptoelectronicsPhotonicsPreset) => {
  const reverseBias = findComponentValue(preset, "reverseBias")
  const opticalPowerMw = Math.max(0, findComponentValue(preset, "opticalPowerMw"))
  const responsivity = Math.max(0.1, findComponentValue(preset, "responsivity"))
  const transimpedance = Math.max(0.1, findComponentValue(preset, "transimpedance"))
  const darkCurrent = Math.max(0, findComponentValue(preset, "darkCurrent"))
  const photoCurrentMa = opticalPowerMw * responsivity + darkCurrent
  const outputVoltage = photoCurrentMa * transimpedance
  const noiseMargin = clamp(reverseBias * 14 - darkCurrent * 120 - outputVoltage * 2.5, 0, 100)
  const sensingGain = responsivity * transimpedance

  return {
    reverseBias,
    opticalPowerMw,
    responsivity,
    transimpedance,
    darkCurrent,
    photoCurrentMa,
    outputVoltage,
    noiseMargin,
    sensingGain,
  }
}

const buildLaserDriverParameters = (preset: OptoelectronicsPhotonicsPreset) => {
  const supplyVoltage = findComponentValue(preset, "supplyVoltage")
  const biasCurrent = Math.max(0, findComponentValue(preset, "biasCurrent"))
  const thresholdCurrent = Math.max(0.1, findComponentValue(preset, "thresholdCurrent"))
  const slopeEfficiency = Math.max(0.1, findComponentValue(preset, "slopeEfficiency"))
  const modulationDepth = clamp(findComponentValue(preset, "modulationDepth"), 5, 95)
  const marginCurrent = Math.max(0, biasCurrent - thresholdCurrent)
  const opticalOutputMw = marginCurrent * slopeEfficiency
  const driverStress = clamp((biasCurrent / Math.max(thresholdCurrent, 0.1)) * 100, 0, 220)
  const modulationSwingMa = biasCurrent * (modulationDepth / 100) * 0.5
  const complianceHeadroom = clamp(supplyVoltage - 1.8 - biasCurrent * 0.06, 0, supplyVoltage)

  return {
    supplyVoltage,
    biasCurrent,
    thresholdCurrent,
    slopeEfficiency,
    modulationDepth,
    marginCurrent,
    opticalOutputMw,
    driverStress,
    modulationSwingMa,
    complianceHeadroom,
  }
}

const buildOpticalLinkParameters = (preset: OptoelectronicsPhotonicsPreset) => {
  const launchPowerMw = Math.max(0.1, findComponentValue(preset, "launchPowerMw"))
  const fiberLengthKm = Math.max(0.1, findComponentValue(preset, "fiberLengthKm"))
  const attenuationDbPerKm = Math.max(0.01, findComponentValue(preset, "attenuationDbPerKm"))
  const receiverSensitivity = Math.max(0.01, findComponentValue(preset, "receiverSensitivity"))
  const extinctionRatio = Math.max(1, findComponentValue(preset, "extinctionRatio"))
  const pathLossDb = fiberLengthKm * attenuationDbPerKm
  const receivedPowerMw = launchPowerMw / Math.pow(10, pathLossDb / 10)
  const linkMarginDb = 10 * Math.log10(Math.max(receivedPowerMw / receiverSensitivity, 0.01))
  const eyeOpening = clamp(extinctionRatio * 9 - pathLossDb * 1.8, 0, 100)
  const deliveryRatio = clamp((receivedPowerMw / launchPowerMw) * 100, 0, 100)

  return {
    launchPowerMw,
    fiberLengthKm,
    attenuationDbPerKm,
    receiverSensitivity,
    extinctionRatio,
    pathLossDb,
    receivedPowerMw,
    linkMarginDb,
    eyeOpening,
    deliveryRatio,
  }
}

export const OPTOELECTRONICS_PHOTONICS_PRESETS: readonly OptoelectronicsPhotonicsPreset[] = [
  {
    id: "led-forward-efficiency",
    title: "LED Forward Efficiency",
    summary:
      "Compare electrical drive conditions against optical output and thermal load in a visible LED emitter.",
    usageFrequency: "daily",
    analysisFocus: "emitters",
    components: [
      { id: "sourceVoltage", label: "Source", kind: "voltage", value: 3.3, unit: "V" },
      { id: "driveCurrent", label: "Drive current", kind: "current", value: 18, unit: "mA" },
      {
        id: "luminousEfficiency",
        label: "Luminous efficiency",
        kind: "efficiency",
        value: 42,
        unit: "%",
      },
      { id: "junctionDrop", label: "Junction drop", kind: "voltage", value: 2.1, unit: "V" },
    ],
    scene: [
      {
        id: "source",
        kind: "source",
        x: 28,
        y: 92,
        label: "Source 3.30 V",
        componentId: "sourceVoltage",
      },
      {
        id: "driver",
        kind: "driver",
        x: 178,
        y: 92,
        label: "Drive current 18.0 mA",
        componentId: "driveCurrent",
      },
      {
        id: "emitter",
        kind: "emitter",
        x: 338,
        y: 92,
        label: "Luminous efficiency 42.0 %",
        componentId: "luminousEfficiency",
      },
      {
        id: "probe",
        kind: "probe",
        x: 492,
        y: 92,
        label: "Junction drop 2.10 V",
        componentId: "junctionDrop",
      },
      {
        id: "label",
        kind: "label",
        x: 24,
        y: 28,
        label:
          "Emitter efficiency improves useful optical power only when electrical overhead stays under control.",
      },
    ],
    learningGoals: [
      "Correlate LED drive current with optical output and wasted heat.",
      "Use junction headroom to identify when emitter bias starts to waste power.",
      "Compare output, thermal load, and wall-plug efficiency on the same waveform view.",
    ],
    waveform: {
      type: "led-output",
      signalOrder: ["current", "opticalPower", "thermalLoad", "efficiency"],
      sampleRateHz: 18,
    },
  },
  {
    id: "photodiode-tia-sensing",
    title: "Photodiode TIA Sensing",
    summary:
      "Inspect how responsivity and transimpedance convert incident light into a measurable output voltage.",
    usageFrequency: "daily",
    analysisFocus: "sensing",
    components: [
      { id: "reverseBias", label: "Reverse bias", kind: "voltage", value: 5, unit: "V" },
      { id: "opticalPowerMw", label: "Optical power", kind: "power", value: 1.6, unit: "mW" },
      { id: "responsivity", label: "Responsivity", kind: "responsivity", value: 0.58, unit: "A/W" },
      { id: "transimpedance", label: "TIA gain", kind: "resistance", value: 3.9, unit: "kOhm" },
      { id: "darkCurrent", label: "Dark current", kind: "current", value: 0.03, unit: "mA" },
    ],
    scene: [
      {
        id: "source",
        kind: "source",
        x: 28,
        y: 92,
        label: "Reverse bias 5.00 V",
        componentId: "reverseBias",
      },
      {
        id: "link",
        kind: "link",
        x: 178,
        y: 92,
        label: "Optical power 1.60 mW",
        componentId: "opticalPowerMw",
      },
      {
        id: "sensor",
        kind: "sensor",
        x: 338,
        y: 92,
        label: "Responsivity 0.58 A/W",
        componentId: "responsivity",
      },
      {
        id: "driver",
        kind: "driver",
        x: 492,
        y: 92,
        label: "TIA gain 3.90 kOhm",
        componentId: "transimpedance",
      },
      {
        id: "label",
        kind: "label",
        x: 24,
        y: 28,
        label:
          "A photodiode chain must balance gain, optical power, and dark current to preserve margin.",
      },
    ],
    learningGoals: [
      "See how optical power and responsivity set photocurrent before the TIA stage.",
      "Compare output voltage against reverse-bias margin to judge sensing headroom.",
      "Use the waveform checkpoints to inspect the balance between signal and dark current.",
    ],
    waveform: {
      type: "photodiode-sense",
      signalOrder: ["opticalPower", "photoCurrent", "outputVoltage", "noiseMargin"],
      sampleRateHz: 20,
    },
  },
  {
    id: "laser-diode-driver-margin",
    title: "Laser Diode Driver Margin",
    summary:
      "Track laser-bias margin, optical output, and modulation swing around threshold current.",
    usageFrequency: "weekly",
    analysisFocus: "laser-drive",
    components: [
      { id: "supplyVoltage", label: "Supply", kind: "voltage", value: 5, unit: "V" },
      { id: "biasCurrent", label: "Bias current", kind: "current", value: 32, unit: "mA" },
      {
        id: "thresholdCurrent",
        label: "Threshold current",
        kind: "current",
        value: 18,
        unit: "mA",
      },
      {
        id: "slopeEfficiency",
        label: "Slope efficiency",
        kind: "ratio",
        value: 0.72,
        unit: "ratio",
      },
      { id: "modulationDepth", label: "Modulation depth", kind: "ratio", value: 46, unit: "%" },
    ],
    scene: [
      {
        id: "source",
        kind: "source",
        x: 28,
        y: 92,
        label: "Supply 5.00 V",
        componentId: "supplyVoltage",
      },
      {
        id: "driver",
        kind: "driver",
        x: 178,
        y: 92,
        label: "Bias current 32.0 mA",
        componentId: "biasCurrent",
      },
      {
        id: "emitter",
        kind: "emitter",
        x: 338,
        y: 92,
        label: "Threshold current 18.0 mA",
        componentId: "thresholdCurrent",
      },
      {
        id: "probe",
        kind: "probe",
        x: 492,
        y: 92,
        label: "Modulation depth 46.0 %",
        componentId: "modulationDepth",
      },
      {
        id: "label",
        kind: "label",
        x: 24,
        y: 28,
        label:
          "Laser drivers need current margin above threshold without losing compliance headroom.",
      },
    ],
    learningGoals: [
      "Compare threshold margin against optical output to spot under-biased operation.",
      "Use modulation depth to estimate the available current swing for transmission.",
      "Watch compliance headroom collapse as bias current rises toward driver limits.",
    ],
    waveform: {
      type: "laser-driver",
      signalOrder: ["biasCurrent", "opticalOutput", "modulationSwing", "compliance"],
      sampleRateHz: 24,
    },
  },
  {
    id: "optical-link-attenuation",
    title: "Optical Link Attenuation",
    summary:
      "Estimate received power, link margin, and eye opening across a simple attenuating optical channel.",
    usageFrequency: "weekly",
    analysisFocus: "optical-links",
    components: [
      { id: "launchPowerMw", label: "Launch power", kind: "power", value: 2.4, unit: "mW" },
      { id: "fiberLengthKm", label: "Fiber length", kind: "ratio", value: 12, unit: "ratio" },
      {
        id: "attenuationDbPerKm",
        label: "Attenuation",
        kind: "attenuation",
        value: 0.24,
        unit: "dB",
      },
      {
        id: "receiverSensitivity",
        label: "Receiver sensitivity",
        kind: "power",
        value: 0.22,
        unit: "mW",
      },
      {
        id: "extinctionRatio",
        label: "Extinction ratio",
        kind: "ratio",
        value: 7.2,
        unit: "ratio",
      },
    ],
    scene: [
      {
        id: "source",
        kind: "source",
        x: 28,
        y: 92,
        label: "Launch power 2.40 mW",
        componentId: "launchPowerMw",
      },
      {
        id: "link",
        kind: "link",
        x: 178,
        y: 92,
        label: "Fiber length 12.0",
        componentId: "fiberLengthKm",
      },
      {
        id: "probe-loss",
        kind: "probe",
        x: 338,
        y: 92,
        label: "Attenuation 0.24 dB",
        componentId: "attenuationDbPerKm",
      },
      {
        id: "sensor",
        kind: "sensor",
        x: 492,
        y: 92,
        label: "Receiver sensitivity 0.22 mW",
        componentId: "receiverSensitivity",
      },
      {
        id: "label",
        kind: "label",
        x: 24,
        y: 28,
        label:
          "Optical link budgets trade launch power and receiver sensitivity against accumulated path loss.",
      },
    ],
    learningGoals: [
      "Correlate path loss with received power and link margin.",
      "Use extinction ratio to estimate eye opening after attenuation.",
      "Compare delivery ratio and margin to decide whether the link stays comfortably above receiver sensitivity.",
    ],
    waveform: {
      type: "optical-link",
      signalOrder: ["launchPower", "receivedPower", "linkMargin", "eyeOpening"],
      sampleRateHz: 16,
    },
  },
]

export const calculateMetrics = (
  preset: OptoelectronicsPhotonicsPreset,
): readonly OptoelectronicsMetric[] => {
  switch (preset.waveform.type) {
    case "led-output": {
      const led = buildLedParameters(preset)
      return [
        { label: "Optical Output", value: roundTo(led.opticalPowerMw), unit: "mW" },
        { label: "Electrical Power", value: roundTo(led.electricalPowerMw), unit: "mW" },
        { label: "Wall-Plug Efficiency", value: roundTo(led.wallPlugEfficiency), unit: "%" },
        { label: "Thermal Load", value: roundTo(led.thermalLoadMw), unit: "mW" },
        { label: "Headroom", value: roundTo(led.headroom), unit: "V" },
      ]
    }
    case "photodiode-sense": {
      const photodiode = buildPhotodiodeParameters(preset)
      return [
        { label: "Photo Current", value: roundTo(photodiode.photoCurrentMa), unit: "mA" },
        { label: "Output Voltage", value: roundTo(photodiode.outputVoltage), unit: "V" },
        { label: "Noise Margin", value: roundTo(photodiode.noiseMargin), unit: "%" },
        { label: "Sensing Gain", value: roundTo(photodiode.sensingGain), unit: "V/W" },
        { label: "Dark Current", value: roundTo(photodiode.darkCurrent), unit: "mA" },
      ]
    }
    case "laser-driver": {
      const laser = buildLaserDriverParameters(preset)
      return [
        { label: "Margin Current", value: roundTo(laser.marginCurrent), unit: "mA" },
        { label: "Optical Output", value: roundTo(laser.opticalOutputMw), unit: "mW" },
        { label: "Driver Stress", value: roundTo(laser.driverStress), unit: "%" },
        { label: "Modulation Swing", value: roundTo(laser.modulationSwingMa), unit: "mA" },
        { label: "Compliance Headroom", value: roundTo(laser.complianceHeadroom), unit: "V" },
      ]
    }
    case "optical-link": {
      const link = buildOpticalLinkParameters(preset)
      return [
        { label: "Path Loss", value: roundTo(link.pathLossDb), unit: "dB" },
        { label: "Received Power", value: roundTo(link.receivedPowerMw), unit: "mW" },
        { label: "Link Margin", value: roundTo(link.linkMarginDb), unit: "dB" },
        { label: "Eye Opening", value: roundTo(link.eyeOpening), unit: "%" },
        { label: "Delivery Ratio", value: roundTo(link.deliveryRatio), unit: "%" },
      ]
    }
  }
}

export const generateWaveformSamples = (
  preset: OptoelectronicsPhotonicsPreset,
  durationMs = DEFAULT_WAVEFORM_DURATION_MS,
  sampleCount = 9,
): readonly OptoelectronicsWaveformSample[] => {
  const boundedSampleCount = Math.max(2, sampleCount)

  return Array.from({ length: boundedSampleCount }, (_, index): OptoelectronicsWaveformSample => {
    const phase = boundedSampleCount === 1 ? 1 : index / (boundedSampleCount - 1)
    const timeMs = roundTo(durationMs * phase)

    switch (preset.waveform.type) {
      case "led-output": {
        const led = buildLedParameters(preset)
        const current = roundTo(led.driveCurrent * (0.72 + 0.28 * phase))
        const opticalPower = roundTo(current * led.luminousEfficiency * 0.12)
        const thermalLoad = roundTo(Math.max(0, led.sourceVoltage * current - opticalPower))
        const efficiency = roundTo(
          clamp((opticalPower / Math.max(led.sourceVoltage * current, 0.1)) * 100, 0, 100),
        )
        return {
          timeMs,
          signals: {
            current,
            opticalPower,
            thermalLoad,
            efficiency,
          },
        }
      }
      case "photodiode-sense": {
        const photodiode = buildPhotodiodeParameters(preset)
        const opticalPower = roundTo(
          photodiode.opticalPowerMw * (0.58 + 0.42 * Math.sin(Math.PI * phase)),
        )
        const photoCurrent = roundTo(
          opticalPower * photodiode.responsivity + photodiode.darkCurrent,
        )
        const outputVoltage = roundTo(photoCurrent * photodiode.transimpedance)
        const noiseMargin = roundTo(
          clamp(
            photodiode.reverseBias * 14 - photodiode.darkCurrent * 120 - outputVoltage * 2.5,
            0,
            100,
          ),
        )
        return {
          timeMs,
          signals: {
            opticalPower,
            photoCurrent,
            outputVoltage,
            noiseMargin,
          },
        }
      }
      case "laser-driver": {
        const laser = buildLaserDriverParameters(preset)
        const biasCurrent = roundTo(laser.biasCurrent * (0.84 + 0.16 * Math.sin(Math.PI * phase)))
        const opticalOutput = roundTo(
          Math.max(0, biasCurrent - laser.thresholdCurrent) * laser.slopeEfficiency,
        )
        const modulationSwing = roundTo(biasCurrent * (laser.modulationDepth / 100) * 0.5)
        const compliance = roundTo(
          clamp(laser.supplyVoltage - 1.8 - biasCurrent * 0.06, 0, laser.supplyVoltage),
        )
        return {
          timeMs,
          signals: {
            biasCurrent,
            opticalOutput,
            modulationSwing,
            compliance,
          },
        }
      }
      case "optical-link": {
        const link = buildOpticalLinkParameters(preset)
        const launchPower = roundTo(link.launchPowerMw * (0.88 + 0.12 * Math.cos(Math.PI * phase)))
        const receivedPower = roundTo(launchPower / Math.pow(10, link.pathLossDb / 10))
        const linkMargin = roundTo(
          10 * Math.log10(Math.max(receivedPower / link.receiverSensitivity, 0.01)),
        )
        const eyeOpening = roundTo(
          clamp(link.extinctionRatio * 9 - link.pathLossDb * 1.8 - phase * 4, 0, 100),
        )
        return {
          timeMs,
          signals: {
            launchPower,
            receivedPower,
            linkMargin,
            eyeOpening,
          },
        }
      }
    }
  })
}

export const buildWorkingCircuit = (
  preset: OptoelectronicsPhotonicsPreset,
  overrides: Readonly<Record<string, number>>,
): OptoelectronicsPhotonicsPreset => {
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
