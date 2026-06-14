import { RF_MICROWAVE_PRESETS, type RfCircuitPreset } from "./rf-microwave.models"

export interface RfMetricFixture {
  readonly label: string
  readonly value: number
  readonly unit: string
}

export interface RfWaveformCheckpoint {
  readonly sampleIndex: number
  readonly expectedSignals: Readonly<Record<string, number>>
}

export interface RfSweepCheckpoint {
  readonly sampleIndex: number
  readonly expectedTraces: Readonly<Record<string, number>>
}

export interface RfParityFixture {
  readonly presetId: string
  readonly expectedMetrics: readonly RfMetricFixture[]
  readonly waveformSampleCount: number
  readonly waveformDurationNs: number
  readonly waveformCheckpoints: readonly RfWaveformCheckpoint[]
  readonly sweepSampleCount: number
  readonly sweepCheckpoints: readonly RfSweepCheckpoint[]
}

export interface RfParityPack {
  readonly formatVersion: "phase-7-rf-microwave-v1"
  readonly domain: "rf-microwave"
  readonly generatedAt: string
  readonly presets: readonly RfCircuitPreset[]
  readonly fixtures: readonly RfParityFixture[]
}

export interface IndexedRfParityPack {
  readonly parityPack: RfParityPack
  readonly presetsById: ReadonlyMap<string, RfCircuitPreset>
  readonly fixturesByPresetId: ReadonlyMap<string, RfParityFixture>
}

