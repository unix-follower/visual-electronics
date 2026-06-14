export type UsageFrequency = "daily" | "weekly"

export type RendererKind = "webgpu" | "canvas2d"

export interface RendererStatus {
  readonly preferred: RendererKind
  readonly active: RendererKind
  readonly available: readonly RendererKind[]
  readonly summary: string
}

export type PowerAnalysisFocus =
  | "conversion"
  | "inversion"
  | "motor-control"
  | "power-quality"
  | "thermal"

export type PowerPrimitiveKind = "source" | "switch" | "reactive" | "load" | "controller" | "label"

export interface PowerScenePrimitive {
  readonly id: string
  readonly kind: PowerPrimitiveKind
  readonly x: number
  readonly y: number
  readonly x2?: number
  readonly y2?: number
  readonly label?: string
  readonly componentId?: string
}

export type PowerComponentKind =
  | "voltage"
  | "current"
  | "duty-cycle"
  | "frequency"
  | "inductance"
  | "capacitance"
  | "resistance"
  | "modulation-index"
  | "power"
  | "temperature"
  | "thermal-resistance"
  | "airflow"

export type PowerUnit =
  | "V"
  | "A"
  | "%"
  | "kHz"
  | "Hz"
  | "uH"
  | "uF"
  | "Ohm"
  | "W"
  | "degC"
  | "degC/W"
  | "rpm"
  | "ratio"

export interface PowerComponentSpec {
  readonly id: string
  readonly label: string
  readonly kind: PowerComponentKind
  readonly value: number
  readonly unit: PowerUnit
}

export interface PowerMetric {
  readonly label: string
  readonly value: number
  readonly unit: string
}

export interface PowerWaveformProfile {
  readonly type:
    | "buck-converter"
    | "boost-converter"
    | "buck-boost-converter"
    | "single-phase-inverter"
    | "motor-drive"
    | "pfc-boost"
    | "thermal-ramp"
  readonly signalOrder: readonly string[]
  readonly switchingFrequencyHz: number
}

export interface PowerCircuitPreset {
  readonly id: string
  readonly title: string
  readonly summary: string
  readonly usageFrequency: UsageFrequency
  readonly analysisFocus: PowerAnalysisFocus
  readonly components: readonly PowerComponentSpec[]
  readonly scene: readonly PowerScenePrimitive[]
  readonly learningGoals: readonly string[]
  readonly waveform: PowerWaveformProfile
}

export interface PowerWaveformSample {
  readonly timeUs: number
  readonly signals: Readonly<Record<string, number>>
}

const DEFAULT_PHASE_DURATION_US = 10

