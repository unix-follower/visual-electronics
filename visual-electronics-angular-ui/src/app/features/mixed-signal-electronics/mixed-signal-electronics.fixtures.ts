import {
  MIXED_SIGNAL_PRESETS,
  type MixedSignalCircuitPreset,
  type MixedSignalValue,
} from "./mixed-signal-electronics.models"

export interface MixedSignalMetricFixture {
  readonly label: string
  readonly value: number
  readonly unit: string
}

export interface MixedSignalWaveformCheckpoint {
  readonly sampleIndex: number
  readonly expectedSignals: Readonly<Record<string, MixedSignalValue>>
}

export interface MixedSignalParityFixture {
  readonly presetId: string
  readonly expectedMetrics: readonly MixedSignalMetricFixture[]
  readonly waveformSampleCount: number
  readonly waveformDurationUs: number
  readonly waveformCheckpoints: readonly MixedSignalWaveformCheckpoint[]
}

export interface MixedSignalParityPack {
  readonly formatVersion: "phase-5-mixed-signal-v1"
  readonly domain: "mixed-signal-electronics"
  readonly generatedAt: string
  readonly presets: readonly MixedSignalCircuitPreset[]
  readonly fixtures: readonly MixedSignalParityFixture[]
}

export interface IndexedMixedSignalParityPack {
  readonly parityPack: MixedSignalParityPack
  readonly presetsById: ReadonlyMap<string, MixedSignalCircuitPreset>
  readonly fixturesByPresetId: ReadonlyMap<string, MixedSignalParityFixture>
}

export const MIXED_SIGNAL_PARITY_FIXTURES: readonly MixedSignalParityFixture[] = [
  {
    presetId: "comparator-threshold",
    expectedMetrics: [
      { label: "Input", value: 3.2, unit: "V" },
      { label: "Threshold", value: 2.5, unit: "V" },
      { label: "Output", value: 1, unit: "bit" },
      { label: "Overdrive", value: 0.7, unit: "V" },
    ],
    waveformSampleCount: 11,
    waveformDurationUs: 20,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { vin: 3.2, vref: 2.5, out: 0 } },
      { sampleIndex: 3, expectedSignals: { vin: 3.2, vref: 2.5, out: 1 } },
      { sampleIndex: 10, expectedSignals: { vin: 3.2, vref: 2.5, out: 1 } },
    ],
  },
  {
    presetId: "schmitt-trigger",
    expectedMetrics: [
      { label: "Input", value: 2.2, unit: "V" },
      { label: "Lower Threshold", value: 1.2, unit: "V" },
      { label: "Upper Threshold", value: 2.0, unit: "V" },
      { label: "Output", value: 1, unit: "bit" },
    ],
    waveformSampleCount: 11,
    waveformDurationUs: 20,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { vin: 2.2, vlow: 1.2, vhigh: 2.0, out: 0 } },
      { sampleIndex: 4, expectedSignals: { vin: 2.2, vlow: 1.2, vhigh: 2.0, out: 1 } },
      { sampleIndex: 10, expectedSignals: { vin: 2.2, vlow: 1.2, vhigh: 2.0, out: 1 } },
    ],
  },
  {
    presetId: "adc-sampling",
    expectedMetrics: [
      { label: "Input", value: 2.75, unit: "V" },
      { label: "Quantized Code", value: 4, unit: "count" },
      { label: "Quantized Voltage", value: 2.857143, unit: "V" },
      { label: "LSB Size", value: 0.714286, unit: "V" },
    ],
    waveformSampleCount: 11,
    waveformDurationUs: 20,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { vin: 2.75, q2: 0, q1: 0, q0: 0 } },
      { sampleIndex: 3, expectedSignals: { vin: 2.75, q2: 1, q1: 0, q0: 0 } },
      { sampleIndex: 10, expectedSignals: { vin: 2.75, q2: 1, q1: 0, q0: 0 } },
    ],
  },
  {
    presetId: "dac-reconstruction",
    expectedMetrics: [
      { label: "Input Code", value: 5, unit: "count" },
      { label: "Output Voltage", value: 3.571429, unit: "V" },
      { label: "LSB Size", value: 0.714286, unit: "V" },
      { label: "Settling Delay", value: 6, unit: "us" },
    ],
    waveformSampleCount: 11,
    waveformDurationUs: 20,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { b2: 1, b1: 0, b0: 1, vout: 0 } },
      { sampleIndex: 3, expectedSignals: { b2: 1, b1: 0, b0: 1, vout: 3.571 } },
      { sampleIndex: 10, expectedSignals: { b2: 1, b1: 0, b0: 1, vout: 3.571 } },
    ],
  },
  {
    presetId: "555-astable",
    expectedMetrics: [
      { label: "Frequency", value: 0.266667, unit: "kHz" },
      { label: "Duty Cycle", value: 59.259259, unit: "%" },
      { label: "Period", value: 3750, unit: "us" },
      { label: "High Time", value: 2222.222222, unit: "us" },
    ],
    waveformSampleCount: 11,
    waveformDurationUs: 7500,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { out: 1, cap: 1.667 } },
      { sampleIndex: 4, expectedSignals: { out: 0, cap: 2.485 } },
      { sampleIndex: 6, expectedSignals: { out: 1, cap: 2.229 } },
    ],
  },
  {
    presetId: "simple-pll",
    expectedMetrics: [
      { label: "Input Frequency", value: 100, unit: "kHz" },
      { label: "Free-Run Frequency", value: 92, unit: "kHz" },
      { label: "Frequency Error", value: 8, unit: "kHz" },
      { label: "Lock State", value: 0, unit: "state" },
    ],
    waveformSampleCount: 11,
    waveformDurationUs: 80,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { fin: 100, fvco: 92, lock: 0, vctrl: 0.2 } },
      { sampleIndex: 2, expectedSignals: { fin: 100, fvco: 96, lock: 0, vctrl: 0.3 } },
      { sampleIndex: 4, expectedSignals: { fin: 100, fvco: 100, lock: 1, vctrl: 0.4 } },
    ],
  },
]

