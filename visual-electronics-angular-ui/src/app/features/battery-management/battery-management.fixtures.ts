import {
  BATTERY_MANAGEMENT_PRESETS,
  type BatteryManagementPreset,
} from "./battery-management.models"

export interface BatteryMetricFixture {
  readonly label: string
  readonly value: number
  readonly unit: string
}

export interface BatteryWaveformCheckpoint {
  readonly sampleIndex: number
  readonly expectedSignals: Readonly<Record<string, number>>
}

export interface BatteryParityFixture {
  readonly presetId: string
  readonly expectedMetrics: readonly BatteryMetricFixture[]
  readonly waveformSampleCount: number
  readonly waveformDurationMs: number
  readonly waveformCheckpoints: readonly BatteryWaveformCheckpoint[]
}

export interface BatteryManagementParityPack {
  readonly formatVersion: "phase-11-battery-management-v1"
  readonly domain: "battery-management"
  readonly generatedAt: string
  readonly presets: readonly BatteryManagementPreset[]
  readonly fixtures: readonly BatteryParityFixture[]
}

export interface IndexedBatteryManagementParityPack {
  readonly parityPack: BatteryManagementParityPack
  readonly presetsById: ReadonlyMap<string, BatteryManagementPreset>
  readonly fixturesByPresetId: ReadonlyMap<string, BatteryParityFixture>
}

export const BATTERY_MANAGEMENT_PARITY_FIXTURES: readonly BatteryParityFixture[] = [
  {
    presetId: "cell-monitoring-baseline",
    expectedMetrics: [
      { label: "Pack Voltage", value: 11.75, unit: "V" },
      { label: "Cell Delta", value: 0.07, unit: "V" },
      { label: "Shunt Drop", value: 0.054, unit: "V" },
      { label: "Pack Power", value: 211.5, unit: "W" },
    ],
    waveformSampleCount: 9,
    waveformDurationMs: 40,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { cellMax: 3.95, cellMin: 3.88, packCurrent: 18 } },
      { sampleIndex: 4, expectedSignals: { cellMax: 3.945, cellMin: 3.877, packCurrent: 20 } },
      { sampleIndex: 8, expectedSignals: { cellMax: 3.94, cellMin: 3.874, packCurrent: 18 } },
    ],
  },
  {
    presetId: "passive-balancing-pack",
    expectedMetrics: [
      { label: "Cell Delta", value: 0.14, unit: "V" },
      { label: "Bleed Power", value: 1.045, unit: "W" },
      { label: "Average Cell Voltage", value: 4.11, unit: "V" },
      { label: "Pack SOC", value: 92, unit: "%" },
    ],
    waveformSampleCount: 9,
    waveformDurationMs: 120,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { highCell: 4.18, lowCell: 4.04, bleedCurrent: 0.25 } },
      { sampleIndex: 4, expectedSignals: { highCell: 4.15, lowCell: 4.05, bleedCurrent: 0.25 } },
      { sampleIndex: 8, expectedSignals: { highCell: 4.12, lowCell: 4.06, bleedCurrent: 0.1 } },
    ],
  },
  {
    presetId: "active-balancing-transfer",
    expectedMetrics: [
      { label: "Cell Delta", value: 0.18, unit: "V" },
      { label: "Transfer Power", value: 4.746, unit: "W" },
      { label: "Balancing Efficiency", value: 96, unit: "%" },
      { label: "Equalization Rate", value: 50.4, unit: "mV/min" },
    ],
    waveformSampleCount: 9,
    waveformDurationMs: 80,
    waveformCheckpoints: [
      {
        sampleIndex: 0,
        expectedSignals: { donorCell: 4.12, receiverCell: 3.94, transferCurrent: 1.2 },
      },
      {
        sampleIndex: 4,
        expectedSignals: { donorCell: 4.095, receiverCell: 3.975, transferCurrent: 0.84 },
      },
      {
        sampleIndex: 8,
        expectedSignals: { donorCell: 4.07, receiverCell: 4.01, transferCurrent: 1.2 },
      },
    ],
  },
  {
    presetId: "pack-protection-trip",
    expectedMetrics: [
      { label: "Overcurrent Margin", value: -20, unit: "A" },
      { label: "Thermal Margin", value: 7, unit: "degC" },
      { label: "Fault Latched", value: 1, unit: "ratio" },
      { label: "Switch Loss", value: 49, unit: "W" },
    ],
    waveformSampleCount: 9,
    waveformDurationMs: 20,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { faultCurrent: 140, currentLimit: 120, gateState: 1 } },
      { sampleIndex: 4, expectedSignals: { faultCurrent: 9, currentLimit: 120, gateState: 0 } },
      { sampleIndex: 8, expectedSignals: { faultCurrent: 0, currentLimit: 120, gateState: 0 } },
    ],
  },
  {
    presetId: "soc-estimation-drive-cycle",
    expectedMetrics: [
      { label: "Remaining Charge", value: 55.76, unit: "Ah" },
      { label: "Remaining Energy", value: 2877.216, unit: "Wh" },
      { label: "Estimated Runtime", value: 1.328, unit: "h" },
      { label: "Pack Temperature", value: 31, unit: "degC" },
    ],
    waveformSampleCount: 9,
    waveformDurationMs: 60000,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { soc: 68, packCurrent: 29.4, packVoltage: 51.6 } },
      { sampleIndex: 4, expectedSignals: { soc: 66, packCurrent: 42, packVoltage: 50.7 } },
      { sampleIndex: 8, expectedSignals: { soc: 64, packCurrent: 29.4, packVoltage: 49.8 } },
    ],
  },
  {
    presetId: "thermal-derating-charge",
    expectedMetrics: [
      { label: "Thermal Margin", value: 11, unit: "degC" },
      { label: "Cooling Factor", value: 1.175, unit: "ratio" },
      { label: "Derated Current Limit", value: 31.02, unit: "A" },
      { label: "Charge Power", value: 1675.08, unit: "W" },
    ],
    waveformSampleCount: 9,
    waveformDurationMs: 120000,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { temperature: 44, currentLimit: 48, chargeCurrent: 48 } },
      {
        sampleIndex: 4,
        expectedSignals: { temperature: 50.215, currentLimit: 39.51, chargeCurrent: 39.51 },
      },
      {
        sampleIndex: 8,
        expectedSignals: { temperature: 51.602, currentLimit: 31.02, chargeCurrent: 31.02 },
      },
    ],
  },
]