export const POWER_ELECTRONICS_PRESETS: readonly PowerCircuitPreset[] = [
  {
    id: "buck-converter-basics",
    title: "Buck Converter Basics",
    summary:
      "Daily DC-DC reference for duty-cycle control, load current, and inductor ripple in a step-down stage.",
    usageFrequency: "daily",
    analysisFocus: "conversion",
    components: [
      { id: "vin", label: "Vin", kind: "voltage", value: 24, unit: "V" },
      { id: "duty", label: "Duty", kind: "duty-cycle", value: 50, unit: "%" },
      { id: "fsw", label: "Fsw", kind: "frequency", value: 200, unit: "kHz" },
      { id: "inductor", label: "L", kind: "inductance", value: 22, unit: "uH" },
      { id: "cap", label: "C", kind: "capacitance", value: 47, unit: "uF" },
      { id: "load", label: "Rload", kind: "resistance", value: 6, unit: "Ohm" },
    ],
    scene: [
      { id: "src", kind: "source", x: 36, y: 98, label: "Vin 24.00 V", componentId: "vin" },
      { id: "ctrl", kind: "controller", x: 164, y: 74, label: "Duty 50.00 %", componentId: "duty" },
      { id: "l", kind: "reactive", x: 274, y: 98, label: "L 22.00 uH", componentId: "inductor" },
      {
        id: "load-card",
        kind: "load",
        x: 376,
        y: 98,
        label: "Rload 6.00 Ohm",
        componentId: "load",
      },
      {
        id: "lbl",
        kind: "label",
        x: 26,
        y: 26,
        label: "Step-down conversion trades duty cycle against output voltage and ripple.",
      },
    ],
    learningGoals: [
      "Relate duty cycle directly to the average output voltage in a continuous-conduction buck stage.",
      "Compare load current and inductor ripple from one operating point.",
      "See how switching frequency and inductance shape current ripple.",
    ],
    waveform: {
      type: "buck-converter",
      signalOrder: ["gate", "switchNode", "inductorCurrent"],
      switchingFrequencyHz: 200_000,
    },
  },
  {
    id: "boost-converter-basics",
    title: "Boost Converter Basics",
    summary:
      "Daily DC-DC reference for step-up conversion, switch-node behavior, and inductor current growth.",
    usageFrequency: "daily",
    analysisFocus: "conversion",
    components: [
      { id: "vin", label: "Vin", kind: "voltage", value: 12, unit: "V" },
      { id: "duty", label: "Duty", kind: "duty-cycle", value: 55, unit: "%" },
      { id: "fsw", label: "Fsw", kind: "frequency", value: 150, unit: "kHz" },
      { id: "inductor", label: "L", kind: "inductance", value: 33, unit: "uH" },
      { id: "load", label: "Rload", kind: "resistance", value: 24, unit: "Ohm" },
    ],
    scene: [
      { id: "src", kind: "source", x: 36, y: 98, label: "Vin 12.00 V", componentId: "vin" },
      { id: "ctrl", kind: "controller", x: 164, y: 74, label: "Duty 55.00 %", componentId: "duty" },
      { id: "l", kind: "reactive", x: 274, y: 98, label: "L 33.00 uH", componentId: "inductor" },
      {
        id: "load-card",
        kind: "load",
        x: 376,
        y: 98,
        label: "Rload 24.00 Ohm",
        componentId: "load",
      },
      {
        id: "lbl",
        kind: "label",
        x: 26,
        y: 26,
        label:
          "Step-up conversion stores energy during on-time and releases it to a higher bus during off-time.",
      },
    ],
    learningGoals: [
      "Connect duty cycle to boosted output voltage.",
      "See why inductor current continues during both switch states.",
      "Use load resistance to estimate output current quickly.",
    ],
    waveform: {
      type: "boost-converter",
      signalOrder: ["gate", "switchNode", "inductorCurrent"],
      switchingFrequencyHz: 150_000,
    },
  },
  {
    id: "buck-boost-converter",
    title: "Buck-Boost Converter",
    summary:
      "Weekly polarity-inverting converter view that trades duty cycle against negative output magnitude.",
    usageFrequency: "weekly",
    analysisFocus: "conversion",
    components: [
      { id: "vin", label: "Vin", kind: "voltage", value: 18, unit: "V" },
      { id: "duty", label: "Duty", kind: "duty-cycle", value: 40, unit: "%" },
      { id: "fsw", label: "Fsw", kind: "frequency", value: 180, unit: "kHz" },
      { id: "inductor", label: "L", kind: "inductance", value: 27, unit: "uH" },
      { id: "load", label: "Rload", kind: "resistance", value: 12, unit: "Ohm" },
    ],
    scene: [
      { id: "src", kind: "source", x: 36, y: 98, label: "Vin 18.00 V", componentId: "vin" },
      { id: "ctrl", kind: "controller", x: 164, y: 74, label: "Duty 40.00 %", componentId: "duty" },
      { id: "l", kind: "reactive", x: 274, y: 98, label: "L 27.00 uH", componentId: "inductor" },
      {
        id: "load-card",
        kind: "load",
        x: 376,
        y: 98,
        label: "Rload 12.00 Ohm",
        componentId: "load",
      },
      {
        id: "lbl",
        kind: "label",
        x: 26,
        y: 26,
        label:
          "The polarity-inverting stage expands the design space when the output must swing below the source reference.",
      },
    ],
    learningGoals: [
      "Compute the magnitude of the negative output from duty cycle.",
      "Compare current ripple with the simpler buck and boost stages.",
      "See how load resistance sets the output current magnitude.",
    ],
    waveform: {
      type: "buck-boost-converter",
      signalOrder: ["gate", "switchNode", "outputVoltage"],
      switchingFrequencyHz: 180_000,
    },
  },
  {
    id: "single-phase-inverter",
    title: "Single-Phase Inverter",
    summary:
      "Weekly AC conversion reference for modulation index, output sinusoid, and load current.",
    usageFrequency: "weekly",
    analysisFocus: "inversion",
    components: [
      { id: "vdc", label: "Vdc", kind: "voltage", value: 48, unit: "V" },
      { id: "modulation", label: "M", kind: "modulation-index", value: 80, unit: "%" },
      { id: "fout", label: "Fout", kind: "frequency", value: 50, unit: "Hz" },
      { id: "load", label: "Rload", kind: "resistance", value: 8, unit: "Ohm" },
    ],
    scene: [
      { id: "src", kind: "source", x: 36, y: 98, label: "Vdc 48.00 V", componentId: "vdc" },
      {
        id: "ctrl",
        kind: "controller",
        x: 164,
        y: 74,
        label: "M 80.00 %",
        componentId: "modulation",
      },
      { id: "bridge", kind: "switch", x: 274, y: 98, label: "H-BRIDGE" },
      {
        id: "load-card",
        kind: "load",
        x: 376,
        y: 98,
        label: "Rload 8.00 Ohm",
        componentId: "load",
      },
      {
        id: "lbl",
        kind: "label",
        x: 26,
        y: 26,
        label: "Sinusoidal modulation maps a DC bus into a controlled AC output.",
      },
    ],
    learningGoals: [
      "Connect modulation index to the fundamental AC output level.",
      "Estimate RMS current from a resistive load.",
      "Relate switching and line-frequency views of inverter behavior.",
    ],
    waveform: {
      type: "single-phase-inverter",
      signalOrder: ["reference", "vout", "gateA"],
      switchingFrequencyHz: 20_000,
    },
  },
  {
    id: "motor-drive-pwm",
    title: "Motor Drive PWM",
    summary:
      "Daily motor-drive reference for duty-cycle control, armature current, and copper loss.",
    usageFrequency: "daily",
    analysisFocus: "motor-control",
    components: [
      { id: "vbus", label: "Vbus", kind: "voltage", value: 36, unit: "V" },
      { id: "duty", label: "Duty", kind: "duty-cycle", value: 65, unit: "%" },
      { id: "bemf", label: "Back-EMF", kind: "voltage", value: 18, unit: "V" },
      { id: "armatureR", label: "Ra", kind: "resistance", value: 2.4, unit: "Ohm" },
      { id: "armatureL", label: "La", kind: "inductance", value: 150, unit: "uH" },
    ],
    scene: [
      { id: "src", kind: "source", x: 36, y: 98, label: "Vbus 36.00 V", componentId: "vbus" },
      { id: "ctrl", kind: "controller", x: 164, y: 74, label: "Duty 65.00 %", componentId: "duty" },
      { id: "bridge", kind: "switch", x: 274, y: 98, label: "PWM DRIVE" },
      { id: "motor", kind: "load", x: 376, y: 98, label: "Back-EMF 18.00 V", componentId: "bemf" },
      {
        id: "lbl",
        kind: "label",
        x: 26,
        y: 26,
        label: "A PWM motor stage trades duty cycle against average armature voltage and current.",
      },
    ],
    learningGoals: [
      "Estimate average armature voltage from the duty cycle.",
      "Use back-EMF and resistance to approximate motor current.",
      "See how copper loss rises with current.",
    ],
    waveform: {
      type: "motor-drive",
      signalOrder: ["gate", "armatureVoltage", "armatureCurrent"],
      switchingFrequencyHz: 40_000,
    },
  },
  {
    id: "pfc-boost-stage",
    title: "PFC Boost Stage",
    summary:
      "Weekly power-quality reference for bus regulation, input current shaping, and power factor.",
    usageFrequency: "weekly",
    analysisFocus: "power-quality",
    components: [
      { id: "vinRms", label: "Vin RMS", kind: "voltage", value: 120, unit: "V" },
      { id: "duty", label: "Duty", kind: "duty-cycle", value: 30, unit: "%" },
      { id: "vbus", label: "Vbus", kind: "voltage", value: 400, unit: "V" },
      { id: "loadPower", label: "Pload", kind: "power", value: 300, unit: "W" },
      { id: "pf", label: "PF target", kind: "current", value: 0.99, unit: "ratio" },
    ],
    scene: [
      { id: "src", kind: "source", x: 36, y: 98, label: "Vin RMS 120.00 V", componentId: "vinRms" },
      { id: "ctrl", kind: "controller", x: 164, y: 74, label: "Duty 30.00 %", componentId: "duty" },
      { id: "stage", kind: "switch", x: 274, y: 98, label: "PFC BOOST" },
      { id: "bus", kind: "load", x: 376, y: 98, label: "Vbus 400.00 V", componentId: "vbus" },
      {
        id: "lbl",
        kind: "label",
        x: 26,
        y: 26,
        label: "A PFC boost stage shapes input current while holding a higher DC bus.",
      },
    ],
    learningGoals: [
      "Connect bus regulation to average power processing.",
      "See how input current follows the rectified line in a high-PF stage.",
      "Use efficiency and power factor as top-level quality checks.",
    ],
    waveform: {
      type: "pfc-boost",
      signalOrder: ["lineVoltage", "inputCurrent", "busVoltage"],
      switchingFrequencyHz: 100_000,
    },
  },
  {
    id: "thermal-design-power-stage",
    title: "Thermal Design of a Power Stage",
    summary:
      "Weekly thermal reference for loss, junction temperature, and airflow-dependent thermal resistance.",
    usageFrequency: "weekly",
    analysisFocus: "thermal",
    components: [
      { id: "loss", label: "Ploss", kind: "power", value: 18, unit: "W" },
      { id: "ambient", label: "Tamb", kind: "temperature", value: 35, unit: "degC" },
      {
        id: "thermalResistance",
        label: "Rth",
        kind: "thermal-resistance",
        value: 2.5,
        unit: "degC/W",
      },
      { id: "airflow", label: "Airflow", kind: "airflow", value: 20, unit: "%" },
    ],
    scene: [
      {
        id: "loss-card",
        kind: "source",
        x: 36,
        y: 98,
        label: "Ploss 18.00 W",
        componentId: "loss",
      },
      {
        id: "sink",
        kind: "reactive",
        x: 274,
        y: 98,
        label: "Rth 2.50 degC/W",
        componentId: "thermalResistance",
      },
      {
        id: "air",
        kind: "controller",
        x: 164,
        y: 74,
        label: "Airflow 20.00 %",
        componentId: "airflow",
      },
      { id: "temp", kind: "load", x: 376, y: 98, label: "Tamb 35.00 degC", componentId: "ambient" },
      {
        id: "lbl",
        kind: "label",
        x: 26,
        y: 26,
        label:
          "Thermal headroom often closes the loop on whether a switching design is actually safe to ship.",
      },
    ],
    learningGoals: [
      "Convert power loss and thermal resistance into junction temperature rise.",
      "See how airflow reduces the effective thermal resistance.",
      "Use temperature margin as a design constraint alongside electrical metrics.",
    ],
    waveform: {
      type: "thermal-ramp",
      signalOrder: ["junctionTemp", "caseTemp", "airflow"],
      switchingFrequencyHz: 1_000,
    },
  },
]

