import { describe, expect, it } from "vitest"

import {
  PCB_DESIGN_PARITY_FIXTURES,
  createPcbDesignParityPack,
  indexPcbDesignParityPack,
  parsePcbDesignParityPack,
  serializePcbDesignParityPack,
} from "./pcb-design.fixtures"
import {
  PCB_DESIGN_PRESETS,
  buildWorkingBoard,
  calculateMetrics,
  generateWaveformSamples,
} from "./pcb-design.models"

describe("pcb design parity fixtures", () => {
  it.each(PCB_DESIGN_PARITY_FIXTURES)("matches expected outputs for $presetId", (fixture) => {
    const preset = PCB_DESIGN_PRESETS.find((candidate) => candidate.id === fixture.presetId)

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

  it("applies overrides and updates scene labels for board parameters", () => {
    const updatedPreset = buildWorkingBoard(PCB_DESIGN_PRESETS[0], {
      traceWidth: 0.22,
      routeLength: 52,
    })

    expect(updatedPreset.components.find((component) => component.id === "traceWidth")?.value).toBe(
      0.22,
    )
    expect(
      updatedPreset.components.find((component) => component.id === "routeLength")?.value,
    ).toBe(52)
    expect(
      updatedPreset.scene.find((primitive) => primitive.componentId === "traceWidth")?.label,
    ).toBe("Trace width 0.22 mm")
    expect(
      updatedPreset.scene.find((primitive) => primitive.componentId === "routeLength")?.label,
    ).toBe("Route length 52.0 mm")
  })

  it("exports a portable PCB parity pack with matching preset coverage", () => {
    const parityPack = createPcbDesignParityPack()

    expect(parityPack.formatVersion).toBe("phase-19-pcb-design-v1")
    expect(parityPack.domain).toBe("pcb-design")
    expect(parityPack.presets.map((preset) => preset.id)).toEqual(
      PCB_DESIGN_PRESETS.map((preset) => preset.id),
    )
    expect(parityPack.fixtures.map((fixture) => fixture.presetId)).toEqual(
      PCB_DESIGN_PARITY_FIXTURES.map((fixture) => fixture.presetId),
    )
  })

  it("round-trips the PCB parity pack through serialized JSON", () => {
    const serializedParityPack = serializePcbDesignParityPack(createPcbDesignParityPack())
    const parsedParityPack = parsePcbDesignParityPack(serializedParityPack)

    expect(parsedParityPack).toEqual(createPcbDesignParityPack())
  })

  it("rejects parity packs whose fixtures do not map to exported presets", () => {
    const invalidParityPack = {
      ...createPcbDesignParityPack(),
      fixtures: [{ ...PCB_DESIGN_PARITY_FIXTURES[0], presetId: "missing-preset" }],
    }

    expect(() => parsePcbDesignParityPack(JSON.stringify(invalidParityPack))).toThrow(
      "Parity fixture presetId missing-preset is missing from presets.",
    )
  })

  it("indexes the parsed PCB parity pack for preset and fixture lookup", () => {
    const parsedParityPack = parsePcbDesignParityPack(
      serializePcbDesignParityPack(createPcbDesignParityPack()),
    )
    const indexedParityPack = indexPcbDesignParityPack(parsedParityPack)

    expect(Array.from(indexedParityPack.presetsById.keys())).toEqual(
      PCB_DESIGN_PRESETS.map((preset) => preset.id),
    )
    expect(Array.from(indexedParityPack.fixturesByPresetId.keys())).toEqual(
      PCB_DESIGN_PARITY_FIXTURES.map((fixture) => fixture.presetId),
    )
    expect(indexedParityPack.presetsById.get("decoupling-return-path")?.title).toBe(
      "Decoupling Return Path",
    )
    expect(
      indexedParityPack.fixturesByPresetId.get("emi-crosstalk-guarding")?.expectedMetrics[0]?.label,
    ).toBe("Crosstalk")
  })
})
