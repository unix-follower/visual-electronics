export type UsageFrequency = "daily" | "weekly"

export type RendererKind = "webgpu" | "canvas2d"

export interface RendererStatus {
  readonly preferred: RendererKind
  readonly active: RendererKind
  readonly available: readonly RendererKind[]
  readonly summary: string
}

export type PcbDesignAnalysisFocus =
  | "signal-integrity"
  | "power-distribution"
  | "thermal-layout"
  | "emi-control"

export type PcbDesignPrimitiveKind =
  | "board"
  | "trace"
  | "via"
  | "component"
  | "zone"
  | "probe"
  | "label"

export interface PcbDesignScenePrimitive {
  readonly id: string
  readonly kind: PcbDesignPrimitiveKind
  readonly x: number
  readonly y: number
  readonly label?: string
  readonly componentId?: string
}

export type PcbDesignComponentKind =
  | "length"
  | "width"
  | "spacing"
  | "dielectric"
  | "capacitance"
  | "count"
  | "current"
  | "power"
  | "thickness"
  | "temperature"
  | "clearance"
  | "ratio"

export type PcbDesignUnit =
  | "mm"
  | "uF"
  | "count"
  | "A"
  | "W"
  | "oz"
  | "C/W"
  | "C"
  | "dB"
  | "%"
  | "Ohm"
  | "ratio"

export interface PcbDesignComponentSpec {
  readonly id: string
  readonly label: string
  readonly kind: PcbDesignComponentKind
  readonly value: number
  readonly unit: PcbDesignUnit
}

export interface PcbDesignMetric {
  readonly label: string
  readonly value: number
  readonly unit: string
}

export interface PcbDesignWaveformProfile {
  readonly type: "differential-pair" | "decoupling-path" | "thermal-spread" | "emi-guard"
  readonly signalOrder: readonly string[]
  readonly sampleRateHz: number
}

export interface PcbDesignPreset {
  readonly id: string
  readonly title: string
  readonly summary: string
  readonly usageFrequency: UsageFrequency
  readonly analysisFocus: PcbDesignAnalysisFocus
  readonly components: readonly PcbDesignComponentSpec[]
  readonly scene: readonly PcbDesignScenePrimitive[]
  readonly learningGoals: readonly string[]
  readonly waveform: PcbDesignWaveformProfile
}

export interface PcbDesignWaveformSample {
  readonly timeMs: number
  readonly signals: Readonly<Record<string, number>>
}

const roundTo = (value: number, digits = 3): number => {
  const rounded = Number(value.toFixed(digits))
  return Object.is(rounded, -0) ? 0 : rounded
}

const clamp = (value: number, min: number, max: number): number =>
  Math.min(max, Math.max(min, value))

const findComponentValue = (preset: PcbDesignPreset, componentId: string): number =>
  preset.components.find((component) => component.id === componentId)?.value ?? 0

const formatComponentValue = (component: PcbDesignComponentSpec): string => {
  const suffix = component.unit === "ratio" ? "" : ` ${component.unit}`
  const decimals = Math.abs(component.value) >= 10 ? 1 : 2
  return `${component.label} ${component.value.toFixed(decimals)}${suffix}`.trim()
}

const buildDifferentialPairParameters = (preset: PcbDesignPreset) => {
  const traceWidth = Math.max(0.05, findComponentValue(preset, "traceWidth"))
  const pairSpacing = Math.max(0.05, findComponentValue(preset, "pairSpacing"))
  const dielectricHeight = Math.max(0.05, findComponentValue(preset, "dielectricHeight"))
  const routeLength = Math.max(1, findComponentValue(preset, "routeLength"))
  const targetImpedance = Math.max(40, findComponentValue(preset, "targetImpedance"))
  const impedance = 55 + dielectricHeight * 8 - traceWidth * 12 + pairSpacing * 4
  const skewBudget = clamp(routeLength * 0.85 - pairSpacing * 1.8, 2, 80)
  const margin = clamp(100 - Math.abs(impedance - targetImpedance) * 5, 0, 100)
  const coupling = clamp(42 - pairSpacing * 8 + traceWidth * 2, 0, 100)

  return {
    traceWidth,
    pairSpacing,
    dielectricHeight,
    routeLength,
    targetImpedance,
    impedance,
    skewBudget,
    margin,
    coupling,
  }
}

