import {
  SEMICONDUCTOR_MICROELECTRONICS_PRESETS,
  calculateMetrics,
  generateWaveformSamples,
  type SemiconductorMetric,
  type SemiconductorMicroelectronicsPreset,
} from "./semiconductor-microelectronics.models"

export interface SemiconductorWaveformCheckpoint {
  readonly sampleIndex: number
  readonly expectedSignals: Readonly<Record<string, number>>
}

export interface SemiconductorParityFixture {
  readonly presetId: string
  readonly waveformDurationMs: number
  readonly waveformSampleCount: number
  readonly expectedMetrics: readonly SemiconductorMetric[]
  readonly waveformCheckpoints: readonly SemiconductorWaveformCheckpoint[]
}

export interface SemiconductorMicroelectronicsParityPack {
  readonly formatVersion: string
  readonly domain: "semiconductor-microelectronics"
  readonly generatedAt: string
  readonly presets: readonly SemiconductorMicroelectronicsPreset[]
  readonly fixtures: readonly SemiconductorParityFixture[]
}

export interface IndexedSemiconductorMicroelectronicsParityPack {
  readonly presetsById: ReadonlyMap<string, SemiconductorMicroelectronicsPreset>
  readonly fixturesByPresetId: ReadonlyMap<string, SemiconductorParityFixture>
}

const CHECKPOINT_SAMPLE_INDICES = [0, 4, 8] as const
const DEFAULT_WAVEFORM_DURATION_MS = 6_000
const DEFAULT_WAVEFORM_SAMPLE_COUNT = 9

const buildFixture = (preset: SemiconductorMicroelectronicsPreset): SemiconductorParityFixture => {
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

export const SEMICONDUCTOR_MICROELECTRONICS_PARITY_FIXTURES: readonly SemiconductorParityFixture[] =
  SEMICONDUCTOR_MICROELECTRONICS_PRESETS.map(buildFixture)

export const createSemiconductorMicroelectronicsParityPack =
  (): SemiconductorMicroelectronicsParityPack => ({
    formatVersion: "phase-15-semiconductor-microelectronics-v1",
    domain: "semiconductor-microelectronics",
    generatedAt: "2026-06-06T00:00:00.000Z",
    presets: SEMICONDUCTOR_MICROELECTRONICS_PRESETS,
    fixtures: SEMICONDUCTOR_MICROELECTRONICS_PARITY_FIXTURES,
  })

export const serializeSemiconductorMicroelectronicsParityPack = (
  parityPack: SemiconductorMicroelectronicsParityPack,
): string => JSON.stringify(parityPack, null, 2)

export const parseSemiconductorMicroelectronicsParityPack = (
  serializedParityPack: string,
): SemiconductorMicroelectronicsParityPack => {
  const parityPack = JSON.parse(serializedParityPack) as SemiconductorMicroelectronicsParityPack
  const presetIds = new Set(parityPack.presets.map((preset) => preset.id))

  parityPack.fixtures.forEach((fixture) => {
    if (!presetIds.has(fixture.presetId)) {
      throw new Error(`Parity fixture presetId ${fixture.presetId} is missing from presets.`)
    }
  })

  return parityPack
}

export const indexSemiconductorMicroelectronicsParityPack = (
  parityPack: SemiconductorMicroelectronicsParityPack,
): IndexedSemiconductorMicroelectronicsParityPack => ({
  presetsById: new Map(parityPack.presets.map((preset) => [preset.id, preset])),
  fixturesByPresetId: new Map(parityPack.fixtures.map((fixture) => [fixture.presetId, fixture])),
})
