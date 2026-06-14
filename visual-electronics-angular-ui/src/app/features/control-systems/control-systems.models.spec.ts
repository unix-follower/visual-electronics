import { describe, expect, it } from "vitest"

import {
  CONTROL_SYSTEMS_PARITY_FIXTURES,
  createControlSystemsParityPack,
  indexControlSystemsParityPack,
  parseControlSystemsParityPack,
  serializeControlSystemsParityPack,
} from "./control-systems.fixtures"
import {
  CONTROL_SYSTEMS_PRESETS,
  buildWorkingCircuit,
  calculateMetrics,
  generateWaveformSamples,
} from "./control-systems.models"

describe("control systems parity fixtures", () => {
  it.each(CONTROL_SYSTEMS_PARITY_FIXTURES)("matches expected outputs for $presetId", (fixture) => {
    const preset = CONTROL_SYSTEMS_PRESETS.find((candidate) => candidate.id === fixture.presetId)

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
  })

  it("applies overrides and updates scene labels for control parameters", () => {
    const updatedPreset = buildWorkingCircuit(CONTROL_SYSTEMS_PRESETS[0], {
      kp: 2.1,
      plantTau: 1.2,
      limit: 1.6,
    })

    expect(updatedPreset.components.find((component) => component.id === "kp")?.value).toBe(2.1)
    expect(updatedPreset.components.find((component) => component.id === "plantTau")?.value).toBe(
      1.2,
    )
    expect(updatedPreset.scene.find((primitive) => primitive.componentId === "kp")?.label).toBe(
      "Kp 2.10",
    )
    expect(
      updatedPreset.scene.find((primitive) => primitive.componentId === "plantTau")?.label,
    ).toBe("Plant tau 1.20 s")
  })

  it("exports a portable control-systems parity pack with matching preset coverage", () => {
    const parityPack = createControlSystemsParityPack()

    expect(parityPack.formatVersion).toBe("phase-13-control-systems-v1")
    expect(parityPack.domain).toBe("control-systems")
    expect(parityPack.presets.map((preset) => preset.id)).toEqual(
      CONTROL_SYSTEMS_PRESETS.map((preset) => preset.id),
    )
    expect(parityPack.fixtures.map((fixture) => fixture.presetId)).toEqual(
      CONTROL_SYSTEMS_PARITY_FIXTURES.map((fixture) => fixture.presetId),
    )
  })

  it("round-trips the control-systems parity pack through serialized JSON", () => {
    const serializedParityPack = serializeControlSystemsParityPack(createControlSystemsParityPack())
    const parsedParityPack = parseControlSystemsParityPack(serializedParityPack)

    expect(parsedParityPack).toEqual(createControlSystemsParityPack())
  })

  it("rejects parity packs whose fixtures do not map to exported presets", () => {
    const invalidParityPack = {
      ...createControlSystemsParityPack(),
      fixtures: [{ ...CONTROL_SYSTEMS_PARITY_FIXTURES[0], presetId: "missing-preset" }],
    }

    expect(() => parseControlSystemsParityPack(JSON.stringify(invalidParityPack))).toThrow(
      "Parity fixture presetId missing-preset is missing from presets.",
    )
  })

  it("indexes the parsed control-systems parity pack for preset and fixture lookup", () => {
    const parsedParityPack = parseControlSystemsParityPack(
      serializeControlSystemsParityPack(createControlSystemsParityPack()),
    )
    const indexedParityPack = indexControlSystemsParityPack(parsedParityPack)

    expect(Array.from(indexedParityPack.presetsById.keys())).toEqual(
      CONTROL_SYSTEMS_PRESETS.map((preset) => preset.id),
    )
    expect(Array.from(indexedParityPack.fixturesByPresetId.keys())).toEqual(
      CONTROL_SYSTEMS_PARITY_FIXTURES.map((fixture) => fixture.presetId),
    )
    expect(indexedParityPack.presetsById.get("pid-position-servo")?.title).toBe(
      "PID Position Servo",
    )
    expect(
      indexedParityPack.fixturesByPresetId.get("saturation-limited-servo")?.expectedMetrics[2]
        ?.label,
    ).toBe("Overshoot")
  })
})