const buildDecouplingParameters = (preset: PcbDesignPreset) => {
  const decouplingCapacitance = Math.max(1, findComponentValue(preset, "decouplingCapacitance"))
  const viaCount = Math.max(1, findComponentValue(preset, "viaCount"))
  const loadCurrent = Math.max(0.1, findComponentValue(preset, "loadCurrent"))
  const pathLength = Math.max(0.1, findComponentValue(preset, "pathLength"))
  const loopInductance = pathLength * 0.42 + loadCurrent * 0.18 - viaCount * 0.12
  const rippleSuppression = clamp(
    decouplingCapacitance * 1.4 + viaCount * 7 - pathLength * 5,
    0,
    100,
  )
  const returnIntegrity = clamp(58 + viaCount * 6 - pathLength * 4, 0, 100)
  const droopMargin = clamp(rippleSuppression - loadCurrent * 6 + 25, 0, 100)

  return {
    decouplingCapacitance,
    viaCount,
    loadCurrent,
    pathLength,
    loopInductance,
    rippleSuppression,
    returnIntegrity,
    droopMargin,
  }
}

const buildThermalSpreadingParameters = (preset: PcbDesignPreset) => {
  const copperWeight = Math.max(0.25, findComponentValue(preset, "copperWeight"))
  const viaCount = Math.max(1, findComponentValue(preset, "thermalViaCount"))
  const powerDissipation = Math.max(0.1, findComponentValue(preset, "powerDissipation"))
  const ambientTemperature = findComponentValue(preset, "ambientTemperature")
  const thermalResistance = clamp(24 - copperWeight * 3.6 - viaCount * 0.75, 4, 40)
  const junctionRise = powerDissipation * thermalResistance
  const hotspotTemperature = ambientTemperature + junctionRise
  const spreadingEfficiency = clamp(
    copperWeight * 18 + viaCount * 4.5 - powerDissipation * 2.5,
    0,
    100,
  )

  return {
    copperWeight,
    viaCount,
    powerDissipation,
    ambientTemperature,
    thermalResistance,
    junctionRise,
    hotspotTemperature,
    spreadingEfficiency,
  }
}

const buildEmiGuardParameters = (preset: PcbDesignPreset) => {
  const clearance = Math.max(0.1, findComponentValue(preset, "clearance"))
  const guardTraceWidth = Math.max(0.1, findComponentValue(preset, "guardTraceWidth"))
  const aggressorLength = Math.max(1, findComponentValue(preset, "aggressorLength"))
  const returnPathQuality = clamp(findComponentValue(preset, "returnPathQuality"), 5, 95)
  const crosstalk = clamp(
    26 + aggressorLength * 0.45 - clearance * 7 - guardTraceWidth * 2.2,
    0,
    60,
  )
  const shieldingScore = clamp(
    returnPathQuality + guardTraceWidth * 6 - aggressorLength * 0.3,
    0,
    100,
  )
  const emissionsMargin = clamp(100 - crosstalk * 2 + returnPathQuality * 0.25, 0, 100)
  const returnContinuity = clamp(returnPathQuality - clearance * 4 + 18, 0, 100)

  return {
    clearance,
    guardTraceWidth,
    aggressorLength,
    returnPathQuality,
    crosstalk,
    shieldingScore,
    emissionsMargin,
    returnContinuity,
  }
}