export function createBatteryManagementParityPack(): BatteryManagementParityPack {
  return {
    formatVersion: "phase-11-battery-management-v1",
    domain: "battery-management",
    generatedAt: "2026-06-06T00:00:00.000Z",
    presets: BATTERY_MANAGEMENT_PRESETS,
    fixtures: BATTERY_MANAGEMENT_PARITY_FIXTURES,
  }
}

export function serializeBatteryManagementParityPack(
  parityPack: BatteryManagementParityPack,
): string {
  validateBatteryManagementParityPack(parityPack)
  return JSON.stringify(parityPack, null, 2)
}

export function parseBatteryManagementParityPack(
  serializedParityPack: string,
): BatteryManagementParityPack {
  const parsedValue: unknown = JSON.parse(serializedParityPack)
  validateBatteryManagementParityPack(parsedValue)
  return parsedValue
}

export function indexBatteryManagementParityPack(
  parityPack: BatteryManagementParityPack,
): IndexedBatteryManagementParityPack {
  validateBatteryManagementParityPack(parityPack)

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

function validateBatteryManagementParityPack(
  parityPack: unknown,
): asserts parityPack is BatteryManagementParityPack {
  if (!isRecord(parityPack)) {
    throw new Error("Parity pack must be an object.")
  }

  if (parityPack["formatVersion"] !== "phase-11-battery-management-v1") {
    throw new TypeError("Parity pack formatVersion must be phase-11-battery-management-v1.")
  }

  if (parityPack["domain"] !== "battery-management") {
    throw new TypeError("Parity pack domain must be battery-management.")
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

  ;(parityPack["fixtures"] as readonly BatteryParityFixture[]).forEach((fixture) => {
    if (!presetIds.has(fixture.presetId)) {
      throw new Error(`Parity fixture presetId ${fixture.presetId} is missing from presets.`)
    }
  })
}

function validateFixture(fixture: unknown): asserts fixture is BatteryParityFixture {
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
    typeof fixture["waveformDurationMs"] !== "number"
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