export function calculateMetrics(preset: PowerCircuitPreset): readonly PowerMetric[] {
  switch (preset.id) {
    case "buck-converter-basics":
      return buildBuckMetrics(preset)
    case "boost-converter-basics":
      return buildBoostMetrics(preset)
    case "buck-boost-converter":
      return buildBuckBoostMetrics(preset)
    case "single-phase-inverter":
      return buildInverterMetrics(preset)
    case "motor-drive-pwm":
      return buildMotorDriveMetrics(preset)
    case "pfc-boost-stage":
      return buildPfcMetrics(preset)
    case "thermal-design-power-stage":
      return buildThermalMetrics(preset)
    default:
      return []
  }
}

export function generateWaveformSamples(
  preset: PowerCircuitPreset,
  durationUs = DEFAULT_PHASE_DURATION_US,
  sampleCount = 11,
): readonly PowerWaveformSample[] {
  const safeSampleCount = Math.max(2, Math.floor(sampleCount))
  const safeDurationUs = Math.max(0.1, durationUs)

  return Array.from({ length: safeSampleCount }, (_, index) => {
    const phase = index / (safeSampleCount - 1)

    return {
      timeUs: roundValue(safeDurationUs * phase),
      signals: buildWaveformSignals(preset, phase),
    }
  })
}