export function createMixedSignalParityPack(): MixedSignalParityPack {
  return {
    formatVersion: "phase-5-mixed-signal-v1",
    domain: "mixed-signal-electronics",
    generatedAt: "2026-06-05T00:00:00.000Z",
    presets: MIXED_SIGNAL_PRESETS,
    fixtures: MIXED_SIGNAL_PARITY_FIXTURES,
  }
}

export function serializeMixedSignalParityPack(parityPack: MixedSignalParityPack): string {
  validateMixedSignalParityPack(parityPack)

  return JSON.stringify(parityPack, null, 2)
}

export function parseMixedSignalParityPack(serializedParityPack: string): MixedSignalParityPack {
  const parsedValue: unknown = JSON.parse(serializedParityPack)

  validateMixedSignalParityPack(parsedValue)

  return parsedValue
}

export function indexMixedSignalParityPack(
  parityPack: MixedSignalParityPack,
): IndexedMixedSignalParityPack {
  validateMixedSignalParityPack(parityPack)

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

function validateMixedSignalParityPack(
  parityPack: unknown,
): asserts parityPack is MixedSignalParityPack {
  if (!isRecord(parityPack)) {
    throw new Error("Parity pack must be an object.")
  }

  if (parityPack["formatVersion"] !== "phase-5-mixed-signal-v1") {
    throw new TypeError("Parity pack formatVersion must be phase-5-mixed-signal-v1.")
  }

  if (parityPack["domain"] !== "mixed-signal-electronics") {
    throw new TypeError("Parity pack domain must be mixed-signal-electronics.")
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
      !Array.isArray(fixture["waveformCheckpoints"])
    ) {
      throw new TypeError(
        `Parity fixture ${fixture["presetId"]} must include metric and waveform arrays.`,
      )
    }

    if (
      typeof fixture["waveformSampleCount"] !== "number" ||
      typeof fixture["waveformDurationUs"] !== "number"
    ) {
      throw new TypeError(
        `Parity fixture ${fixture["presetId"]} must include numeric waveform settings.`,
      )
    }
  })
}

function isRecord(value: unknown): value is Record<string, unknown> {
  return typeof value === "object" && value !== null
}