export const PCB_DESIGN_PRESETS: readonly PcbDesignPreset[] = [
  {
    id: "differential-pair-impedance",
    title: "Differential Pair Impedance",
    summary:
      "Study how width, spacing, dielectric height, and route length affect differential impedance and skew margin.",
    usageFrequency: "daily",
    analysisFocus: "signal-integrity",
    components: [
      { id: "traceWidth", label: "Trace width", kind: "width", value: 0.18, unit: "mm" },
      { id: "pairSpacing", label: "Pair spacing", kind: "spacing", value: 0.16, unit: "mm" },
      {
        id: "dielectricHeight",
        label: "Dielectric height",
        kind: "dielectric",
        value: 0.22,
        unit: "mm",
      },
      { id: "routeLength", label: "Route length", kind: "length", value: 48, unit: "mm" },
      { id: "targetImpedance", label: "Target impedance", kind: "ratio", value: 100, unit: "Ohm" },
    ],
    scene: [
      { id: "board", kind: "board", x: 28, y: 88, label: "Board outline" },
      {
        id: "trace-a",
        kind: "trace",
        x: 168,
        y: 92,
        label: "Trace width 0.18 mm",
        componentId: "traceWidth",
      },
      {
        id: "trace-b",
        kind: "trace",
        x: 332,
        y: 92,
        label: "Pair spacing 0.16 mm",
        componentId: "pairSpacing",
      },
      {
        id: "probe",
        kind: "probe",
        x: 492,
        y: 92,
        label: "Route length 48.0 mm",
        componentId: "routeLength",
      },
      {
        id: "label",
        kind: "label",
        x: 24,
        y: 28,
        label: "Differential pairs trade impedance control against coupling and skew sensitivity.",
      },
    ],
    learningGoals: [
      "Compare width and spacing changes against the resulting impedance margin.",
      "Observe how long routes shrink skew budget even when impedance stays near target.",
      "Use coupling and margin together instead of chasing a single target number.",
    ],
    waveform: {
      type: "differential-pair",
      signalOrder: ["impedance", "margin", "skewBudget", "coupling"],
      sampleRateHz: 18,
    },
  },
  {
    id: "decoupling-return-path",
    title: "Decoupling Return Path",
    summary:
      "Inspect how capacitor value, via count, and path length shape loop inductance and supply droop resilience.",
    usageFrequency: "daily",
    analysisFocus: "power-distribution",
    components: [
      {
        id: "decouplingCapacitance",
        label: "Decoupling cap",
        kind: "capacitance",
        value: 22,
        unit: "uF",
      },
      { id: "viaCount", label: "Return vias", kind: "count", value: 4, unit: "count" },
      { id: "loadCurrent", label: "Load current", kind: "current", value: 1.6, unit: "A" },
      { id: "pathLength", label: "Path length", kind: "length", value: 6.5, unit: "mm" },
    ],
    scene: [
      { id: "board", kind: "board", x: 28, y: 88, label: "Power island" },
      {
        id: "component",
        kind: "component",
        x: 168,
        y: 92,
        label: "Decoupling cap 22.0 uF",
        componentId: "decouplingCapacitance",
      },
      {
        id: "via",
        kind: "via",
        x: 332,
        y: 92,
        label: "Return vias 4.0 count",
        componentId: "viaCount",
      },
      {
        id: "trace",
        kind: "trace",
        x: 492,
        y: 92,
        label: "Path length 6.50 mm",
        componentId: "pathLength",
      },
      {
        id: "label",
        kind: "label",
        x: 24,
        y: 28,
        label:
          "Short return paths and dense stitching reduce loop inductance before they reduce ripple.",
      },
    ],
    learningGoals: [
      "Relate via count and path length to loop inductance, not just capacitor value.",
      "Compare ripple suppression and droop margin to see where PDN changes stop helping.",
      "Use return-path integrity as a layout metric instead of only tracking capacitance.",
    ],
    waveform: {
      type: "decoupling-path",
      signalOrder: ["loopInductance", "rippleSuppression", "returnIntegrity", "droopMargin"],
      sampleRateHz: 20,
    },
  },
  {
    id: "thermal-via-spreading",
    title: "Thermal Via Spreading",
    summary:
      "Track how copper weight and thermal vias control junction rise and hotspot temperature for a compact regulator zone.",
    usageFrequency: "weekly",
    analysisFocus: "thermal-layout",
    components: [
      { id: "copperWeight", label: "Copper weight", kind: "thickness", value: 1.5, unit: "oz" },
      { id: "thermalViaCount", label: "Thermal vias", kind: "count", value: 9, unit: "count" },
      { id: "powerDissipation", label: "Power dissipation", kind: "power", value: 3.2, unit: "W" },
      { id: "ambientTemperature", label: "Ambient", kind: "temperature", value: 32, unit: "C" },
    ],
    scene: [
      { id: "board", kind: "board", x: 28, y: 88, label: "Thermal region" },
      {
        id: "zone",
        kind: "zone",
        x: 168,
        y: 92,
        label: "Copper weight 1.50 oz",
        componentId: "copperWeight",
      },
      {
        id: "via",
        kind: "via",
        x: 332,
        y: 92,
        label: "Thermal vias 9.0 count",
        componentId: "thermalViaCount",
      },
      {
        id: "probe",
        kind: "probe",
        x: 492,
        y: 92,
        label: "Ambient 32.0 C",
        componentId: "ambientTemperature",
      },
      {
        id: "label",
        kind: "label",
        x: 24,
        y: 28,
        label:
          "Thermal relief is a layout problem: copper area and via density reshape temperature rise together.",
      },
    ],
    learningGoals: [
      "Compare copper and via changes against thermal resistance rather than raw hotspot temperature only.",
      "Use junction rise to separate ambient conditions from board-spreading quality.",
      "Watch spreading efficiency flatten as layout changes become less effective.",
    ],
    waveform: {
      type: "thermal-spread",
      signalOrder: [
        "thermalResistance",
        "junctionRise",
        "hotspotTemperature",
        "spreadingEfficiency",
      ],
      sampleRateHz: 16,
    },
  },
  {
    id: "emi-crosstalk-guarding",
    title: "EMI Crosstalk Guarding",
    summary:
      "Estimate how clearance, guard traces, and return-path quality change crosstalk and emissions margin.",
    usageFrequency: "weekly",
    analysisFocus: "emi-control",
    components: [
      { id: "clearance", label: "Clearance", kind: "clearance", value: 0.24, unit: "mm" },
      { id: "guardTraceWidth", label: "Guard width", kind: "width", value: 0.22, unit: "mm" },
      { id: "aggressorLength", label: "Aggressor length", kind: "length", value: 58, unit: "mm" },
      {
        id: "returnPathQuality",
        label: "Return-path quality",
        kind: "ratio",
        value: 74,
        unit: "%",
      },
    ],
    scene: [
      { id: "board", kind: "board", x: 28, y: 88, label: "Noisy edge" },
      {
        id: "trace",
        kind: "trace",
        x: 168,
        y: 92,
        label: "Clearance 0.24 mm",
        componentId: "clearance",
      },
      {
        id: "zone",
        kind: "zone",
        x: 332,
        y: 92,
        label: "Guard width 0.22 mm",
        componentId: "guardTraceWidth",
      },
      {
        id: "probe",
        kind: "probe",
        x: 492,
        y: 92,
        label: "Return-path quality 74.0 %",
        componentId: "returnPathQuality",
      },
      {
        id: "label",
        kind: "label",
        x: 24,
        y: 28,
        label:
          "EMI control improves when separation, shielding, and return continuity move together.",
      },
    ],
    learningGoals: [
      "Compare crosstalk reduction from spacing versus guard-trace reinforcement.",
      "Use return continuity as part of the shielding picture instead of treating it separately.",
      "Interpret emissions margin together with crosstalk rather than as an isolated pass/fail number.",
    ],
    waveform: {
      type: "emi-guard",
      signalOrder: ["crosstalk", "shieldingScore", "emissionsMargin", "returnContinuity"],
      sampleRateHz: 18,
    },
  },
]