export function buildWorkingCircuit(
  preset: PowerCircuitPreset,
  overrides: Readonly<Record<string, number>> = {},
): PowerCircuitPreset {
  const nextComponents = preset.components.map((component) => {
    const override = overrides[component.id]

    if (override === undefined || Number.isNaN(override)) {
      return component
    }

    return {
      ...component,
      value: roundValue(override),
    }
  })

  const componentsById = new Map(
    nextComponents.map((component) => [component.id, component] as const),
  )

  return {
    ...preset,
    components: nextComponents,
    scene: preset.scene.map((primitive) => {
      if (!primitive.componentId) {
        return primitive
      }

      const component = componentsById.get(primitive.componentId)

      if (!component) {
        return primitive
      }

      return {
        ...primitive,
        label: formatComponentLabel(component),
      }
    }),
  }
}

function buildWaveformSignals(
  preset: PowerCircuitPreset,
  phase: number,
): Readonly<Record<string, number>> {
  switch (preset.id) {
    case "buck-converter-basics":
      return buildBuckSignals(preset, phase)
    case "boost-converter-basics":
      return buildBoostSignals(preset, phase)
    case "buck-boost-converter":
      return buildBuckBoostSignals(preset, phase)
    case "single-phase-inverter":
      return buildInverterSignals(preset, phase)
    case "motor-drive-pwm":
      return buildMotorDriveSignals(preset, phase)
    case "pfc-boost-stage":
      return buildPfcSignals(preset, phase)
    case "thermal-design-power-stage":
      return buildThermalSignals(preset, phase)
    default:
      return {}
  }
}

