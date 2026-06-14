import { describe, expect, it } from "vitest"

import {
  SEMICONDUCTOR_MICROELECTRONICS_PARITY_FIXTURES,
  createSemiconductorMicroelectronicsParityPack,
  indexSemiconductorMicroelectronicsParityPack,
  parseSemiconductorMicroelectronicsParityPack,
  serializeSemiconductorMicroelectronicsParityPack,
} from "./semiconductor-microelectronics.fixtures"
import {
  SEMICONDUCTOR_MICROELECTRONICS_PRESETS,
  buildWorkingCircuit,
  calculateMetrics,
  generateWaveformSamples,
} from "./semiconductor-microelectronics.models"

describe("semiconductor microelectronics parity fixtures", () => {
  it.each(SEMICONDUCTOR_MICROELECTRONICS_PARITY_FIXTURES)(
    "matches expected outputs for $presetId",
    (fixture) => {
      const preset = SEMICONDUCTOR_MICROELECTRONICS_PRESETS.find(
        (candidate) => candidate.id === fixture.presetId,
      )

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
      expect(waveform).toHaveLength(fixture.waveformSampleCount)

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
    },
  )

  it("applies overrides and updates scene labels for semiconductor parameters", () => {
    const updatedPreset = buildWorkingCircuit(SEMICONDUCTOR_MICROELECTRONICS_PRESETS[0], {
      sourceVoltage: 1.05,
      seriesResistance: 0.33,
    })

    expect(
      updatedPreset.components.find((component) => component.id === "sourceVoltage")?.value,
    ).toBe(1.05)
    expect(
      updatedPreset.components.find((component) => component.id === "seriesResistance")?.value,
    ).toBe(0.33)
    expect(
      updatedPreset.scene.find((primitive) => primitive.componentId === "sourceVoltage")?.label,
    ).toBe("Source 1.05 V")
    expect(
      updatedPreset.scene.find((primitive) => primitive.componentId === "seriesResistance")?.label,
    ).toBe("Series resistor 0.33 kOhm")
  })

  it("exports a portable semiconductor parity pack with matching preset coverage", () => {
    const parityPack = createSemiconductorMicroelectronicsParityPack()

    expect(parityPack.formatVersion).toBe("phase-15-semiconductor-microelectronics-v1")
    expect(parityPack.domain).toBe("semiconductor-microelectronics")
    expect(parityPack.presets.map((preset) => preset.id)).toEqual(
      SEMICONDUCTOR_MICROELECTRONICS_PRESETS.map((preset) => preset.id),
    )
    expect(parityPack.fixtures.map((fixture) => fixture.presetId)).toEqual(
      SEMICONDUCTOR_MICROELECTRONICS_PARITY_FIXTURES.map((fixture) => fixture.presetId),
    )
  })

  it("round-trips the semiconductor parity pack through serialized JSON", () => {
    const serializedParityPack = serializeSemiconductorMicroelectronicsParityPack(
      createSemiconductorMicroelectronicsParityPack(),
    )
    const parsedParityPack = parseSemiconductorMicroelectronicsParityPack(serializedParityPack)

    expect(parsedParityPack).toEqual(createSemiconductorMicroelectronicsParityPack())
  })

  it("rejects parity packs whose fixtures do not map to exported presets", () => {
    const invalidParityPack = {
      ...createSemiconductorMicroelectronicsParityPack(),
      fixtures: [
        { ...SEMICONDUCTOR_MICROELECTRONICS_PARITY_FIXTURES[0], presetId: "missing-preset" },
      ],
    }

    expect(() =>
      parseSemiconductorMicroelectronicsParityPack(JSON.stringify(invalidParityPack)),
    ).toThrow("Parity fixture presetId missing-preset is missing from presets.")
  })

  it("indexes the parsed semiconductor parity pack for preset and fixture lookup", () => {
    const parsedParityPack = parseSemiconductorMicroelectronicsParityPack(
      serializeSemiconductorMicroelectronicsParityPack(
        createSemiconductorMicroelectronicsParityPack(),
      ),
    )
    const indexedParityPack = indexSemiconductorMicroelectronicsParityPack(parsedParityPack)

    expect(Array.from(indexedParityPack.presetsById.keys())).toEqual(
      SEMICONDUCTOR_MICROELECTRONICS_PRESETS.map((preset) => preset.id),
    )
    expect(Array.from(indexedParityPack.fixturesByPresetId.keys())).toEqual(
      SEMICONDUCTOR_MICROELECTRONICS_PARITY_FIXTURES.map((fixture) => fixture.presetId),
    )
    expect(indexedParityPack.presetsById.get("bjt-bias-network")?.title).toBe("BJT Bias Network")
    expect(
      indexedParityPack.fixturesByPresetId.get("common-emitter-amplifier")?.expectedMetrics[0]
        ?.label,
    ).toBe("Gain Magnitude")
  })
})
