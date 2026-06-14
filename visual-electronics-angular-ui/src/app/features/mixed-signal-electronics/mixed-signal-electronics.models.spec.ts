import { describe, expect, it } from "vitest"

import {
  MIXED_SIGNAL_PARITY_FIXTURES,
  createMixedSignalParityPack,
  indexMixedSignalParityPack,
  parseMixedSignalParityPack,
  serializeMixedSignalParityPack,
} from "./mixed-signal-electronics.fixtures"
import {
  MIXED_SIGNAL_PRESETS,
  buildWorkingCircuit,
  calculateMetrics,
  generateWaveformSamples,
} from "./mixed-signal-electronics.models"

describe("mixed-signal electronics parity fixtures", () => {
  it.each(MIXED_SIGNAL_PARITY_FIXTURES)("matches expected outputs for $presetId", (fixture) => {
    const preset = MIXED_SIGNAL_PRESETS.find((candidate) => candidate.id === fixture.presetId)

    if (!preset) {
      throw new Error(`Missing preset ${fixture.presetId}`)
    }

    const metrics = calculateMetrics(preset)
    const waveform = generateWaveformSamples(
      preset,
      fixture.waveformDurationUs,
      fixture.waveformSampleCount,
    )

    expect(metrics).toHaveLength(fixture.expectedMetrics.length)
    expect(waveform).toHaveLength(fixture.waveformSampleCount)

    fixture.expectedMetrics.forEach((expectedMetric, index) => {
      expect(metrics[index]?.label).toBe(expectedMetric.label)
      expect(metrics[index]?.unit).toBe(expectedMetric.unit)
      expect(metrics[index]?.value ?? 0).toBeCloseTo(expectedMetric.value, 6)
    })

    fixture.waveformCheckpoints.forEach((checkpoint) => {
      const actualSignals = waveform[checkpoint.sampleIndex]?.signals
      const expectedEntries = Object.entries(checkpoint.expectedSignals)

      expect(actualSignals).toBeTruthy()
      expectedEntries.forEach(([signalId, expectedValue]) => {
        expect(actualSignals?.[signalId] ?? 0).toBeCloseTo(expectedValue, 3)
      })
    })
  })

  it("applies input overrides and updates scene labels for mixed-signal controls", () => {
    const updatedPreset = buildWorkingCircuit(MIXED_SIGNAL_PRESETS[0], { vin: 1.8, vref: 2.1 })

    expect(updatedPreset.components[0]?.value).toBe(1.8)
    expect(updatedPreset.components[1]?.value).toBe(2.1)
    expect(updatedPreset.scene.find((primitive) => primitive.componentId === "vin")?.label).toBe(
      "Vin 1.80 V",
    )
    expect(updatedPreset.scene.find((primitive) => primitive.componentId === "vref")?.label).toBe(
      "Vref 2.10 V",
    )
  })

  it("exports a portable mixed-signal parity pack with matching preset coverage", () => {
    const parityPack = createMixedSignalParityPack()

    expect(parityPack.formatVersion).toBe("phase-5-mixed-signal-v1")
    expect(parityPack.domain).toBe("mixed-signal-electronics")
    expect(parityPack.presets.map((preset) => preset.id)).toEqual(
      MIXED_SIGNAL_PRESETS.map((preset) => preset.id),
    )
    expect(parityPack.fixtures.map((fixture) => fixture.presetId)).toEqual(
      MIXED_SIGNAL_PARITY_FIXTURES.map((fixture) => fixture.presetId),
    )
  })

  it("round-trips the mixed-signal parity pack through serialized JSON for downstream handoff", () => {
    const serializedParityPack = serializeMixedSignalParityPack(createMixedSignalParityPack())
    const parsedParityPack = parseMixedSignalParityPack(serializedParityPack)

    expect(parsedParityPack).toEqual(createMixedSignalParityPack())
  })

  it("rejects parity packs whose fixtures do not map to exported presets", () => {
    const invalidParityPack = {
      ...createMixedSignalParityPack(),
      fixtures: [
        {
          ...MIXED_SIGNAL_PARITY_FIXTURES[0],
          presetId: "missing-preset",
        },
      ],
    }

    expect(() => parseMixedSignalParityPack(JSON.stringify(invalidParityPack))).toThrow(
      "Parity fixture presetId missing-preset is missing from presets.",
    )
  })

  it("indexes the parsed mixed-signal parity pack for preset and fixture lookup", () => {
    const parsedParityPack = parseMixedSignalParityPack(
      serializeMixedSignalParityPack(createMixedSignalParityPack()),
    )
    const indexedParityPack = indexMixedSignalParityPack(parsedParityPack)

    expect(Array.from(indexedParityPack.presetsById.keys())).toEqual(
      MIXED_SIGNAL_PRESETS.map((preset) => preset.id),
    )
    expect(Array.from(indexedParityPack.fixturesByPresetId.keys())).toEqual(
      MIXED_SIGNAL_PARITY_FIXTURES.map((fixture) => fixture.presetId),
    )
    expect(indexedParityPack.presetsById.get("adc-sampling")?.title).toBe("ADC Sampling Demo")
    expect(indexedParityPack.fixturesByPresetId.get("simple-pll")?.expectedMetrics[2]?.label).toBe(
      "Frequency Error",
    )
  })
})