export const calculateMetrics = (preset: PcbDesignPreset): readonly PcbDesignMetric[] => {
  switch (preset.waveform.type) {
    case "differential-pair": {
      const pair = buildDifferentialPairParameters(preset)
      return [
        { label: "Differential Impedance", value: roundTo(pair.impedance), unit: "Ohm" },
        { label: "Margin", value: roundTo(pair.margin), unit: "%" },
        { label: "Skew Budget", value: roundTo(pair.skewBudget), unit: "%" },
        { label: "Coupling", value: roundTo(pair.coupling), unit: "%" },
        { label: "Target Impedance", value: roundTo(pair.targetImpedance), unit: "Ohm" },
      ]
    }
    case "decoupling-path": {
      const pdn = buildDecouplingParameters(preset)
      return [
        { label: "Loop Inductance", value: roundTo(pdn.loopInductance), unit: "ratio" },
        { label: "Ripple Suppression", value: roundTo(pdn.rippleSuppression), unit: "%" },
        { label: "Return Integrity", value: roundTo(pdn.returnIntegrity), unit: "%" },
        { label: "Droop Margin", value: roundTo(pdn.droopMargin), unit: "%" },
      ]
    }
    case "thermal-spread": {
      const thermal = buildThermalSpreadingParameters(preset)
      return [
        { label: "Thermal Resistance", value: roundTo(thermal.thermalResistance), unit: "C/W" },
        { label: "Junction Rise", value: roundTo(thermal.junctionRise), unit: "C" },
        { label: "Hotspot Temperature", value: roundTo(thermal.hotspotTemperature), unit: "C" },
        { label: "Spreading Efficiency", value: roundTo(thermal.spreadingEfficiency), unit: "%" },
      ]
    }
    case "emi-guard": {
      const emi = buildEmiGuardParameters(preset)
      return [
        { label: "Crosstalk", value: roundTo(emi.crosstalk), unit: "dB" },
        { label: "Shielding Score", value: roundTo(emi.shieldingScore), unit: "%" },
        { label: "Emissions Margin", value: roundTo(emi.emissionsMargin), unit: "%" },
        { label: "Return Continuity", value: roundTo(emi.returnContinuity), unit: "%" },
      ]
    }
  }
}

