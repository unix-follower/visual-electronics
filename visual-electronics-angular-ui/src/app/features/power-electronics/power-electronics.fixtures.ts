import { POWER_ELECTRONICS_PRESETS, type PowerCircuitPreset } from "./power-electronics.models"

export interface PowerMetricFixture {
  readonly label: string
  readonly value: number
  readonly unit: string
}

export interface PowerWaveformCheckpoint {
  readonly sampleIndex: number
  readonly expectedSignals: Readonly<Record<string, number>>
}

export interface PowerParityFixture {
  readonly presetId: string
  readonly expectedMetrics: readonly PowerMetricFixture[]
  readonly waveformSampleCount: number
  readonly waveformDurationUs: number
  readonly waveformCheckpoints: readonly PowerWaveformCheckpoint[]
}

export interface PowerParityPack {
  readonly formatVersion: "phase-9-power-electronics-v1"
  readonly domain: "power-electronics"
  readonly generatedAt: string
  readonly presets: readonly PowerCircuitPreset[]
  readonly fixtures: readonly PowerParityFixture[]
}

export interface IndexedPowerParityPack {
  readonly parityPack: PowerParityPack
  readonly presetsById: ReadonlyMap<string, PowerCircuitPreset>
  readonly fixturesByPresetId: ReadonlyMap<string, PowerParityFixture>
}

export const POWER_ELECTRONICS_PARITY_FIXTURES: readonly PowerParityFixture[] = [
  {
    presetId: "buck-converter-basics",
    expectedMetrics: [
      { label: "Output Voltage", value: 12, unit: "V" },
      { label: "Load Current", value: 2, unit: "A" },
      { label: "Inductor Ripple", value: 1.364, unit: "A" },
      { label: "Efficiency", value: 94.318, unit: "%" },
    ],
    waveformSampleCount: 11,
    waveformDurationUs: 5,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { gate: 1, switchNode: 24, inductorCurrent: 1.318 } },
      { sampleIndex: 5, expectedSignals: { gate: 0, switchNode: 0, inductorCurrent: 2.682 } },
      { sampleIndex: 10, expectedSignals: { gate: 0, switchNode: 0, inductorCurrent: 1.318 } },
    ],
  },
  {
    presetId: "boost-converter-basics",
    expectedMetrics: [
      { label: "Output Voltage", value: 26.667, unit: "V" },
      { label: "Load Current", value: 1.111, unit: "A" },
      { label: "Inductor Ripple", value: 1.333, unit: "A" },
      { label: "Efficiency", value: 92.967, unit: "%" },
    ],
    waveformSampleCount: 11,
    waveformDurationUs: 6.667,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { gate: 1, switchNode: 0, inductorCurrent: 1.802 } },
      { sampleIndex: 5, expectedSignals: { gate: 1, switchNode: 0, inductorCurrent: 3.014 } },
      { sampleIndex: 10, expectedSignals: { gate: 0, switchNode: 26.667, inductorCurrent: 1.802 } },
    ],
  },
  {
    presetId: "buck-boost-converter",
    expectedMetrics: [
      { label: "Output Voltage", value: -12, unit: "V" },
      { label: "Load Current", value: 1, unit: "A" },
      { label: "Inductor Ripple", value: 1.481, unit: "A" },
      { label: "Efficiency", value: 91.981, unit: "%" },
    ],
    waveformSampleCount: 11,
    waveformDurationUs: 5.556,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { gate: 1, switchNode: 0, outputVoltage: -12 } },
      { sampleIndex: 4, expectedSignals: { gate: 0, switchNode: -12, outputVoltage: -12 } },
      { sampleIndex: 10, expectedSignals: { gate: 0, switchNode: -12, outputVoltage: -12 } },
    ],
  },
  {
    presetId: "single-phase-inverter",
    expectedMetrics: [
      { label: "Fundamental RMS", value: 13.576, unit: "V" },
      { label: "Load Current RMS", value: 1.697, unit: "A" },
      { label: "THD", value: 10.4, unit: "%" },
      { label: "Efficiency", value: 95.2, unit: "%" },
    ],
    waveformSampleCount: 9,
    waveformDurationUs: 20000,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { reference: 0, vout: 0, gateA: 1 } },
      { sampleIndex: 2, expectedSignals: { reference: 1, vout: 19.2, gateA: 1 } },
      { sampleIndex: 6, expectedSignals: { reference: -1, vout: -19.2, gateA: -1 } },
    ],
  },
  {
    presetId: "motor-drive-pwm",
    expectedMetrics: [
      { label: "Average Armature Voltage", value: 23.4, unit: "V" },
      { label: "Motor Current", value: 2.25, unit: "A" },
      { label: "Estimated Speed", value: 720, unit: "rpm" },
      { label: "Copper Loss", value: 12.15, unit: "W" },
    ],
    waveformSampleCount: 11,
    waveformDurationUs: 25,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { gate: 1, armatureVoltage: 36, armatureCurrent: 1.275 } },
      { sampleIndex: 5, expectedSignals: { gate: 1, armatureVoltage: 36, armatureCurrent: 2.775 } },
      { sampleIndex: 10, expectedSignals: { gate: 0, armatureVoltage: 0, armatureCurrent: 1.275 } },
    ],
  },
  {
    presetId: "pfc-boost-stage",
    expectedMetrics: [
      { label: "Bus Voltage", value: 400, unit: "V" },
      { label: "Input Current RMS", value: 2.621, unit: "A" },
      { label: "Power Factor", value: 0.99, unit: "ratio" },
      { label: "Efficiency", value: 95.4, unit: "%" },
    ],
    waveformSampleCount: 9,
    waveformDurationUs: 8333,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { lineVoltage: 0, inputCurrent: 0, busVoltage: 395 } },
      {
        sampleIndex: 4,
        expectedSignals: { lineVoltage: 169.706, inputCurrent: 2.621, busVoltage: 405 },
      },
      { sampleIndex: 8, expectedSignals: { lineVoltage: 0, inputCurrent: 0, busVoltage: 395 } },
    ],
  },
  {
    presetId: "thermal-design-power-stage",
    expectedMetrics: [
      { label: "Power Loss", value: 18, unit: "W" },
      { label: "Junction Temperature", value: 75.5, unit: "degC" },
      { label: "Margin To Limit", value: 49.5, unit: "degC" },
      { label: "Effective Thermal Resistance", value: 2.25, unit: "degC/W" },
    ],
    waveformSampleCount: 11,
    waveformDurationUs: 10000,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { junctionTemp: 35, caseTemp: 35, airflow: 20 } },
      { sampleIndex: 5, expectedSignals: { junctionTemp: 68.112, caseTemp: 55.231, airflow: 20 } },
      { sampleIndex: 10, expectedSignals: { junctionTemp: 75.5, caseTemp: 61.325, airflow: 20 } },
    ],
  },
]