function buildBuckMetrics(preset: PowerCircuitPreset): readonly PowerMetric[] {
  const vin = getValue(preset, "vin")
  const duty = getValue(preset, "duty") / 100
  const load = getValue(preset, "load")
  const inductor = getValue(preset, "inductor")
  const fsw = getValue(preset, "fsw")

  return [
    metric("Output Voltage", vin * duty, "V"),
    metric("Load Current", (vin * duty) / load, "A"),
    metric("Inductor Ripple", (vin * duty * (1 - duty) * 1000) / (inductor * fsw), "A"),
    metric("Efficiency", 95 - ((vin * duty * (1 - duty) * 1000) / (inductor * fsw)) * 0.5, "%"),
  ]
}

function buildBoostMetrics(preset: PowerCircuitPreset): readonly PowerMetric[] {
  const vin = getValue(preset, "vin")
  const duty = getValue(preset, "duty") / 100
  const load = getValue(preset, "load")
  const inductor = getValue(preset, "inductor")
  const fsw = getValue(preset, "fsw")
  const ripple = (vin * duty * 1000) / (inductor * fsw)
  const outputVoltage = vin / (1 - duty)

  return [
    metric("Output Voltage", outputVoltage, "V"),
    metric("Load Current", outputVoltage / load, "A"),
    metric("Inductor Ripple", ripple, "A"),
    metric("Efficiency", 93.5 - ripple * 0.4, "%"),
  ]
}

function buildBuckBoostMetrics(preset: PowerCircuitPreset): readonly PowerMetric[] {
  const vin = getValue(preset, "vin")
  const duty = getValue(preset, "duty") / 100
  const load = getValue(preset, "load")
  const inductor = getValue(preset, "inductor")
  const fsw = getValue(preset, "fsw")
  const ripple = (vin * duty * 1000) / (inductor * fsw)
  const outputVoltage = -(vin * duty) / (1 - duty)

  return [
    metric("Output Voltage", outputVoltage, "V"),
    metric("Load Current", Math.abs(outputVoltage) / load, "A"),
    metric("Inductor Ripple", ripple, "A"),
    metric("Efficiency", 92.5 - ripple * 0.35, "%"),
  ]
}

