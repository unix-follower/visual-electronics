import { ANALOG_PRESETS, type AnalogCircuitPreset } from "./analog-electronics.models"

export interface AnalogMetricFixture {
  readonly label: string
  readonly value: number
  readonly unit: string
}

export interface AnalogWaveformCheckpoint {
  readonly sampleIndex: number
  readonly expectedValue: number
}

export interface AnalogParityFixture {
  readonly presetId: string
  readonly expectedMetrics: readonly AnalogMetricFixture[]
  readonly waveformSampleCount: number
  readonly waveformDurationMs: number
  readonly waveformCheckpoints: readonly AnalogWaveformCheckpoint[]
}

export interface AnalogParityPack {
  readonly formatVersion: "phase-1-analog-v1"
  readonly domain: "analog-electronics"
  readonly generatedAt: string
  readonly presets: readonly AnalogCircuitPreset[]
  readonly fixtures: readonly AnalogParityFixture[]
}

export interface IndexedAnalogParityPack {
  readonly parityPack: AnalogParityPack
  readonly presetsById: ReadonlyMap<string, AnalogCircuitPreset>
  readonly fixturesByPresetId: ReadonlyMap<string, AnalogParityFixture>
}

export const ANALOG_PARITY_FIXTURES: readonly AnalogParityFixture[] = [
  {
    presetId: "rc-low-pass",
    expectedMetrics: [
      { label: "Cutoff", value: 159.154943, unit: "Hz" },
      { label: "Time Constant", value: 1, unit: "ms" },
      { label: "Input Step", value: 5, unit: "V" },
    ],
    waveformSampleCount: 32,
    waveformDurationMs: 5,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedValue: 0 },
      { sampleIndex: 6, expectedValue: 3.1003000038 },
      { sampleIndex: 15, expectedValue: 4.5551049762 },
      { sampleIndex: 31, expectedValue: 4.966310265 },
    ],
  },
  {
    presetId: "rl-step",
    expectedMetrics: [
      { label: "Time Constant", value: 0.045454545, unit: "ms" },
      { label: "Steady Current", value: 54.5454545, unit: "mA" },
      { label: "Stored Energy", value: 0.014876033, unit: "mJ" },
    ],
    waveformSampleCount: 32,
    waveformDurationMs: 1,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedValue: 0 },
      { sampleIndex: 6, expectedValue: 53.773654768 },
      { sampleIndex: 15, expectedValue: 54.5441554564 },
      { sampleIndex: 31, expectedValue: 54.5454544848 },
    ],
  },
  {
    presetId: "op-amp-stage",
    expectedMetrics: [
      { label: "Closed-Loop Gain", value: 5, unit: "V/V" },
      { label: "Input Amplitude", value: 0.5, unit: "Vpk" },
      { label: "Output Amplitude", value: 2.5, unit: "Vpk" },
    ],
    waveformSampleCount: 32,
    waveformDurationMs: 10,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedValue: 0 },
      { sampleIndex: 6, expectedValue: 2.484482493 },
      { sampleIndex: 15, expectedValue: -1.2132549063 },
      { sampleIndex: 31, expectedValue: 2.3776412907 },
    ],
  },
]

export function createAnalogParityPack(): AnalogParityPack {
  return {
    formatVersion: "phase-1-analog-v1",
    domain: "analog-electronics",
    generatedAt: "2026-06-05T00:00:00.000Z",
    presets: ANALOG_PRESETS,
    fixtures: ANALOG_PARITY_FIXTURES,
  }
}

export function serializeAnalogParityPack(parityPack: AnalogParityPack): string {
  validateAnalogParityPack(parityPack)

  return JSON.stringify(parityPack, null, 2)
}

export function parseAnalogParityPack(serializedParityPack: string): AnalogParityPack {
  const parsedValue: unknown = JSON.parse(serializedParityPack)

  validateAnalogParityPack(parsedValue)

  return parsedValue
}

export function indexAnalogParityPack(parityPack: AnalogParityPack): IndexedAnalogParityPack {
  validateAnalogParityPack(parityPack)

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

function validateAnalogParityPack(parityPack: unknown): asserts parityPack is AnalogParityPack {
  if (!isRecord(parityPack)) {
    throw new Error("Parity pack must be an object.")
  }

  if (parityPack["formatVersion"] !== "phase-1-analog-v1") {
    throw new TypeError("Parity pack formatVersion must be phase-1-analog-v1.")
  }

  if (parityPack["domain"] !== "analog-electronics") {
    throw new TypeError("Parity pack domain must be analog-electronics.")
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
      typeof fixture["waveformDurationMs"] !== "number"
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