export const generateWaveformSamples = (
  preset: PcbDesignPreset,
  durationMs: number,
  sampleCount: number,
): readonly PcbDesignWaveformSample[] => {
  const resolvedSampleCount = Math.max(2, sampleCount)

  return Array.from({ length: resolvedSampleCount }, (_, index): PcbDesignWaveformSample => {
    const phase = resolvedSampleCount === 1 ? 1 : index / (resolvedSampleCount - 1)
    const timeMs = roundTo(durationMs * phase)

    switch (preset.waveform.type) {
      case "differential-pair": {
        const pair = buildDifferentialPairParameters(preset)
        const impedance = roundTo(pair.impedance + Math.sin(Math.PI * phase) * 1.4 - phase * 0.8)
        const margin = roundTo(clamp(pair.margin - phase * 8 + pair.pairSpacing * 10, 0, 100))
        const skewBudget = roundTo(clamp(pair.skewBudget - phase * 5, 0, 100))
        const coupling = roundTo(clamp(pair.coupling + Math.cos(Math.PI * phase) * 3, 0, 100))

        return {
          timeMs,
          signals: { impedance, margin, skewBudget, coupling },
        }
      }
      case "decoupling-path": {
        const pdn = buildDecouplingParameters(preset)
        const loopInductance = roundTo(
          Math.max(0, pdn.loopInductance + phase * 0.6 - pdn.viaCount * 0.02),
        )
        const rippleSuppression = roundTo(
          clamp(pdn.rippleSuppression - phase * 6 + Math.sin(Math.PI * phase) * 4, 0, 100),
        )
        const returnIntegrity = roundTo(
          clamp(pdn.returnIntegrity - phase * 4 + pdn.viaCount * 0.4, 0, 100),
        )
        const droopMargin = roundTo(
          clamp(pdn.droopMargin - phase * 7 + pdn.decouplingCapacitance * 0.2, 0, 100),
        )

        return {
          timeMs,
          signals: { loopInductance, rippleSuppression, returnIntegrity, droopMargin },
        }
      }
      case "thermal-spread": {
        const thermal = buildThermalSpreadingParameters(preset)
        const thermalResistance = roundTo(thermal.thermalResistance)
        const junctionRise = roundTo(thermal.junctionRise * (0.48 + 0.52 * phase))
        const hotspotTemperature = roundTo(thermal.ambientTemperature + junctionRise)
        const spreadingEfficiency = roundTo(
          clamp(thermal.spreadingEfficiency - phase * 5 + thermal.viaCount * 0.15, 0, 100),
        )

        return {
          timeMs,
          signals: { thermalResistance, junctionRise, hotspotTemperature, spreadingEfficiency },
        }
      }
      case "emi-guard": {
        const emi = buildEmiGuardParameters(preset)
        const crosstalk = roundTo(
          clamp(emi.crosstalk + phase * 2.5 - emi.guardTraceWidth * 1.2, 0, 60),
        )
        const shieldingScore = roundTo(
          clamp(emi.shieldingScore - phase * 4 + emi.returnPathQuality * 0.08, 0, 100),
        )
        const emissionsMargin = roundTo(
          clamp(emi.emissionsMargin - phase * 6 + Math.cos(Math.PI * phase) * 2, 0, 100),
        )
        const returnContinuity = roundTo(clamp(emi.returnContinuity - phase * 3, 0, 100))

        return {
          timeMs,
          signals: { crosstalk, shieldingScore, emissionsMargin, returnContinuity },
        }
      }
    }
  })
}

export const buildWorkingBoard = (
  preset: PcbDesignPreset,
  componentValues: Partial<Record<string, number>>,
): PcbDesignPreset => {
  const components = preset.components.map((component) => ({
    ...component,
    value: componentValues[component.id] ?? component.value,
  }))

  return {
    ...preset,
    components,
    scene: preset.scene.map((primitive) => {
      if (!primitive.componentId) {
        return primitive
      }

      const component = components.find((candidate) => candidate.id === primitive.componentId)
      return component ? { ...primitive, label: formatComponentValue(component) } : primitive
    }),
  }
}
