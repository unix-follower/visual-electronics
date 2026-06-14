export type UsageFrequency = "daily" | "weekly"

export type RendererKind = "webgpu" | "canvas2d"

export interface RendererStatus {
  readonly preferred: RendererKind
  readonly active: RendererKind
  readonly available: readonly RendererKind[]
  readonly summary: string
}

export type BatteryAnalysisFocus =
  | "monitoring"
  | "balancing"
  | "protection"
  | "state-estimation"
  | "thermal-management"

export type BatteryPrimitiveKind =
  | "pack"
  | "controller"
  | "sensor"
  | "balancer"
  | "switch"
  | "thermal"
  | "label"

export interface BatteryScenePrimitive {
  readonly id: string
  readonly kind: BatteryPrimitiveKind
  readonly x: number
  readonly y: number
  readonly x2?: number
  readonly y2?: number
  readonly label?: string
  readonly componentId?: string
}

export type BatteryComponentKind =
  | "voltage"
  | "current"
  | "temperature"
  | "resistance"
  | "capacity"
  | "state-of-charge"
  | "balance-current"
  | "threshold"
  | "ratio"

export type BatteryUnit = "V" | "A" | "degC" | "mOhm" | "Ah" | "%" | "ratio"

export interface BatteryComponentSpec {
  readonly id: string
  readonly label: string
  readonly kind: BatteryComponentKind
  readonly value: number
  readonly unit: BatteryUnit
}

export interface BatteryMetric {
  readonly label: string
  readonly value: number
  readonly unit: string
}

export interface BatteryWaveformProfile {
  readonly type:
    | "cell-monitoring"
    | "passive-balancing"
    | "active-balancing"
    | "pack-protection"
    | "soc-estimation"
    | "thermal-derating"
  readonly signalOrder: readonly string[]
  readonly sampleRateHz: number
}

export interface BatteryManagementPreset {
  readonly id: string
  readonly title: string
  readonly summary: string
  readonly usageFrequency: UsageFrequency
  readonly analysisFocus: BatteryAnalysisFocus
  readonly components: readonly BatteryComponentSpec[]
  readonly scene: readonly BatteryScenePrimitive[]
  readonly learningGoals: readonly string[]
  readonly waveform: BatteryWaveformProfile
}

export interface BatteryWaveformSample {
  readonly timeMs: number
  readonly signals: Readonly<Record<string, number>>
}

const DEFAULT_WAVEFORM_DURATION_MS = 40