function buildInverterMetrics(preset: PowerCircuitPreset): readonly PowerMetric[] {
  const vdc = getValue(preset, "vdc")
  const modulation = getValue(preset, "modulation") / 100
  const load = getValue(preset, "load")
  const fundamentalRms = (vdc * modulation) / (2 * Math.SQRT2)

  return [
    metric("Fundamental RMS", fundamentalRms, "V"),
    metric("Load Current RMS", fundamentalRms / load, "A"),
    metric("THD", 8 + (1 - modulation) * 12, "%"),
    metric("Efficiency", 96 - (1 - modulation) * 4, "%"),
  ]
}

function buildMotorDriveMetrics(preset: PowerCircuitPreset): readonly PowerMetric[] {
  const vbus = getValue(preset, "vbus")
  const duty = getValue(preset, "duty") / 100
  const backEmf = getValue(preset, "bemf")
  const armatureR = getValue(preset, "armatureR")
  const averageVoltage = vbus * duty
  const motorCurrent = (averageVoltage - backEmf) / armatureR

  return [
    metric("Average Armature Voltage", averageVoltage, "V"),
    metric("Motor Current", motorCurrent, "A"),
    metric("Estimated Speed", backEmf * 40, "rpm"),
    metric("Copper Loss", motorCurrent * motorCurrent * armatureR, "W"),
  ]
}

function buildPfcMetrics(preset: PowerCircuitPreset): readonly PowerMetric[] {
  const vinRms = getValue(preset, "vinRms")
  const loadPower = getValue(preset, "loadPower")
  const duty = getValue(preset, "duty") / 100

  return [
    metric("Bus Voltage", getValue(preset, "vbus"), "V"),
    metric("Input Current RMS", loadPower / (vinRms * ((96 - duty * 2) / 100)), "A"),
    metric("Power Factor", 0.99, "ratio"),
    metric("Efficiency", 96 - duty * 2, "%"),
  ]
}

function buildThermalMetrics(preset: PowerCircuitPreset): readonly PowerMetric[] {
  const loss = getValue(preset, "loss")
  const ambient = getValue(preset, "ambient")
  const airflow = getValue(preset, "airflow")
  const effectiveThermalResistance = getValue(preset, "thermalResistance") * (1 - airflow / 200)
  const junctionTemperature = ambient + loss * effectiveThermalResistance

  return [
    metric("Power Loss", loss, "W"),
    metric("Junction Temperature", junctionTemperature, "degC"),
    metric("Margin To Limit", 125 - junctionTemperature, "degC"),
    metric("Effective Thermal Resistance", effectiveThermalResistance, "degC/W"),
  ]
}

function buildBuckSignals(
  preset: PowerCircuitPreset,
  phase: number,
): Readonly<Record<string, number>> {
  const duty = getValue(preset, "duty") / 100
  const metrics = buildBuckMetrics(preset)

  return {
    gate: phase < duty ? 1 : 0,
    switchNode: phase < duty ? getValue(preset, "vin") : 0,
    inductorCurrent: triangularCurrent(metrics[1]?.value ?? 0, metrics[2]?.value ?? 0, phase, duty),
  }
}

function buildBoostSignals(
  preset: PowerCircuitPreset,
  phase: number,
): Readonly<Record<string, number>> {
  const duty = getValue(preset, "duty") / 100
  const metrics = buildBoostMetrics(preset)

  return {
    gate: phase < duty ? 1 : 0,
    switchNode: phase < duty ? 0 : (metrics[0]?.value ?? 0),
    inductorCurrent: triangularCurrent(
      (metrics[1]?.value ?? 0) / (1 - duty),
      metrics[2]?.value ?? 0,
      phase,
      duty,
    ),
  }
}