export const RF_MICROWAVE_PARITY_FIXTURES: readonly RfParityFixture[] = [
  {
    presetId: "impedance-matching-l-network",
    expectedMetrics: [
      { label: "Source Impedance", value: 75, unit: "Ohm" },
      { label: "Load Impedance", value: 50, unit: "Ohm" },
      { label: "Center Frequency", value: 2400, unit: "MHz" },
      { label: "Return Loss", value: 21.5, unit: "dB" },
      { label: "VSWR", value: 1.184, unit: "ratio" },
    ],
    waveformSampleCount: 11,
    waveformDurationNs: 4,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { incident: 1, reflected: 0, delivered: 0 } },
      { sampleIndex: 2, expectedSignals: { incident: 1, reflected: 0.084, delivered: 0.916 } },
      { sampleIndex: 10, expectedSignals: { incident: 1, reflected: 0.084, delivered: 0.916 } },
    ],
    sweepSampleCount: 11,
    sweepCheckpoints: [
      { sampleIndex: 0, expectedTraces: { returnLossDb: 11.366 } },
      { sampleIndex: 5, expectedTraces: { returnLossDb: 21.5 } },
      { sampleIndex: 10, expectedTraces: { returnLossDb: 11.366 } },
    ],
  },
  {
    presetId: "rf-band-pass-filter",
    expectedMetrics: [
      { label: "Center Frequency", value: 915, unit: "MHz" },
      { label: "Bandwidth", value: 120, unit: "MHz" },
      { label: "Loaded Q", value: 7.625, unit: "ratio" },
      { label: "Insertion Loss", value: 1.8, unit: "dB" },
    ],
    waveformSampleCount: 11,
    waveformDurationNs: 12,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { vin: 0, vout: 0 } },
      { sampleIndex: 1, expectedSignals: { vin: 0.5776, vout: 0.4695 } },
      { sampleIndex: 2, expectedSignals: { vin: 0.943, vout: 0.7666 } },
    ],
    sweepSampleCount: 11,
    sweepCheckpoints: [
      { sampleIndex: 0, expectedTraces: { gainDb: -15.3 } },
      { sampleIndex: 5, expectedTraces: { gainDb: -1.8 } },
      { sampleIndex: 7, expectedTraces: { gainDb: -7.2 } },
    ],
  },
  {
    presetId: "transmission-line-mismatch",
    expectedMetrics: [
      { label: "Delay", value: 1.516, unit: "ns" },
      { label: "Reflection Magnitude", value: 0.333, unit: "ratio" },
      { label: "VSWR", value: 1.999, unit: "ratio" },
      { label: "Characteristic Impedance", value: 50, unit: "Ohm" },
    ],
    waveformSampleCount: 11,
    waveformDurationNs: 6,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { vin: 1, vload: 0, vrefl: 0 } },
      { sampleIndex: 3, expectedSignals: { vin: 1, vload: 1.333, vrefl: 0 } },
      { sampleIndex: 6, expectedSignals: { vin: 1, vload: 1.333, vrefl: 0.333 } },
    ],
    sweepSampleCount: 11,
    sweepCheckpoints: [
      { sampleIndex: 0, expectedTraces: { phaseDeg: -272.88, returnLossDb: 9.551 } },
      { sampleIndex: 5, expectedTraces: { phaseDeg: -545.76, returnLossDb: 9.551 } },
      { sampleIndex: 10, expectedTraces: { phaseDeg: -818.64, returnLossDb: 9.551 } },
    ],
  },
  {
    presetId: "rf-gain-stage",
    expectedMetrics: [
      { label: "Input Power", value: -10, unit: "dBm" },
      { label: "Small-Signal Gain", value: 14, unit: "dB" },
      { label: "Output Power", value: 4, unit: "dBm" },
      { label: "Noise Figure", value: 2.1, unit: "dB" },
    ],
    waveformSampleCount: 11,
    waveformDurationNs: 3,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { vin: 0, vout: 0 } },
      { sampleIndex: 1, expectedSignals: { vin: -0.1965, vout: 0 } },
      { sampleIndex: 2, expectedSignals: { vin: 0.074, vout: 0.3689 } },
    ],
    sweepSampleCount: 11,
    sweepCheckpoints: [
      { sampleIndex: 0, expectedTraces: { gainDb: 11 } },
      { sampleIndex: 5, expectedTraces: { gainDb: 14 } },
      { sampleIndex: 10, expectedTraces: { gainDb: 11 } },
    ],
  },
  {
    presetId: "mixer-downconversion",
    expectedMetrics: [
      { label: "RF Frequency", value: 2450, unit: "MHz" },
      { label: "LO Frequency", value: 2400, unit: "MHz" },
      { label: "IF Frequency", value: 50, unit: "MHz" },
      { label: "Conversion Loss", value: 6, unit: "dB" },
    ],
    waveformSampleCount: 11,
    waveformDurationNs: 80,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { rf: 0, lo: 0, if: 0 } },
      { sampleIndex: 1, expectedSignals: { rf: -0.5878, lo: 0.9511, if: -0.4055 } },
      { sampleIndex: 5, expectedSignals: { rf: 0, lo: 0, if: 0.501 } },
    ],
    sweepSampleCount: 11,
    sweepCheckpoints: [
      { sampleIndex: 0, expectedTraces: { conversionGainDb: -12 } },
      { sampleIndex: 5, expectedTraces: { conversionGainDb: -6 } },
      { sampleIndex: 10, expectedTraces: { conversionGainDb: -12 } },
    ],
  },
  {
    presetId: "am-modulation-link",
    expectedMetrics: [
      { label: "Carrier Frequency", value: 100, unit: "MHz" },
      { label: "Tone Frequency", value: 1, unit: "MHz" },
      { label: "Modulation Depth", value: 40, unit: "%" },
      { label: "Sideband Spacing", value: 1, unit: "MHz" },
    ],
    waveformSampleCount: 11,
    waveformDurationNs: 1000,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { envelope: 1.4, rf: 1.4 } },
      { sampleIndex: 5, expectedSignals: { envelope: 0.6, rf: 0.6 } },
      { sampleIndex: 10, expectedSignals: { envelope: 1.4, rf: 1.4 } },
    ],
    sweepSampleCount: 9,
    sweepCheckpoints: [
      { sampleIndex: 3, expectedTraces: { levelDb: -13.979 } },
      { sampleIndex: 4, expectedTraces: { levelDb: 0 } },
      { sampleIndex: 5, expectedTraces: { levelDb: -13.979 } },
    ],
  },
  {
    presetId: "antenna-match-basics",
    expectedMetrics: [
      { label: "Center Frequency", value: 2450, unit: "MHz" },
      { label: "Gain", value: 2.1, unit: "dBi" },
      { label: "Efficiency", value: 72, unit: "%" },
      { label: "Return Loss", value: 10.881, unit: "dB" },
    ],
    waveformSampleCount: 11,
    waveformDurationNs: 5,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { feed: 1, reflected: 0, field: 0 } },
      { sampleIndex: 2, expectedSignals: { feed: 1, reflected: 0.286, field: 0.514 } },
      { sampleIndex: 10, expectedSignals: { feed: 1, reflected: 0.286, field: 0.514 } },
    ],
    sweepSampleCount: 11,
    sweepCheckpoints: [
      { sampleIndex: 0, expectedTraces: { gainDbi: 1.72, returnLossDb: 8.777 } },
      { sampleIndex: 5, expectedTraces: { gainDbi: 2.1, returnLossDb: 10.881 } },
      { sampleIndex: 10, expectedTraces: { gainDbi: 1.72, returnLossDb: 8.777 } },
    ],
  },
]