export const BATTERY_MANAGEMENT_PRESETS: readonly BatteryManagementPreset[] = [
  {
    id: "cell-monitoring-baseline",
    title: "Cell Monitoring Baseline",
    summary: "Daily pack-health baseline for cell spread, shunt sensing, and power tracking.",
    usageFrequency: "daily",
    analysisFocus: "monitoring",
    components: [
      { id: "cell1", label: "Cell 1", kind: "voltage", value: 3.95, unit: "V" },
      { id: "cell2", label: "Cell 2", kind: "voltage", value: 3.92, unit: "V" },
      { id: "cell3", label: "Cell 3", kind: "voltage", value: 3.88, unit: "V" },
      { id: "packCurrent", label: "Pack current", kind: "current", value: 18, unit: "A" },
      { id: "shunt", label: "Shunt", kind: "resistance", value: 3, unit: "mOhm" },
      { id: "temp", label: "Sensor temp", kind: "temperature", value: 29, unit: "degC" },
    ],
    scene: [
      { id: "pack", kind: "pack", x: 28, y: 96, label: "Cell 1 3.95 V", componentId: "cell1" },
      {
        id: "sensor",
        kind: "sensor",
        x: 172,
        y: 74,
        label: "Pack current 18.00 A",
        componentId: "packCurrent",
      },
      {
        id: "sense",
        kind: "sensor",
        x: 304,
        y: 96,
        label: "Shunt 3.00 mOhm",
        componentId: "shunt",
      },
      {
        id: "thermal",
        kind: "thermal",
        x: 430,
        y: 96,
        label: "Sensor temp 29.00 degC",
        componentId: "temp",
      },
      {
        id: "label",
        kind: "label",
        x: 24,
        y: 28,
        label:
          "Monitor cell spread, pack current, and shunt-based power flow in one baseline view.",
      },
    ],
    learningGoals: [
      "Relate cell spread to balancing urgency.",
      "Estimate shunt drop directly from pack current and sense resistance.",
      "Use pack voltage and current together for fast power checks.",
    ],
    waveform: {
      type: "cell-monitoring",
      signalOrder: ["cellMax", "cellMin", "packCurrent"],
      sampleRateHz: 200,
    },
  },
  {
    id: "passive-balancing-pack",
    title: "Passive Balancing Pack",
    summary:
      "Daily balancing scenario for bleed current, hottest cell voltage, and average pack recovery.",
    usageFrequency: "daily",
    analysisFocus: "balancing",
    components: [
      { id: "cellHigh", label: "High cell", kind: "voltage", value: 4.18, unit: "V" },
      { id: "cellLow", label: "Low cell", kind: "voltage", value: 4.04, unit: "V" },
      {
        id: "bleedCurrent",
        label: "Bleed current",
        kind: "balance-current",
        value: 0.25,
        unit: "A",
      },
      { id: "balanceSoc", label: "Pack SOC", kind: "state-of-charge", value: 92, unit: "%" },
    ],
    scene: [
      {
        id: "pack",
        kind: "pack",
        x: 28,
        y: 96,
        label: "High cell 4.18 V",
        componentId: "cellHigh",
      },
      {
        id: "balancer",
        kind: "balancer",
        x: 180,
        y: 74,
        label: "Bleed current 0.25 A",
        componentId: "bleedCurrent",
      },
      {
        id: "monitor",
        kind: "sensor",
        x: 312,
        y: 96,
        label: "Low cell 4.04 V",
        componentId: "cellLow",
      },
      {
        id: "status",
        kind: "controller",
        x: 430,
        y: 96,
        label: "Pack SOC 92.00 %",
        componentId: "balanceSoc",
      },
      {
        id: "label",
        kind: "label",
        x: 24,
        y: 28,
        label: "Passive balancing trades heat in the bleed path for lower cell-voltage spread.",
      },
    ],
    learningGoals: [
      "Connect cell spread to bleed duration.",
      "Estimate dissipated balancing power from cell voltage and bleed current.",
      "See how balancing holds high state-of-charge packs near the charger ceiling.",
    ],
    waveform: {
      type: "passive-balancing",
      signalOrder: ["highCell", "lowCell", "bleedCurrent"],
      sampleRateHz: 50,
    },
  },
  {
    id: "active-balancing-transfer",
    title: "Active Balancing Transfer",
    summary:
      "Weekly energy-transfer scenario for moving charge between cells with lower loss than passive bleed.",
    usageFrequency: "weekly",
    analysisFocus: "balancing",
    components: [
      { id: "donorCell", label: "Donor cell", kind: "voltage", value: 4.12, unit: "V" },
      { id: "receiverCell", label: "Receiver cell", kind: "voltage", value: 3.94, unit: "V" },
      {
        id: "transferCurrent",
        label: "Transfer current",
        kind: "balance-current",
        value: 1.2,
        unit: "A",
      },
      {
        id: "transferEfficiency",
        label: "Transfer efficiency",
        kind: "ratio",
        value: 96,
        unit: "%",
      },
    ],
    scene: [
      {
        id: "donor",
        kind: "pack",
        x: 28,
        y: 96,
        label: "Donor cell 4.12 V",
        componentId: "donorCell",
      },
      {
        id: "controller",
        kind: "controller",
        x: 180,
        y: 74,
        label: "Transfer current 1.20 A",
        componentId: "transferCurrent",
      },
      {
        id: "receiver",
        kind: "pack",
        x: 312,
        y: 96,
        label: "Receiver cell 3.94 V",
        componentId: "receiverCell",
      },
      {
        id: "balancer",
        kind: "balancer",
        x: 430,
        y: 96,
        label: "Transfer efficiency 96.00 %",
        componentId: "transferEfficiency",
      },
      {
        id: "label",
        kind: "label",
        x: 24,
        y: 28,
        label: "Active balancing moves energy instead of burning it across a resistor.",
      },
    ],
    learningGoals: [
      "Compare transfer power against cell-voltage spread.",
      "Estimate equalization speed from transfer current.",
      "See why efficiency matters more as pack energy grows.",
    ],
    waveform: {
      type: "active-balancing",
      signalOrder: ["donorCell", "receiverCell", "transferCurrent"],
      sampleRateHz: 100,
    },
  },
  {
    id: "pack-protection-trip",
    title: "Pack Protection Trip",
    summary:
      "Daily fault-management scenario for overcurrent response, MOSFET temperature margin, and latch state.",
    usageFrequency: "daily",
    analysisFocus: "protection",
    components: [
      { id: "packVoltage", label: "Pack voltage", kind: "voltage", value: 52, unit: "V" },
      { id: "packCurrent", label: "Fault current", kind: "current", value: 140, unit: "A" },
      { id: "tripCurrent", label: "Trip current", kind: "threshold", value: 120, unit: "A" },
      { id: "mosfetTemp", label: "MOSFET temp", kind: "temperature", value: 88, unit: "degC" },
      { id: "tempLimit", label: "Temp limit", kind: "threshold", value: 95, unit: "degC" },
      { id: "fetRds", label: "FET Rds(on)", kind: "resistance", value: 2.5, unit: "mOhm" },
    ],
    scene: [
      {
        id: "pack",
        kind: "pack",
        x: 28,
        y: 96,
        label: "Pack voltage 52.00 V",
        componentId: "packVoltage",
      },
      {
        id: "sensor",
        kind: "sensor",
        x: 180,
        y: 74,
        label: "Fault current 140.00 A",
        componentId: "packCurrent",
      },
      {
        id: "switch",
        kind: "switch",
        x: 312,
        y: 96,
        label: "Trip current 120.00 A",
        componentId: "tripCurrent",
      },
      {
        id: "thermal",
        kind: "thermal",
        x: 430,
        y: 96,
        label: "MOSFET temp 88.00 degC",
        componentId: "mosfetTemp",
      },
      {
        id: "label",
        kind: "label",
        x: 24,
        y: 28,
        label:
          "Protection logic must react before overcurrent and device heating consume the safety margin.",
      },
    ],
    learningGoals: [
      "Compare measured current against the programmed trip point.",
      "Estimate conduction loss in the protection FET path.",
      "Use thermal margin to judge whether a fault is survivable.",
    ],
    waveform: {
      type: "pack-protection",
      signalOrder: ["faultCurrent", "currentLimit", "gateState"],
      sampleRateHz: 500,
    },
  },
  {
    id: "soc-estimation-drive-cycle",
    title: "SOC Estimation Drive Cycle",
    summary:
      "Weekly state-estimation scenario for remaining charge, remaining energy, and runtime under load.",
    usageFrequency: "weekly",
    analysisFocus: "state-estimation",
    components: [
      { id: "packVoltage", label: "Pack voltage", kind: "voltage", value: 51.6, unit: "V" },
      { id: "driveCurrent", label: "Drive current", kind: "current", value: 42, unit: "A" },
      { id: "capacity", label: "Usable capacity", kind: "capacity", value: 82, unit: "Ah" },
      { id: "soc", label: "Estimated SOC", kind: "state-of-charge", value: 68, unit: "%" },
      { id: "temp", label: "Pack temp", kind: "temperature", value: 31, unit: "degC" },
    ],
    scene: [
      {
        id: "pack",
        kind: "pack",
        x: 28,
        y: 96,
        label: "Pack voltage 51.60 V",
        componentId: "packVoltage",
      },
      {
        id: "controller",
        kind: "controller",
        x: 180,
        y: 74,
        label: "Estimated SOC 68.00 %",
        componentId: "soc",
      },
      {
        id: "sensor",
        kind: "sensor",
        x: 312,
        y: 96,
        label: "Drive current 42.00 A",
        componentId: "driveCurrent",
      },
      {
        id: "thermal",
        kind: "thermal",
        x: 430,
        y: 96,
        label: "Pack temp 31.00 degC",
        componentId: "temp",
      },
      {
        id: "label",
        kind: "label",
        x: 24,
        y: 28,
        label:
          "SOC estimation combines pack voltage, current draw, and usable capacity into runtime decisions.",
      },
    ],
    learningGoals: [
      "Convert state-of-charge into remaining amp-hours and watt-hours.",
      "Estimate runtime from current draw and remaining charge.",
      "Keep temperature in view when validating model trust.",
    ],
    waveform: {
      type: "soc-estimation",
      signalOrder: ["soc", "packCurrent", "packVoltage"],
      sampleRateHz: 10,
    },
  },
  {
    id: "thermal-derating-charge",
    title: "Thermal Derating During Charge",
    summary:
      "Weekly thermal-management scenario for charger current limiting as pack temperature approaches its ceiling.",
    usageFrequency: "weekly",
    analysisFocus: "thermal-management",
    components: [
      { id: "packVoltage", label: "Pack voltage", kind: "voltage", value: 54, unit: "V" },
      { id: "chargeCurrent", label: "Requested current", kind: "current", value: 48, unit: "A" },
      { id: "packTemp", label: "Pack temp", kind: "temperature", value: 44, unit: "degC" },
      { id: "tempLimit", label: "Temp limit", kind: "threshold", value: 55, unit: "degC" },
      { id: "airflow", label: "Airflow assist", kind: "ratio", value: 35, unit: "%" },
    ],
    scene: [
      {
        id: "pack",
        kind: "pack",
        x: 28,
        y: 96,
        label: "Pack voltage 54.00 V",
        componentId: "packVoltage",
      },
      {
        id: "controller",
        kind: "controller",
        x: 180,
        y: 74,
        label: "Requested current 48.00 A",
        componentId: "chargeCurrent",
      },
      {
        id: "thermal",
        kind: "thermal",
        x: 312,
        y: 96,
        label: "Pack temp 44.00 degC",
        componentId: "packTemp",
      },
      {
        id: "cooling",
        kind: "sensor",
        x: 430,
        y: 96,
        label: "Airflow assist 35.00 %",
        componentId: "airflow",
      },
      {
        id: "label",
        kind: "label",
        x: 24,
        y: 28,
        label:
          "Thermal derating prevents aggressive charge current from pushing cells into a narrow hot-zone limit.",
      },
    ],
    learningGoals: [
      "Compute thermal margin before deciding on charge current.",
      "See how airflow support lifts the allowed current ceiling.",
      "Estimate charge-power loss when derating activates.",
    ],
    waveform: {
      type: "thermal-derating",
      signalOrder: ["temperature", "currentLimit", "chargeCurrent"],
      sampleRateHz: 5,
    },
  },
]

