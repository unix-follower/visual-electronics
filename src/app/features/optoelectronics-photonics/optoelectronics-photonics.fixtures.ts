import {
  OPTOELECTRONICS_PHOTONICS_PRESETS,
  calculateMetrics,
  generateWaveformSamples,
  type OptoelectronicsMetric,
  type OptoelectronicsPhotonicsPreset,
} from "./optoelectronics-photonics.models"

export interface OptoelectronicsWaveformCheckpoint {
  readonly sampleIndex: number
  readonly expectedSignals: Readonly<Record<string, number>>
}

export interface OptoelectronicsParityFixture {
  readonly presetId: string
  readonly waveformDurationMs: number
  readonly waveformSampleCount: number
  readonly expectedMetrics: readonly OptoelectronicsMetric[]
  readonly waveformCheckpoints: readonly OptoelectronicsWaveformCheckpoint[]
}

export interface OptoelectronicsPhotonicsParityPack {
  readonly formatVersion: string
  readonly domain: "optoelectronics-photonics"
  readonly generatedAt: string
  readonly presets: readonly OptoelectronicsPhotonicsPreset[]
  readonly fixtures: readonly OptoelectronicsParityFixture[]
}

export interface IndexedOptoelectronicsPhotonicsParityPack {
  readonly presetsById: ReadonlyMap<string, OptoelectronicsPhotonicsPreset>
  readonly fixturesByPresetId: ReadonlyMap<string, OptoelectronicsParityFixture>
}

const CHECKPOINT_SAMPLE_INDICES = [0, 4, 8] as const
const DEFAULT_WAVEFORM_DURATION_MS = 6_000
const DEFAULT_WAVEFORM_SAMPLE_COUNT = 9

const buildFixture = (preset: OptoelectronicsPhotonicsPreset): OptoelectronicsParityFixture => {
  const waveform = generateWaveformSamples(
    preset,
    DEFAULT_WAVEFORM_DURATION_MS,
    DEFAULT_WAVEFORM_SAMPLE_COUNT,
  )

  return {
    presetId: preset.id,
    waveformDurationMs: DEFAULT_WAVEFORM_DURATION_MS,
    waveformSampleCount: DEFAULT_WAVEFORM_SAMPLE_COUNT,
    expectedMetrics: calculateMetrics(preset),
    waveformCheckpoints: CHECKPOINT_SAMPLE_INDICES.map((sampleIndex) => ({
      sampleIndex,
      expectedSignals: waveform[sampleIndex]?.signals ?? {},
    })),
  }
}

export const OPTOELECTRONICS_PHOTONICS_PARITY_FIXTURES: readonly OptoelectronicsParityFixture[] =
  OPTOELECTRONICS_PHOTONICS_PRESETS.map(buildFixture)

export const createOptoelectronicsPhotonicsParityPack = (): OptoelectronicsPhotonicsParityPack => ({
  formatVersion: "phase-17-optoelectronics-photonics-v1",
  domain: "optoelectronics-photonics",
  generatedAt: "2026-06-06T00:00:00.000Z",
  presets: OPTOELECTRONICS_PHOTONICS_PRESETS,
  fixtures: OPTOELECTRONICS_PHOTONICS_PARITY_FIXTURES,
})

export const serializeOptoelectronicsPhotonicsParityPack = (
  parityPack: OptoelectronicsPhotonicsParityPack,
): string => JSON.stringify(parityPack, null, 2)

export const parseOptoelectronicsPhotonicsParityPack = (
  serializedParityPack: string,
): OptoelectronicsPhotonicsParityPack => {
  const parityPack = JSON.parse(serializedParityPack) as OptoelectronicsPhotonicsParityPack
  const presetIds = new Set(parityPack.presets.map((preset) => preset.id))

  parityPack.fixtures.forEach((fixture) => {
    if (!presetIds.has(fixture.presetId)) {
      throw new Error(`Parity fixture presetId ${fixture.presetId} is missing from presets.`)
    }
  })

  return parityPack
}

export const indexOptoelectronicsPhotonicsParityPack = (
  parityPack: OptoelectronicsPhotonicsParityPack,
): IndexedOptoelectronicsPhotonicsParityPack => ({
  presetsById: new Map(parityPack.presets.map((preset) => [preset.id, preset])),
  fixturesByPresetId: new Map(parityPack.fixtures.map((fixture) => [fixture.presetId, fixture])),
})