export function createRfMicrowaveParityPack(): RfParityPack {
  return {
    formatVersion: "phase-7-rf-microwave-v1",
    domain: "rf-microwave",
    generatedAt: "2026-06-05T00:00:00.000Z",
    presets: RF_MICROWAVE_PRESETS,
    fixtures: RF_MICROWAVE_PARITY_FIXTURES,
  }
}

export function serializeRfMicrowaveParityPack(parityPack: RfParityPack): string {
  validateRfMicrowaveParityPack(parityPack)

  return JSON.stringify(parityPack, null, 2)
}

export function parseRfMicrowaveParityPack(serializedParityPack: string): RfParityPack {
  const parsedValue: unknown = JSON.parse(serializedParityPack)

  validateRfMicrowaveParityPack(parsedValue)

  return parsedValue
}

export function indexRfMicrowaveParityPack(parityPack: RfParityPack): IndexedRfParityPack {
  validateRfMicrowaveParityPack(parityPack)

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

function validateRfMicrowaveParityPack(parityPack: unknown): asserts parityPack is RfParityPack {
  if (!isRecord(parityPack)) {
    throw new Error("Parity pack must be an object.")
  }

  if (parityPack["formatVersion"] !== "phase-7-rf-microwave-v1") {
    throw new TypeError("Parity pack formatVersion must be phase-7-rf-microwave-v1.")
  }

  if (parityPack["domain"] !== "rf-microwave") {
    throw new TypeError("Parity pack domain must be rf-microwave.")
  }

  if (
    typeof parityPack["generatedAt"] !== "string" ||
    Number.isNaN(Date.parse(parityPack["generatedAt"]))
  ) {
    throw new TypeError("Parity pack generatedAt must be a valid ISO timestamp string.")
  }

  if (!Array.isArray(parityPack["presets"]) || !Array.isArray(parityPack["fixtures"])) {
    throw new TypeError("Parity pack presets and fixtures must be arrays.")
  }

  const presetIds = new Set(
    parityPack["presets"].map((preset) => {
      if (!isRecord(preset) || typeof preset["id"] !== "string") {
        throw new TypeError("Each parity pack preset must include a string id.")
      }

      return preset["id"]
    }),
  )

  parityPack["fixtures"].forEach((fixture) => {
    if (!isRecord(fixture) || typeof fixture["presetId"] !== "string") {
      throw new TypeError("Each parity fixture must include a string presetId.")
    }

    if (!presetIds.has(fixture["presetId"])) {
      throw new Error(`Parity fixture presetId ${fixture["presetId"]} is missing from presets.`)
    }

    if (
      !Array.isArray(fixture["expectedMetrics"]) ||
      !Array.isArray(fixture["waveformCheckpoints"]) ||
      !Array.isArray(fixture["sweepCheckpoints"])
    ) {
      throw new TypeError(
        `Parity fixture ${fixture["presetId"]} must include metric, waveform, and sweep arrays.`,
      )
    }

    if (
      typeof fixture["waveformSampleCount"] !== "number" ||
      typeof fixture["waveformDurationNs"] !== "number" ||
      typeof fixture["sweepSampleCount"] !== "number"
    ) {
      throw new TypeError(
        `Parity fixture ${fixture["presetId"]} must include numeric waveform and sweep settings.`,
      )
    }
  })
}

function isRecord(value: unknown): value is Record<string, unknown> {
  return typeof value === "object" && value !== null
}