export function calculateMetrics(preset: BatteryManagementPreset): readonly BatteryMetric[] {
  switch (preset.id) {
    case "cell-monitoring-baseline":
      return buildCellMonitoringMetrics(preset)
    case "passive-balancing-pack":
      return buildPassiveBalancingMetrics(preset)
    case "active-balancing-transfer":
      return buildActiveBalancingMetrics(preset)
    case "pack-protection-trip":
      return buildProtectionMetrics(preset)
    case "soc-estimation-drive-cycle":
      return buildSocMetrics(preset)
    case "thermal-derating-charge":
      return buildThermalDeratingMetrics(preset)
    default:
      return []
  }
}

export function generateWaveformSamples(
  preset: BatteryManagementPreset,
  durationMs = DEFAULT_WAVEFORM_DURATION_MS,
  sampleCount = 9,
): readonly BatteryWaveformSample[] {
  const safeSampleCount = Math.max(2, Math.floor(sampleCount))
  const safeDurationMs = Math.max(1, durationMs)

  return Array.from({ length: safeSampleCount }, (_, index) => {
    const phase = index / (safeSampleCount - 1)

    return {
      timeMs: roundValue(safeDurationMs * phase),
      signals: buildWaveformSignals(preset, phase),
    }
  })
}

export function buildWorkingCircuit(
  preset: BatteryManagementPreset,
  componentValues: Readonly<Record<string, number>>,
): BatteryManagementPreset {
  const components = preset.components.map((component) => {
    const overrideValue = componentValues[component.id]
    const value =
      overrideValue === undefined
        ? component.value
        : sanitizeComponentValue(component, overrideValue)

    return {
      ...component,
      value,
    }
  })

  const componentsById = new Map(components.map((component) => [component.id, component]))
  const scene = preset.scene.map((primitive) => {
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
  })

  return {
    ...preset,
    components,
    scene,
  }
}