function buildBuckBoostSignals(
  preset: PowerCircuitPreset,
  phase: number,
): Readonly<Record<string, number>> {
  const duty = getValue(preset, "duty") / 100
  const outputVoltage = buildBuckBoostMetrics(preset)[0]?.value ?? 0

  return {
    gate: phase < duty ? 1 : 0,
    switchNode: phase < duty ? 0 : outputVoltage,
    outputVoltage,
  }
}

function buildInverterSignals(
  preset: PowerCircuitPreset,
  phase: number,
): Readonly<Record<string, number>> {
  const vdc = getValue(preset, "vdc")
  const modulation = getValue(preset, "modulation") / 100
  const reference = Math.sin(2 * Math.PI * phase)

  return {
    reference: roundValue(reference),
    vout: roundValue((vdc * modulation * reference) / 2),
    gateA: reference >= 0 ? 1 : -1,
  }
}

function buildMotorDriveSignals(
  preset: PowerCircuitPreset,
  phase: number,
): Readonly<Record<string, number>> {
  const duty = getValue(preset, "duty") / 100

  return {
    gate: phase < duty ? 1 : 0,
    armatureVoltage: phase < duty ? getValue(preset, "vbus") : 0,
    armatureCurrent: triangularCurrent(
      buildMotorDriveMetrics(preset)[1]?.value ?? 0,
      motorRipple(preset),
      phase,
      duty,
    ),
  }
}

function buildPfcSignals(
  preset: PowerCircuitPreset,
  phase: number,
): Readonly<Record<string, number>> {
  const sine = Math.sin(Math.PI * phase)

  return {
    lineVoltage: roundValue(getValue(preset, "vinRms") * Math.SQRT2 * sine),
    inputCurrent: roundValue((buildPfcMetrics(preset)[1]?.value ?? 0) * sine),
    busVoltage: roundValue(getValue(preset, "vbus") - 5 * Math.cos(2 * Math.PI * phase)),
  }
}

function buildThermalSignals(
  preset: PowerCircuitPreset,
  phase: number,
): Readonly<Record<string, number>> {
  const ambient = getValue(preset, "ambient")
  const airflow = getValue(preset, "airflow")
  const junction = buildThermalMetrics(preset)[1]?.value ?? ambient
  const caseFinal = ambient + (junction - ambient) * 0.65

  return {
    junctionTemp: roundValue(ambient + (junction - ambient) * exponentialRamp(phase, 3)),
    caseTemp: roundValue(ambient + (caseFinal - ambient) * exponentialRamp(phase, 2.4)),
    airflow: roundValue(airflow),
  }
}

function triangularCurrent(center: number, ripple: number, phase: number, duty: number): number {
  const halfRipple = ripple / 2

  if (phase < duty) {
    return roundValue(center - halfRipple + (ripple * phase) / Math.max(duty, 0.001))
  }

  return roundValue(center + halfRipple - (ripple * (phase - duty)) / Math.max(1 - duty, 0.001))
}

function motorRipple(preset: PowerCircuitPreset): number {
  const vbus = getValue(preset, "vbus")
  const duty = getValue(preset, "duty") / 100
  const backEmf = getValue(preset, "bemf")
  const armatureL = getValue(preset, "armatureL")
  const fswKhz = preset.waveform.switchingFrequencyHz / 1000

  return roundValue(((vbus - backEmf) * duty * 1000) / (armatureL * fswKhz))
}

function exponentialRamp(phase: number, exponent: number): number {
  const numerator = 1 - Math.exp(-exponent * phase)
  const denominator = 1 - Math.exp(-exponent)

  return denominator === 0 ? 0 : numerator / denominator
}

function metric(label: string, value: number, unit: string): PowerMetric {
  return { label, value: roundValue(value), unit }
}

function getValue(preset: PowerCircuitPreset, componentId: string): number {
  return preset.components.find((component) => component.id === componentId)?.value ?? 0
}

function formatComponentLabel(component: PowerComponentSpec): string {
  return `${component.label} ${component.value.toFixed(2)} ${component.unit}`
}

function roundValue(value: number): number {
  return Math.round(value * 1000) / 1000
}
