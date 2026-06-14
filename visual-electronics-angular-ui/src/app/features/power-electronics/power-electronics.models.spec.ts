import { describe, expect, it } from "vitest"

import {
  POWER_ELECTRONICS_PARITY_FIXTURES,
  createPowerElectronicsParityPack,
  indexPowerElectronicsParityPack,
  parsePowerElectronicsParityPack,
  serializePowerElectronicsParityPack,
} from "./power-electronics.fixtures"
import {
  POWER_ELECTRONICS_PRESETS,
  buildWorkingCircuit,
  calculateMetrics,
  generateWaveformSamples,
} from "./power-electronics.models"

describe("power electronics parity fixtures", () => {
  it.each(POWER_ELECTRONICS_PARITY_FIXTURES)(
    "matches expected outputs for $presetId",
    (fixture) => {
      const preset = POWER_ELECTRONICS_PRESETS.find(
        (candidate) => candidate.id === fixture.presetId,
      )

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

  it("applies input overrides and updates scene labels for power controls", () => {
    const updatedPreset = buildWorkingCircuit(POWER_ELECTRONICS_PRESETS[0], { vin: 30, duty: 62.5 })

    expect(updatedPreset.components[0]?.value).toBe(30)
    expect(updatedPreset.components[1]?.value).toBe(62.5)
    expect(updatedPreset.scene.find((primitive) => primitive.componentId === "vin")?.label).toBe(
      "Vin 30.00 V",
    )
    expect(updatedPreset.scene.find((primitive) => primitive.componentId === "duty")?.label).toBe(
      "Duty 62.50 %",
    )
  })

  it("exports a portable power parity pack with matching preset coverage", () => {
    const parityPack = createPowerElectronicsParityPack()

    expect(parityPack.formatVersion).toBe("phase-9-power-electronics-v1")
    expect(parityPack.domain).toBe("power-electronics")
    expect(parityPack.presets.map((preset) => preset.id)).toEqual(
      POWER_ELECTRONICS_PRESETS.map((preset) => preset.id),
    )
    expect(parityPack.fixtures.map((fixture) => fixture.presetId)).toEqual(
      POWER_ELECTRONICS_PARITY_FIXTURES.map((fixture) => fixture.presetId),
    )
  })

  it("round-trips the power parity pack through serialized JSON for downstream handoff", () => {
    const serializedParityPack = serializePowerElectronicsParityPack(
      createPowerElectronicsParityPack(),
    )
    const parsedParityPack = parsePowerElectronicsParityPack(serializedParityPack)

    expect(parsedParityPack).toEqual(createPowerElectronicsParityPack())
  })

  it("rejects parity packs whose fixtures do not map to exported presets", () => {
    const invalidParityPack = {
      ...createPowerElectronicsParityPack(),
      fixtures: [
        {
          ...POWER_ELECTRONICS_PARITY_FIXTURES[0],
          presetId: "missing-preset",
        },
      ],
    }

    expect(() => parsePowerElectronicsParityPack(JSON.stringify(invalidParityPack))).toThrow(
      "Parity fixture presetId missing-preset is missing from presets.",
    )
  })

  it("indexes the parsed power parity pack for preset and fixture lookup", () => {
    const parsedParityPack = parsePowerElectronicsParityPack(
      serializePowerElectronicsParityPack(createPowerElectronicsParityPack()),
    )
    const indexedParityPack = indexPowerElectronicsParityPack(parsedParityPack)

    expect(Array.from(indexedParityPack.presetsById.keys())).toEqual(
      POWER_ELECTRONICS_PRESETS.map((preset) => preset.id),
    )
    expect(Array.from(indexedParityPack.fixturesByPresetId.keys())).toEqual(
      POWER_ELECTRONICS_PARITY_FIXTURES.map((fixture) => fixture.presetId),
    )
    expect(indexedParityPack.presetsById.get("single-phase-inverter")?.title).toBe(
      "Single-Phase Inverter",
    )
    expect(
      indexedParityPack.fixturesByPresetId.get("thermal-design-power-stage")?.expectedMetrics[1]
        ?.label,
    ).toBe("Junction Temperature")
  })
})
