import {
  CONTROL_SYSTEMS_PRESETS,
  calculateMetrics,
  generateWaveformSamples,
  type ControlMetric,
  type ControlSystemsPreset,
} from "./control-systems.models"

export interface ControlWaveformCheckpoint {
  readonly sampleIndex: number
  readonly expectedSignals: Readonly<Record<string, number>>
}

export interface ControlParityFixture {
  readonly presetId: string
  readonly waveformDurationMs: number
  readonly waveformSampleCount: number
  readonly expectedMetrics: readonly ControlMetric[]
  readonly waveformCheckpoints: readonly ControlWaveformCheckpoint[]
}

export interface ControlSystemsParityPack {
  readonly formatVersion: string
  readonly domain: "control-systems"
  readonly generatedAt: string
  readonly presets: readonly ControlSystemsPreset[]
  readonly fixtures: readonly ControlParityFixture[]
}

export interface IndexedControlSystemsParityPack {
  readonly presetsById: ReadonlyMap<string, ControlSystemsPreset>
  readonly fixturesByPresetId: ReadonlyMap<string, ControlParityFixture>
}

const CHECKPOINT_SAMPLE_INDICES = [0, 4, 8] as const
const DEFAULT_WAVEFORM_DURATION_MS = 6_000
const DEFAULT_WAVEFORM_SAMPLE_COUNT = 9

const buildFixture = (preset: ControlSystemsPreset): ControlParityFixture => {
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

export const CONTROL_SYSTEMS_PARITY_FIXTURES: readonly ControlParityFixture[] =
  CONTROL_SYSTEMS_PRESETS.map(buildFixture)

export const createControlSystemsParityPack = (): ControlSystemsParityPack => ({
  formatVersion: "phase-13-control-systems-v1",
  domain: "control-systems",
  generatedAt: "2026-06-06T00:00:00.000Z",
  presets: CONTROL_SYSTEMS_PRESETS,
  fixtures: CONTROL_SYSTEMS_PARITY_FIXTURES,
})

export const serializeControlSystemsParityPack = (parityPack: ControlSystemsParityPack): string =>
  JSON.stringify(parityPack, null, 2)

export const parseControlSystemsParityPack = (
  serializedParityPack: string,
): ControlSystemsParityPack => {
  const parityPack = JSON.parse(serializedParityPack) as ControlSystemsParityPack
  const presetIds = new Set(parityPack.presets.map((preset) => preset.id))

  parityPack.fixtures.forEach((fixture) => {
    if (!presetIds.has(fixture.presetId)) {
      throw new Error(`Parity fixture presetId ${fixture.presetId} is missing from presets.`)
    }
  })

  return parityPack
}

export const indexControlSystemsParityPack = (
  parityPack: ControlSystemsParityPack,
): IndexedControlSystemsParityPack => ({
  presetsById: new Map(parityPack.presets.map((preset) => [preset.id, preset])),
  fixturesByPresetId: new Map(parityPack.fixtures.map((fixture) => [fixture.presetId, fixture])),
})
