import { describe, expect, it } from "vitest"

import {
  OPTOELECTRONICS_PHOTONICS_PARITY_FIXTURES,
  createOptoelectronicsPhotonicsParityPack,
  indexOptoelectronicsPhotonicsParityPack,
  parseOptoelectronicsPhotonicsParityPack,
  serializeOptoelectronicsPhotonicsParityPack,
} from "./optoelectronics-photonics.fixtures"
import {
  OPTOELECTRONICS_PHOTONICS_PRESETS,
  buildWorkingCircuit,
  calculateMetrics,
  generateWaveformSamples,
} from "./optoelectronics-photonics.models"

describe("optoelectronics photonics parity fixtures", () => {
  it.each(OPTOELECTRONICS_PHOTONICS_PARITY_FIXTURES)(
    "matches expected outputs for $presetId",
    (fixture) => {
      const preset = OPTOELECTRONICS_PHOTONICS_PRESETS.find(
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

  it("applies overrides and updates scene labels for optical parameters", () => {
    const updatedPreset = buildWorkingCircuit(OPTOELECTRONICS_PHOTONICS_PRESETS[0], {
      sourceVoltage: 3.55,
      driveCurrent: 20,
    })

    expect(
      updatedPreset.components.find((component) => component.id === "sourceVoltage")?.value,
    ).toBe(3.55)
    expect(
      updatedPreset.components.find((component) => component.id === "driveCurrent")?.value,
    ).toBe(20)
    expect(
      updatedPreset.scene.find((primitive) => primitive.componentId === "sourceVoltage")?.label,
    ).toBe("Source 3.55 V")
    expect(
      updatedPreset.scene.find((primitive) => primitive.componentId === "driveCurrent")?.label,
    ).toBe("Drive current 20.0 mA")
  })

  it("exports a portable optoelectronics parity pack with matching preset coverage", () => {
    const parityPack = createOptoelectronicsPhotonicsParityPack()

    expect(parityPack.formatVersion).toBe("phase-17-optoelectronics-photonics-v1")
    expect(parityPack.domain).toBe("optoelectronics-photonics")
    expect(parityPack.presets.map((preset) => preset.id)).toEqual(
      OPTOELECTRONICS_PHOTONICS_PRESETS.map((preset) => preset.id),
    )
    expect(parityPack.fixtures.map((fixture) => fixture.presetId)).toEqual(
      OPTOELECTRONICS_PHOTONICS_PARITY_FIXTURES.map((fixture) => fixture.presetId),
    )
  })

  it("round-trips the optoelectronics parity pack through serialized JSON", () => {
    const serializedParityPack = serializeOptoelectronicsPhotonicsParityPack(
      createOptoelectronicsPhotonicsParityPack(),
    )
    const parsedParityPack = parseOptoelectronicsPhotonicsParityPack(serializedParityPack)

    expect(parsedParityPack).toEqual(createOptoelectronicsPhotonicsParityPack())
  })

  it("rejects parity packs whose fixtures do not map to exported presets", () => {
    const invalidParityPack = {
      ...createOptoelectronicsPhotonicsParityPack(),
      fixtures: [{ ...OPTOELECTRONICS_PHOTONICS_PARITY_FIXTURES[0], presetId: "missing-preset" }],
    }

    expect(() =>
      parseOptoelectronicsPhotonicsParityPack(JSON.stringify(invalidParityPack)),
    ).toThrow("Parity fixture presetId missing-preset is missing from presets.")
  })

  it("indexes the parsed optoelectronics parity pack for preset and fixture lookup", () => {
    const parsedParityPack = parseOptoelectronicsPhotonicsParityPack(
      serializeOptoelectronicsPhotonicsParityPack(createOptoelectronicsPhotonicsParityPack()),
    )
    const indexedParityPack = indexOptoelectronicsPhotonicsParityPack(parsedParityPack)

    expect(Array.from(indexedParityPack.presetsById.keys())).toEqual(
      OPTOELECTRONICS_PHOTONICS_PRESETS.map((preset) => preset.id),
    )
    expect(Array.from(indexedParityPack.fixturesByPresetId.keys())).toEqual(
      OPTOELECTRONICS_PHOTONICS_PARITY_FIXTURES.map((fixture) => fixture.presetId),
    )
    expect(indexedParityPack.presetsById.get("photodiode-tia-sensing")?.title).toBe(
      "Photodiode TIA Sensing",
    )
    expect(
      indexedParityPack.fixturesByPresetId.get("optical-link-attenuation")?.expectedMetrics[0]
        ?.label,
    ).toBe("Path Loss")
  })
})
