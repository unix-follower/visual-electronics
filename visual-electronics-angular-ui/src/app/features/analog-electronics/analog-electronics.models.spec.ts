import { describe, expect, it } from "vitest"

import {
  ANALOG_PARITY_FIXTURES,
  createAnalogParityPack,
  indexAnalogParityPack,
  parseAnalogParityPack,
  serializeAnalogParityPack,
} from "./analog-electronics.fixtures"
import {
  ANALOG_PRESETS,
  calculateMetrics,
  generateWaveformSamples,
} from "./analog-electronics.models"

describe("analog electronics parity fixtures", () => {
  it.each(ANALOG_PARITY_FIXTURES)("matches expected outputs for $presetId", (fixture) => {
    const preset = ANALOG_PRESETS.find((candidate) => candidate.id === fixture.presetId)

    if (!preset) {
      throw new Error(`Missing preset ${fixture.presetId}`)
    }

    const metrics = calculateMetrics(preset)
    const waveform = generateWaveformSamples(
      preset,
      fixture.waveformDurationMs,
      fixture.waveformSampleCount,
    )

    expect(metrics).toHaveLength(fixture.expectedMetrics.length)

    fixture.expectedMetrics.forEach((expectedMetric, index) => {
      expect(metrics[index]?.label).toBe(expectedMetric.label)
      expect(metrics[index]?.unit).toBe(expectedMetric.unit)
      expect(metrics[index]?.value ?? 0).toBeCloseTo(expectedMetric.value, 6)
    })

    fixture.waveformCheckpoints.forEach((checkpoint) => {
      expect(waveform[checkpoint.sampleIndex]?.value ?? 0).toBeCloseTo(checkpoint.expectedValue, 6)
    })
  })

  it("exports a portable parity pack with matching preset coverage", () => {
    const parityPack = createAnalogParityPack()

    expect(parityPack.formatVersion).toBe("phase-1-analog-v1")
    expect(parityPack.domain).toBe("analog-electronics")
    expect(parityPack.presets.map((preset) => preset.id)).toEqual(
      ANALOG_PRESETS.map((preset) => preset.id),
    )
    expect(parityPack.fixtures.map((fixture) => fixture.presetId)).toEqual(
      ANALOG_PARITY_FIXTURES.map((fixture) => fixture.presetId),
    )
  })

  it("round-trips the parity pack through serialized JSON for desktop handoff", () => {
    const serializedParityPack = serializeAnalogParityPack(createAnalogParityPack())
    const parsedParityPack = parseAnalogParityPack(serializedParityPack)

    expect(parsedParityPack).toEqual(createAnalogParityPack())
  })

  it("rejects parity packs whose fixtures do not map to exported presets", () => {
    const invalidParityPack = {
      ...createAnalogParityPack(),
      fixtures: [
        {
          ...ANALOG_PARITY_FIXTURES[0],
          presetId: "missing-preset",
        },
      ],
    }

    expect(() => parseAnalogParityPack(JSON.stringify(invalidParityPack))).toThrow(
      "Parity fixture presetId missing-preset is missing from presets.",
    )
  })

  it("indexes the parsed parity pack for downstream preset and fixture lookup", () => {
    const parsedParityPack = parseAnalogParityPack(
      serializeAnalogParityPack(createAnalogParityPack()),
    )
    const indexedParityPack = indexAnalogParityPack(parsedParityPack)

    expect(Array.from(indexedParityPack.presetsById.keys())).toEqual(
      ANALOG_PRESETS.map((preset) => preset.id),
    )
    expect(Array.from(indexedParityPack.fixturesByPresetId.keys())).toEqual(
      ANALOG_PARITY_FIXTURES.map((fixture) => fixture.presetId),
    )
    expect(indexedParityPack.presetsById.get("rc-low-pass")?.title).toBe("RC Low-Pass Filter")
    expect(
      indexedParityPack.fixturesByPresetId.get("op-amp-stage")?.expectedMetrics[0]?.label,
    ).toBe("Closed-Loop Gain")
  })
})
