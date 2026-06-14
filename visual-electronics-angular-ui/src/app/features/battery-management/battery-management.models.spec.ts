import { describe, expect, it } from "vitest"

import {
  BATTERY_MANAGEMENT_PARITY_FIXTURES,
  createBatteryManagementParityPack,
  indexBatteryManagementParityPack,
  parseBatteryManagementParityPack,
  serializeBatteryManagementParityPack,
} from "./battery-management.fixtures"
import {
  BATTERY_MANAGEMENT_PRESETS,
  buildWorkingCircuit,
  calculateMetrics,
  generateWaveformSamples,
} from "./battery-management.models"

describe("battery management parity fixtures", () => {
  it.each(BATTERY_MANAGEMENT_PARITY_FIXTURES)(
    "matches expected outputs for $presetId",
    (fixture) => {
      const preset = BATTERY_MANAGEMENT_PRESETS.find(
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

  it("applies input overrides and updates scene labels for battery controls", () => {
    const updatedPreset = buildWorkingCircuit(BATTERY_MANAGEMENT_PRESETS[0], {
      cell1: 4.02,
      packCurrent: 24,
    })

    expect(updatedPreset.components[0]?.value).toBe(4.02)
    expect(updatedPreset.components[3]?.value).toBe(24)
    expect(updatedPreset.scene.find((primitive) => primitive.componentId === "cell1")?.label).toBe(
      "Cell 1 4.02 V",
    )
    expect(
      updatedPreset.scene.find((primitive) => primitive.componentId === "packCurrent")?.label,
    ).toBe("Pack current 24.00 A")
  })

  it("exports a portable battery-management parity pack with matching preset coverage", () => {
    const parityPack = createBatteryManagementParityPack()

    expect(parityPack.formatVersion).toBe("phase-11-battery-management-v1")
    expect(parityPack.domain).toBe("battery-management")
    expect(parityPack.presets.map((preset) => preset.id)).toEqual(
      BATTERY_MANAGEMENT_PRESETS.map((preset) => preset.id),
    )
    expect(parityPack.fixtures.map((fixture) => fixture.presetId)).toEqual(
      BATTERY_MANAGEMENT_PARITY_FIXTURES.map((fixture) => fixture.presetId),
    )
  })

  it("round-trips the battery-management parity pack through serialized JSON for downstream handoff", () => {
    const serializedParityPack = serializeBatteryManagementParityPack(
      createBatteryManagementParityPack(),
    )
    const parsedParityPack = parseBatteryManagementParityPack(serializedParityPack)

    expect(parsedParityPack).toEqual(createBatteryManagementParityPack())
  })

  it("rejects parity packs whose fixtures do not map to exported presets", () => {
    const invalidParityPack = {
      ...createBatteryManagementParityPack(),
      fixtures: [
        {
          ...BATTERY_MANAGEMENT_PARITY_FIXTURES[0],
          presetId: "missing-preset",
        },
      ],
    }

    expect(() => parseBatteryManagementParityPack(JSON.stringify(invalidParityPack))).toThrow(
      "Parity fixture presetId missing-preset is missing from presets.",
    )
  })

  it("indexes the parsed battery-management parity pack for preset and fixture lookup", () => {
    const parsedParityPack = parseBatteryManagementParityPack(
      serializeBatteryManagementParityPack(createBatteryManagementParityPack()),
    )
    const indexedParityPack = indexBatteryManagementParityPack(parsedParityPack)

    expect(Array.from(indexedParityPack.presetsById.keys())).toEqual(
      BATTERY_MANAGEMENT_PRESETS.map((preset) => preset.id),
    )
    expect(Array.from(indexedParityPack.fixturesByPresetId.keys())).toEqual(
      BATTERY_MANAGEMENT_PARITY_FIXTURES.map((fixture) => fixture.presetId),
    )
    expect(indexedParityPack.presetsById.get("active-balancing-transfer")?.title).toBe(
      "Active Balancing Transfer",
    )
    expect(
      indexedParityPack.fixturesByPresetId.get("thermal-derating-charge")?.expectedMetrics[2]
        ?.label,
    ).toBe("Derated Current Limit")
  })
})
