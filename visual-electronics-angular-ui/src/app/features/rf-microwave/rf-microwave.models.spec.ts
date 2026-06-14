import { describe, expect, it } from "vitest"

import {
  RF_MICROWAVE_PARITY_FIXTURES,
  createRfMicrowaveParityPack,
  indexRfMicrowaveParityPack,
  parseRfMicrowaveParityPack,
  serializeRfMicrowaveParityPack,
} from "./rf-microwave.fixtures"
import {
  RF_MICROWAVE_PRESETS,
  buildWorkingCircuit,
  calculateMetrics,
  generateSweepSamples,
  generateWaveformSamples,
} from "./rf-microwave.models"

describe("rf microwave parity fixtures", () => {
  it.each(RF_MICROWAVE_PARITY_FIXTURES)("matches expected outputs for $presetId", (fixture) => {
    const preset = RF_MICROWAVE_PRESETS.find((candidate) => candidate.id === fixture.presetId)

    if (!preset) {
      throw new Error(`Missing preset ${fixture.presetId}`)
    }

    const metrics = calculateMetrics(preset)
    const waveform = generateWaveformSamples(
      preset,
      fixture.waveformDurationNs,
      fixture.waveformSampleCount,
    )
    const sweep = generateSweepSamples(preset, fixture.sweepSampleCount)

    expect(metrics).toHaveLength(fixture.expectedMetrics.length)
    expect(waveform).toHaveLength(fixture.waveformSampleCount)
    expect(sweep).toHaveLength(fixture.sweepSampleCount)

    fixture.expectedMetrics.forEach((expectedMetric, index) => {
      expect(metrics[index]?.label).toBe(expectedMetric.label)
      expect(metrics[index]?.unit).toBe(expectedMetric.unit)
      expect(metrics[index]?.value ?? 0).toBeCloseTo(expectedMetric.value, 3)
    })

    fixture.waveformCheckpoints.forEach((checkpoint) => {
      const actualSignals = waveform[checkpoint.sampleIndex]?.signals

      expect(actualSignals).toBeTruthy()
      Object.entries(checkpoint.expectedSignals).forEach(([signalId, expectedValue]) => {
        expect(actualSignals?.[signalId] ?? 0).toBeCloseTo(expectedValue, 3)
      })
    })

    fixture.sweepCheckpoints.forEach((checkpoint) => {
      const actualTraces = sweep[checkpoint.sampleIndex]?.traces

      expect(actualTraces).toBeTruthy()
      Object.entries(checkpoint.expectedTraces).forEach(([traceId, expectedValue]) => {
        expect(actualTraces?.[traceId] ?? 0).toBeCloseTo(expectedValue, 3)
      })
    })
  })

  it("applies input overrides and updates scene labels for rf controls", () => {
    const updatedPreset = buildWorkingCircuit(RF_MICROWAVE_PRESETS[0], { zs: 62.5, zl: 48.5 })

    expect(updatedPreset.components[0]?.value).toBe(62.5)
    expect(updatedPreset.components[1]?.value).toBe(48.5)
    expect(updatedPreset.scene.find((primitive) => primitive.componentId === "zs")?.label).toBe(
      "Zs 62.50 Ohm",
    )
    expect(updatedPreset.scene.find((primitive) => primitive.componentId === "zl")?.label).toBe(
      "Zl 48.50 Ohm",
    )
  })

  it("exports a portable rf parity pack with matching preset coverage", () => {
    const parityPack = createRfMicrowaveParityPack()

    expect(parityPack.formatVersion).toBe("phase-7-rf-microwave-v1")
    expect(parityPack.domain).toBe("rf-microwave")
    expect(parityPack.presets.map((preset) => preset.id)).toEqual(
      RF_MICROWAVE_PRESETS.map((preset) => preset.id),
    )
    expect(parityPack.fixtures.map((fixture) => fixture.presetId)).toEqual(
      RF_MICROWAVE_PARITY_FIXTURES.map((fixture) => fixture.presetId),
    )
  })

  it("round-trips the rf parity pack through serialized JSON for downstream handoff", () => {
    const serializedParityPack = serializeRfMicrowaveParityPack(createRfMicrowaveParityPack())
    const parsedParityPack = parseRfMicrowaveParityPack(serializedParityPack)

    expect(parsedParityPack).toEqual(createRfMicrowaveParityPack())
  })

  it("rejects parity packs whose fixtures do not map to exported presets", () => {
    const invalidParityPack = {
      ...createRfMicrowaveParityPack(),
      fixtures: [
        {
          ...RF_MICROWAVE_PARITY_FIXTURES[0],
          presetId: "missing-preset",
        },
      ],
    }

    expect(() => parseRfMicrowaveParityPack(JSON.stringify(invalidParityPack))).toThrow(
      "Parity fixture presetId missing-preset is missing from presets.",
    )
  })

  it("indexes the parsed rf parity pack for preset and fixture lookup", () => {
    const parsedParityPack = parseRfMicrowaveParityPack(
      serializeRfMicrowaveParityPack(createRfMicrowaveParityPack()),
    )
    const indexedParityPack = indexRfMicrowaveParityPack(parsedParityPack)

    expect(Array.from(indexedParityPack.presetsById.keys())).toEqual(
      RF_MICROWAVE_PRESETS.map((preset) => preset.id),
    )
    expect(Array.from(indexedParityPack.fixturesByPresetId.keys())).toEqual(
      RF_MICROWAVE_PARITY_FIXTURES.map((fixture) => fixture.presetId),
    )
    expect(indexedParityPack.presetsById.get("rf-band-pass-filter")?.title).toBe(
      "Passive RF Band-Pass Filter",
    )
    expect(
      indexedParityPack.fixturesByPresetId.get("antenna-match-basics")?.expectedMetrics[3]?.label,
    ).toBe("Return Loss")
  })
})