function buildCellMonitoringMetrics(preset: BatteryManagementPreset): readonly BatteryMetric[] {
  const cell1 = getComponentValue(preset, "cell1")
  const cell2 = getComponentValue(preset, "cell2")
  const cell3 = getComponentValue(preset, "cell3")
  const packCurrent = getComponentValue(preset, "packCurrent")
  const shunt = getComponentValue(preset, "shunt")
  const packVoltage = cell1 + cell2 + cell3

  return [
    buildMetric("Pack Voltage", packVoltage, "V"),
    buildMetric("Cell Delta", Math.max(cell1, cell2, cell3) - Math.min(cell1, cell2, cell3), "V"),
    buildMetric("Shunt Drop", (packCurrent * shunt) / 1000, "V"),
    buildMetric("Pack Power", packVoltage * packCurrent, "W"),
  ]
}

function buildPassiveBalancingMetrics(preset: BatteryManagementPreset): readonly BatteryMetric[] {
  const highCell = getComponentValue(preset, "cellHigh")
  const lowCell = getComponentValue(preset, "cellLow")
  const bleedCurrent = getComponentValue(preset, "bleedCurrent")
  const balanceSoc = getComponentValue(preset, "balanceSoc")

  return [
    buildMetric("Cell Delta", highCell - lowCell, "V"),
    buildMetric("Bleed Power", highCell * bleedCurrent, "W"),
    buildMetric("Average Cell Voltage", (highCell + lowCell) / 2, "V"),
    buildMetric("Pack SOC", balanceSoc, "%"),
  ]
}

