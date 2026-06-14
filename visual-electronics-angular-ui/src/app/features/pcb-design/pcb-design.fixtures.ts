import {
  PCB_DESIGN_PRESETS,
  calculateMetrics,
  generateWaveformSamples,
  type PcbDesignMetric,
  type PcbDesignPreset,
} from "./pcb-design.models"

export interface PcbDesignWaveformCheckpoint {
  readonly sampleIndex: number
  readonly expectedSignals: Readonly<Record<string, number>>
}

export interface PcbDesignParityFixture {
  readonly presetId: string
  readonly waveformDurationMs: number
  readonly waveformSampleCount: number
  readonly expectedMetrics: readonly PcbDesignMetric[]
  readonly waveformCheckpoints: readonly PcbDesignWaveformCheckpoint[]
}

export interface PcbDesignParityPack {
  readonly formatVersion: string
  readonly domain: "pcb-design"
  readonly generatedAt: string
  readonly presets: readonly PcbDesignPreset[]
  readonly fixtures: readonly PcbDesignParityFixture[]
}

export interface IndexedPcbDesignParityPack {
  readonly presetsById: ReadonlyMap<string, PcbDesignPreset>
  readonly fixturesByPresetId: ReadonlyMap<string, PcbDesignParityFixture>
}

const CHECKPOINT_SAMPLE_INDICES = [0, 4, 8] as const
const DEFAULT_WAVEFORM_DURATION_MS = 6_000
const DEFAULT_WAVEFORM_SAMPLE_COUNT = 9

const buildFixture = (preset: PcbDesignPreset): PcbDesignParityFixture => {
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

export const PCB_DESIGN_PARITY_FIXTURES: readonly PcbDesignParityFixture[] =
  PCB_DESIGN_PRESETS.map(buildFixture)

export const createPcbDesignParityPack = (): PcbDesignParityPack => ({
  formatVersion: "phase-19-pcb-design-v1",
  domain: "pcb-design",
  generatedAt: "2026-06-06T00:00:00.000Z",
  presets: PCB_DESIGN_PRESETS,
  fixtures: PCB_DESIGN_PARITY_FIXTURES,
})

export const serializePcbDesignParityPack = (parityPack: PcbDesignParityPack): string =>
  JSON.stringify(parityPack, null, 2)

export const parsePcbDesignParityPack = (serializedParityPack: string): PcbDesignParityPack => {
  const parityPack = JSON.parse(serializedParityPack) as PcbDesignParityPack
  const presetIds = new Set(parityPack.presets.map((preset) => preset.id))

  parityPack.fixtures.forEach((fixture) => {
    if (!presetIds.has(fixture.presetId)) {
      throw new Error(`Parity fixture presetId ${fixture.presetId} is missing from presets.`)
    }
  })

  return parityPack
}

export const indexPcbDesignParityPack = (
  parityPack: PcbDesignParityPack,
): IndexedPcbDesignParityPack => ({
  presetsById: new Map(parityPack.presets.map((preset) => [preset.id, preset])),
  fixturesByPresetId: new Map(parityPack.fixtures.map((fixture) => [fixture.presetId, fixture])),
})
