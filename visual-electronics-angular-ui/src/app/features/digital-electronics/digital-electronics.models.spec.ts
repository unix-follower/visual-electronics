import { describe, expect, it } from "vitest"

import {
  DIGITAL_PARITY_FIXTURES,
  createDigitalParityPack,
  indexDigitalParityPack,
  parseDigitalParityPack,
  serializeDigitalParityPack,
} from "./digital-electronics.fixtures"
import {
  DIGITAL_PRESETS,
  buildWorkingCircuit,
  calculateMetrics,
  generateWaveformSamples,
} from "./digital-electronics.models"

describe("digital electronics parity fixtures", () => {
  it.each(DIGITAL_PARITY_FIXTURES)("matches expected outputs for $presetId", (fixture) => {
    const preset = DIGITAL_PRESETS.find((candidate) => candidate.id === fixture.presetId)

    if (!preset) {
      throw new Error(`Missing preset ${fixture.presetId}`)
    }

    const metrics = calculateMetrics(preset)
    const waveform = generateWaveformSamples(
      preset,
      fixture.waveformDurationNs,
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
      expect(waveform[checkpoint.sampleIndex]?.signals).toEqual(checkpoint.expectedSignals)
    })
  })

  it("applies input overrides and updates scene labels for digital controls", () => {
    const updatedPreset = buildWorkingCircuit(DIGITAL_PRESETS[0], { a: 0, b: 1 })

    expect(updatedPreset.components[0]?.value).toBe(0)
    expect(updatedPreset.components[1]?.value).toBe(1)
    expect(updatedPreset.scene.find((primitive) => primitive.componentId === "a")?.label).toBe(
      "A 0",
    )
    expect(updatedPreset.scene.find((primitive) => primitive.componentId === "b")?.label).toBe(
      "B 1",
    )
  })

  it("exports a portable parity pack with matching preset coverage", () => {
    const parityPack = createDigitalParityPack()

    expect(parityPack.formatVersion).toBe("phase-3-digital-v1")
    expect(parityPack.domain).toBe("digital-electronics")
    expect(parityPack.presets.map((preset) => preset.id)).toEqual(
      DIGITAL_PRESETS.map((preset) => preset.id),
    )
    expect(parityPack.fixtures.map((fixture) => fixture.presetId)).toEqual(
      DIGITAL_PARITY_FIXTURES.map((fixture) => fixture.presetId),
    )
  })

  it("round-trips the parity pack through serialized JSON for downstream handoff", () => {
    const serializedParityPack = serializeDigitalParityPack(createDigitalParityPack())
    const parsedParityPack = parseDigitalParityPack(serializedParityPack)

    expect(parsedParityPack).toEqual(createDigitalParityPack())
  })

  it("rejects parity packs whose fixtures do not map to exported presets", () => {
    const invalidParityPack = {
      ...createDigitalParityPack(),
      fixtures: [
        {
          ...DIGITAL_PARITY_FIXTURES[0],
          presetId: "missing-preset",
        },
      ],
    }

    expect(() => parseDigitalParityPack(JSON.stringify(invalidParityPack))).toThrow(
      "Parity fixture presetId missing-preset is missing from presets.",
    )
  })

  it("indexes the parsed parity pack for digital preset and fixture lookup", () => {
    const parsedParityPack = parseDigitalParityPack(
      serializeDigitalParityPack(createDigitalParityPack()),
    )
    const indexedParityPack = indexDigitalParityPack(parsedParityPack)

    expect(Array.from(indexedParityPack.presetsById.keys())).toEqual(
      DIGITAL_PRESETS.map((preset) => preset.id),
    )
    expect(Array.from(indexedParityPack.fixturesByPresetId.keys())).toEqual(
      DIGITAL_PARITY_FIXTURES.map((fixture) => fixture.presetId),
    )
    expect(indexedParityPack.presetsById.get("full-adder")?.title).toBe("Full Adder")
    expect(
      indexedParityPack.fixturesByPresetId.get("two-bit-counter")?.expectedMetrics[1]?.label,
    ).toBe("Next Count")
  })
})