function buildActiveBalancingMetrics(preset: BatteryManagementPreset): readonly BatteryMetric[] {
  const donorCell = getComponentValue(preset, "donorCell")
  const receiverCell = getComponentValue(preset, "receiverCell")
  const transferCurrent = getComponentValue(preset, "transferCurrent")
  const transferEfficiency = getComponentValue(preset, "transferEfficiency")

  return [
    buildMetric("Cell Delta", donorCell - receiverCell, "V"),
    buildMetric("Transfer Power", donorCell * transferCurrent * (transferEfficiency / 100), "W"),
    buildMetric("Balancing Efficiency", transferEfficiency, "%"),
    buildMetric("Equalization Rate", transferCurrent * 42, "mV/min"),
  ]
}

function buildProtectionMetrics(preset: BatteryManagementPreset): readonly BatteryMetric[] {
  const packCurrent = getComponentValue(preset, "packCurrent")
  const tripCurrent = getComponentValue(preset, "tripCurrent")
  const mosfetTemp = getComponentValue(preset, "mosfetTemp")
  const tempLimit = getComponentValue(preset, "tempLimit")
  const fetRds = getComponentValue(preset, "fetRds")

  return [
    buildMetric("Overcurrent Margin", tripCurrent - packCurrent, "A"),
    buildMetric("Thermal Margin", tempLimit - mosfetTemp, "degC"),
    buildMetric(
      "Fault Latched",
      packCurrent > tripCurrent || mosfetTemp > tempLimit ? 1 : 0,
      "ratio",
    ),
    buildMetric("Switch Loss", (packCurrent * packCurrent * fetRds) / 1000, "W"),
  ]
}

function buildSocMetrics(preset: BatteryManagementPreset): readonly BatteryMetric[] {
  const packVoltage = getComponentValue(preset, "packVoltage")
  const driveCurrent = getComponentValue(preset, "driveCurrent")
  const capacity = getComponentValue(preset, "capacity")
  const soc = getComponentValue(preset, "soc")
  const remainingCharge = capacity * (soc / 100)

  return [
    buildMetric("Remaining Charge", remainingCharge, "Ah"),
    buildMetric("Remaining Energy", remainingCharge * packVoltage, "Wh"),
    buildMetric("Estimated Runtime", remainingCharge / Math.max(driveCurrent, 0.1), "h"),
    buildMetric("Pack Temperature", getComponentValue(preset, "temp"), "degC"),
  ]
}

function buildThermalDeratingMetrics(preset: BatteryManagementPreset): readonly BatteryMetric[] {
  const packVoltage = getComponentValue(preset, "packVoltage")
  const requestedCurrent = getComponentValue(preset, "chargeCurrent")
  const packTemp = getComponentValue(preset, "packTemp")
  const tempLimit = getComponentValue(preset, "tempLimit")
  const airflow = getComponentValue(preset, "airflow")
  const coolingFactor = 1 + airflow / 200
  const thermalMargin = tempLimit - packTemp
  const deratedCurrent =
    requestedCurrent * clampValue((thermalMargin / 20) * coolingFactor, 0.35, 1)

  return [
    buildMetric("Thermal Margin", thermalMargin, "degC"),
    buildMetric("Cooling Factor", coolingFactor, "ratio"),
    buildMetric("Derated Current Limit", deratedCurrent, "A"),
    buildMetric("Charge Power", packVoltage * deratedCurrent, "W"),
  ]
}

