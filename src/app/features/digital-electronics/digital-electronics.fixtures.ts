import {
  DIGITAL_PRESETS,
  type DigitalCircuitPreset,
  type DigitalSignalLevel,
} from "./digital-electronics.models"

export interface DigitalMetricFixture {
  readonly label: string
  readonly value: number
  readonly unit: string
}

export interface DigitalWaveformCheckpoint {
  readonly sampleIndex: number
  readonly expectedSignals: Readonly<Record<string, DigitalSignalLevel>>
}

export interface DigitalParityFixture {
  readonly presetId: string
  readonly expectedMetrics: readonly DigitalMetricFixture[]
  readonly waveformSampleCount: number
  readonly waveformDurationNs: number
  readonly waveformCheckpoints: readonly DigitalWaveformCheckpoint[]
}

export interface DigitalParityPack {
  readonly formatVersion: "phase-3-digital-v1"
  readonly domain: "digital-electronics"
  readonly generatedAt: string
  readonly presets: readonly DigitalCircuitPreset[]
  readonly fixtures: readonly DigitalParityFixture[]
}

export interface IndexedDigitalParityPack {
  readonly parityPack: DigitalParityPack
  readonly presetsById: ReadonlyMap<string, DigitalCircuitPreset>
  readonly fixturesByPresetId: ReadonlyMap<string, DigitalParityFixture>
}

export const DIGITAL_PARITY_FIXTURES: readonly DigitalParityFixture[] = [
  {
    presetId: "logic-gates",
    expectedMetrics: [
      { label: "AND Output", value: 0, unit: "bit" },
      { label: "OR Output", value: 1, unit: "bit" },
      { label: "XOR Output", value: 1, unit: "bit" },
      { label: "Propagation Delay", value: 8, unit: "ns" },
    ],
    waveformSampleCount: 16,
    waveformDurationNs: 30,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { a: 1, b: 0, and: 0, or: 0, xor: 0 } },
      { sampleIndex: 4, expectedSignals: { a: 1, b: 0, and: 0, or: 1, xor: 1 } },
      { sampleIndex: 15, expectedSignals: { a: 1, b: 0, and: 0, or: 1, xor: 1 } },
    ],
  },
  {
    presetId: "half-adder",
    expectedMetrics: [
      { label: "Sum", value: 0, unit: "bit" },
      { label: "Carry", value: 1, unit: "bit" },
      { label: "Active Inputs", value: 2, unit: "count" },
      { label: "Propagation Delay", value: 8, unit: "ns" },
    ],
    waveformSampleCount: 16,
    waveformDurationNs: 30,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { a: 1, b: 1, sum: 0, carry: 0 } },
      { sampleIndex: 4, expectedSignals: { a: 1, b: 1, sum: 0, carry: 1 } },
      { sampleIndex: 15, expectedSignals: { a: 1, b: 1, sum: 0, carry: 1 } },
    ],
  },
  {
    presetId: "full-adder",
    expectedMetrics: [
      { label: "Sum", value: 1, unit: "bit" },
      { label: "Carry Out", value: 1, unit: "bit" },
      { label: "Active Inputs", value: 3, unit: "count" },
      { label: "Propagation Delay", value: 12, unit: "ns" },
    ],
    waveformSampleCount: 16,
    waveformDurationNs: 30,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { a: 1, b: 1, cin: 1, sum: 0, cout: 0 } },
      { sampleIndex: 6, expectedSignals: { a: 1, b: 1, cin: 1, sum: 1, cout: 1 } },
      { sampleIndex: 15, expectedSignals: { a: 1, b: 1, cin: 1, sum: 1, cout: 1 } },
    ],
  },
  {
    presetId: "mux-selector",
    expectedMetrics: [
      { label: "Selected Line", value: 1, unit: "bit" },
      { label: "Output", value: 0, unit: "bit" },
      { label: "High Inputs", value: 1, unit: "count" },
      { label: "Propagation Delay", value: 10, unit: "ns" },
    ],
    waveformSampleCount: 16,
    waveformDurationNs: 30,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { d0: 1, d1: 0, sel: 1, y: 0 } },
      { sampleIndex: 5, expectedSignals: { d0: 1, d1: 0, sel: 1, y: 0 } },
      { sampleIndex: 15, expectedSignals: { d0: 1, d1: 0, sel: 1, y: 0 } },
    ],
  },
  {
    presetId: "d-flip-flop",
    expectedMetrics: [
      { label: "Current Q", value: 0, unit: "state" },
      { label: "Next Q", value: 1, unit: "state" },
      { label: "Clock Frequency", value: 50, unit: "MHz" },
      { label: "Capture Delay", value: 3, unit: "ns" },
    ],
    waveformSampleCount: 21,
    waveformDurationNs: 40,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { d: 1, clk: 0, q: 0 } },
      { sampleIndex: 5, expectedSignals: { d: 1, clk: 1, q: 0 } },
      { sampleIndex: 7, expectedSignals: { d: 1, clk: 1, q: 1 } },
      { sampleIndex: 20, expectedSignals: { d: 1, clk: 0, q: 1 } },
    ],
  },
  {
    presetId: "two-bit-counter",
    expectedMetrics: [
      { label: "Current Count", value: 1, unit: "count" },
      { label: "Next Count", value: 2, unit: "count" },
      { label: "Enable", value: 1, unit: "bit" },
      { label: "Clock Frequency", value: 25, unit: "MHz" },
    ],
    waveformSampleCount: 21,
    waveformDurationNs: 80,
    waveformCheckpoints: [
      { sampleIndex: 0, expectedSignals: { enable: 1, clk: 0, q0: 1, q1: 0 } },
      { sampleIndex: 5, expectedSignals: { enable: 1, clk: 1, q0: 1, q1: 0 } },
      { sampleIndex: 6, expectedSignals: { enable: 1, clk: 1, q0: 0, q1: 1 } },
      { sampleIndex: 16, expectedSignals: { enable: 1, clk: 1, q0: 1, q1: 1 } },
    ],
  },
]

export function createDigitalParityPack(): DigitalParityPack {
  return {
    formatVersion: "phase-3-digital-v1",
    domain: "digital-electronics",
    generatedAt: "2026-06-05T00:00:00.000Z",
    presets: DIGITAL_PRESETS,
    fixtures: DIGITAL_PARITY_FIXTURES,
  }
}

export function serializeDigitalParityPack(parityPack: DigitalParityPack): string {
  validateDigitalParityPack(parityPack)

  return JSON.stringify(parityPack, null, 2)
}

export function parseDigitalParityPack(serializedParityPack: string): DigitalParityPack {
  const parsedValue: unknown = JSON.parse(serializedParityPack)

  validateDigitalParityPack(parsedValue)

  return parsedValue
}

export function indexDigitalParityPack(parityPack: DigitalParityPack): IndexedDigitalParityPack {
  validateDigitalParityPack(parityPack)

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

function validateDigitalParityPack(parityPack: unknown): asserts parityPack is DigitalParityPack {
  if (!isRecord(parityPack)) {
    throw new Error("Parity pack must be an object.")
  }

  if (parityPack["formatVersion"] !== "phase-3-digital-v1") {
    throw new TypeError("Parity pack formatVersion must be phase-3-digital-v1.")
  }

  if (parityPack["domain"] !== "digital-electronics") {
    throw new TypeError("Parity pack domain must be digital-electronics.")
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
      typeof fixture["waveformDurationNs"] !== "number"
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