export function createPowerElectronicsParityPack(): PowerParityPack {
  return {
    formatVersion: "phase-9-power-electronics-v1",
    domain: "power-electronics",
    generatedAt: "2026-06-05T00:00:00.000Z",
    presets: POWER_ELECTRONICS_PRESETS,
    fixtures: POWER_ELECTRONICS_PARITY_FIXTURES,
  }
}

export function serializePowerElectronicsParityPack(parityPack: PowerParityPack): string {
  validatePowerElectronicsParityPack(parityPack)

  return JSON.stringify(parityPack, null, 2)
}

export function parsePowerElectronicsParityPack(serializedParityPack: string): PowerParityPack {
  const parsedValue: unknown = JSON.parse(serializedParityPack)

  validatePowerElectronicsParityPack(parsedValue)

  return parsedValue
}

export function indexPowerElectronicsParityPack(
  parityPack: PowerParityPack,
): IndexedPowerParityPack {
  validatePowerElectronicsParityPack(parityPack)

  const presetsById = new Map(parityPack.presets.map((preset) => [preset.id, preset]))
  const fixturesByPresetId = new Map(
    parityPack.fixtures.map((fixture) => {
      if (!presetsById.has(fixture.presetId)) {
        throw new Error(`Parity fixture presetId ${fixture.presetId} is missing from presets.`)
      }

      return [fixture.presetId, fixture] as const
    }),
  )

  return {
    parityPack,
    presetsById,
    fixturesByPresetId,
  }
}

function validatePowerElectronicsParityPack(
  parityPack: unknown,
): asserts parityPack is PowerParityPack {
  if (!isRecord(parityPack)) {
    throw new Error("Parity pack must be an object.")
  }

  if (parityPack["formatVersion"] !== "phase-9-power-electronics-v1") {
    throw new TypeError("Parity pack formatVersion must be phase-9-power-electronics-v1.")
  }

  if (parityPack["domain"] !== "power-electronics") {
    throw new TypeError("Parity pack domain must be power-electronics.")
  }

  if (typeof parityPack["generatedAt"] !== "string") {
    throw new TypeError("Parity pack generatedAt must be a string.")
  }

  if (!Array.isArray(parityPack["presets"])) {
    throw new TypeError("Parity pack presets must be an array.")
  }

  if (!Array.isArray(parityPack["fixtures"])) {
    throw new TypeError("Parity pack fixtures must be an array.")
  }

  const presetIds = new Set(
    (parityPack["presets"] as readonly unknown[])
      .filter((preset): preset is Record<string, unknown> => isRecord(preset))
      .map((preset) => preset["id"])
      .filter((presetId): presetId is string => typeof presetId === "string"),
  )

  ;(parityPack["fixtures"] as readonly unknown[]).forEach((fixture) => validateFixture(fixture))

  ;(parityPack["fixtures"] as readonly PowerParityFixture[]).forEach((fixture) => {
    if (!presetIds.has(fixture.presetId)) {
      throw new Error(`Parity fixture presetId ${fixture.presetId} is missing from presets.`)
    }
  })
}

function validateFixture(fixture: unknown): asserts fixture is PowerParityFixture {
  if (!isRecord(fixture)) {
    throw new TypeError("Parity fixture must be an object.")
  }

  if (typeof fixture["presetId"] !== "string") {
    throw new TypeError("Parity fixture presetId must be a string.")
  }

  if (!Array.isArray(fixture["expectedMetrics"])) {
    throw new TypeError(`Parity fixture ${fixture["presetId"]} must include expectedMetrics.`)
  }

  if (
    typeof fixture["waveformSampleCount"] !== "number" ||
    typeof fixture["waveformDurationUs"] !== "number"
  ) {
    throw new TypeError(
      `Parity fixture ${fixture["presetId"]} must include numeric waveform settings.`,
    )
  }

  if (!Array.isArray(fixture["waveformCheckpoints"])) {
    throw new TypeError(`Parity fixture ${fixture["presetId"]} must include waveform checkpoints.`)
  }
}

function isRecord(value: unknown): value is Record<string, unknown> {
  return typeof value === "object" && value !== null
}