function buildWaveformSignals(
  preset: BatteryManagementPreset,
  phase: number,
): Readonly<Record<string, number>> {
  switch (preset.waveform.type) {
    case "cell-monitoring": {
      const cells = ["cell1", "cell2", "cell3"].map((componentId) =>
        getComponentValue(preset, componentId),
      )
      return {
        cellMax: roundValue(Math.max(...cells) - 0.01 * phase),
        cellMin: roundValue(Math.min(...cells) - 0.006 * phase),
        packCurrent: roundValue(
          getComponentValue(preset, "packCurrent") + 2 * Math.sin(Math.PI * phase),
        ),
      }
    }
    case "passive-balancing":
      return {
        highCell: roundValue(getComponentValue(preset, "cellHigh") - 0.06 * phase),
        lowCell: roundValue(getComponentValue(preset, "cellLow") + 0.02 * phase),
        bleedCurrent: roundValue(
          getComponentValue(preset, "bleedCurrent") * (phase < 0.75 ? 1 : 0.4),
        ),
      }
    case "active-balancing":
      return {
        donorCell: roundValue(getComponentValue(preset, "donorCell") - 0.05 * phase),
        receiverCell: roundValue(getComponentValue(preset, "receiverCell") + 0.07 * phase),
        transferCurrent: roundValue(
          getComponentValue(preset, "transferCurrent") *
            (0.85 + 0.15 * Math.cos(2 * Math.PI * phase)),
        ),
      }
    case "pack-protection": {
      const gateState = phase < 0.375 ? 1 : 0
      const activeCurrent =
        gateState === 1
          ? getComponentValue(preset, "packCurrent") + 6 * Math.sin((Math.PI * phase) / 0.375)
          : 18 * (1 - phase)

      return {
        faultCurrent: roundValue(activeCurrent),
        currentLimit: roundValue(getComponentValue(preset, "tripCurrent")),
        gateState: roundValue(gateState),
      }
    }
    case "soc-estimation":
      return {
        soc: roundValue(getComponentValue(preset, "soc") - 4 * phase),
        packCurrent: roundValue(
          getComponentValue(preset, "driveCurrent") * (0.7 + 0.3 * Math.sin(Math.PI * phase)),
        ),
        packVoltage: roundValue(getComponentValue(preset, "packVoltage") - 1.8 * phase),
      }
    case "thermal-derating": {
      const requestedCurrent = getComponentValue(preset, "chargeCurrent")
      const currentLimit = requestedCurrent - (requestedCurrent - 31.02) * phase
      return {
        temperature: roundValue(
          getComponentValue(preset, "packTemp") + 8 * (1 - Math.exp(-3 * phase)),
        ),
        currentLimit: roundValue(currentLimit),
        chargeCurrent: roundValue(Math.min(requestedCurrent, currentLimit)),
      }
    }
    default:
      return {}
  }
}

function getComponentValue(preset: BatteryManagementPreset, componentId: string): number {
  return preset.components.find((component) => component.id === componentId)?.value ?? 0
}

function sanitizeComponentValue(component: BatteryComponentSpec, value: number): number {
  switch (component.kind) {
    case "temperature":
      return roundValue(clampValue(value, -20, 120))
    case "state-of-charge":
    case "ratio":
      return roundValue(clampValue(value, 0, 100))
    case "resistance":
    case "capacity":
    case "balance-current":
    case "current":
    case "threshold":
      return roundValue(Math.max(value, 0))
    case "voltage":
      return roundValue(Math.max(value, 0))
    default:
      return roundValue(value)
  }
}

function formatComponentLabel(component: BatteryComponentSpec): string {
  return `${component.label} ${component.value.toFixed(2)} ${component.unit}`
}

function buildMetric(label: string, value: number, unit: string): BatteryMetric {
  return {
    label,
    value: roundValue(value),
    unit,
  }
}

function roundValue(value: number): number {
  return Math.round(value * 1000) / 1000
}

function clampValue(value: number, minValue: number, maxValue: number): number {
  return Math.min(Math.max(value, minValue), maxValue)
}
