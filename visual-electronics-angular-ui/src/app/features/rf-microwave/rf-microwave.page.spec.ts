// @vitest-environment jsdom

import { readFile } from "node:fs/promises"

import { ɵresolveComponentResources as resolveComponentResources } from "@angular/core"
import { getTestBed, TestBed } from "@angular/core/testing"
import { BrowserTestingModule, platformBrowserTesting } from "@angular/platform-browser/testing"
import { afterEach, beforeEach, describe, expect, it } from "vitest"

import { RfMicrowavePage } from "./rf-microwave.page"

if (
  !(globalThis as { __rfPageTestEnvironmentInitialized?: boolean })
    .__rfPageTestEnvironmentInitialized
) {
  getTestBed().initTestEnvironment(BrowserTestingModule, platformBrowserTesting())
  ;(
    globalThis as { __rfPageTestEnvironmentInitialized?: boolean }
  ).__rfPageTestEnvironmentInitialized = true
}

describe("RfMicrowavePage", () => {
  beforeEach(async () => {
    await resolveComponentResources((url) => readFile(new URL(url, import.meta.url), "utf8"))

    await TestBed.configureTestingModule({
      imports: [RfMicrowavePage],
    }).compileComponents()
  })

  afterEach(() => {
    TestBed.resetTestingModule()
  })

  it("renders the phase 7 shell with preset and preview sections", async () => {
    const fixture = TestBed.createComponent(RfMicrowavePage)
    fixture.detectChanges()
    await fixture.whenStable()

    const compiled = fixture.nativeElement as HTMLElement

    expect(compiled.textContent).toContain("RF & microwave workbench")
    expect(compiled.textContent).toContain("Impedance Matching Network")
    expect(compiled.textContent).toContain("Schematic preview")
    expect(compiled.textContent).toContain("Component editor")
    expect(compiled.textContent).toContain("Analysis settings")
    expect(compiled.textContent).toContain("Preset scenarios")
    expect(compiled.textContent).toContain("Time-domain preview")
    expect(compiled.textContent).toContain("Frequency preview")
    expect(compiled.textContent).toContain("Waveform scope")
    expect(compiled.textContent).toContain("Spectrum readout")
    expect(compiled.textContent).toContain("Marker readout")
    expect(compiled.textContent).toContain("Capture reference")
    expect(
      compiled.querySelector('canvas[aria-label="Canvas preview of the selected RF circuit"]'),
    ).toBeTruthy()
    expect(
      compiled.querySelector('section[aria-label="Waveform instrument display"] svg'),
    ).toBeTruthy()
    expect(
      compiled.querySelector('section[aria-label="Frequency instrument display"] svg'),
    ).toBeTruthy()
    expect(compiled.querySelector('div[aria-label="Waveform marker selector"] button')).toBeTruthy()
    expect(
      compiled.querySelector('div[aria-label="Frequency marker selector"] button'),
    ).toBeTruthy()
  })

  it("updates instrument readouts when marker selection changes", async () => {
    const fixture = TestBed.createComponent(RfMicrowavePage)
    fixture.detectChanges()
    await fixture.whenStable()

    const compiled = fixture.nativeElement as HTMLElement
    const waveformReadout = compiled.querySelector(
      'section[aria-label="Waveform instrument display"] .rf-page__instrument-readout span',
    ) as HTMLElement
    const frequencyReadout = compiled.querySelector(
      'section[aria-label="Frequency instrument display"] .rf-page__instrument-readout span',
    ) as HTMLElement
    const waveformButtons = Array.from(
      compiled.querySelectorAll('div[aria-label="Waveform marker selector"] button'),
    ) as HTMLButtonElement[]
    const frequencyButtons = Array.from(
      compiled.querySelectorAll('div[aria-label="Frequency marker selector"] button'),
    ) as HTMLButtonElement[]

    const initialWaveformText = waveformReadout.textContent
    const initialFrequencyText = frequencyReadout.textContent

    waveformButtons[0]?.dispatchEvent(
      new KeyboardEvent("keydown", { key: "ArrowRight", bubbles: true }),
    )
    fixture.detectChanges()
    await fixture.whenStable()

    const updatedWaveformButtons = Array.from(
      compiled.querySelectorAll('div[aria-label="Waveform marker selector"] button'),
    ) as HTMLButtonElement[]

    expect(waveformReadout.textContent).not.toBe(initialWaveformText)
    expect(
      updatedWaveformButtons.some((button) => button.getAttribute("aria-pressed") === "true"),
    ).toBe(true)

    frequencyButtons[1]?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const updatedFrequencyButtons = Array.from(
      compiled.querySelectorAll('div[aria-label="Frequency marker selector"] button'),
    ) as HTMLButtonElement[]

    expect(frequencyReadout.textContent).not.toBe(initialFrequencyText)
    expect(updatedFrequencyButtons[1]?.getAttribute("aria-pressed")).toBe("true")
  })

  it("tracks instrument markers from plot pointer movement", async () => {
    const fixture = TestBed.createComponent(RfMicrowavePage)
    fixture.detectChanges()
    await fixture.whenStable()

    const compiled = fixture.nativeElement as HTMLElement
    const waveformSvg = compiled.querySelector('svg[aria-label="RF waveform traces"]') as SVGElement
    const sweepSvg = compiled.querySelector('svg[aria-label="RF sweep bars"]') as SVGElement
    const waveformReadout = compiled.querySelector(
      'section[aria-label="Waveform instrument display"] .rf-page__instrument-readout span',
    ) as HTMLElement
    const sweepReadout = compiled.querySelector(
      'section[aria-label="Frequency instrument display"] .rf-page__instrument-readout span',
    ) as HTMLElement

    const initialWaveformText = waveformReadout.textContent
    const initialSweepText = sweepReadout.textContent

    Object.defineProperty(waveformSvg, "getBoundingClientRect", {
      value: () => ({
        left: 0,
        width: 100,
        top: 0,
        height: 100,
        right: 100,
        bottom: 100,
        x: 0,
        y: 0,
        toJSON: () => ({}),
      }),
    })
    Object.defineProperty(sweepSvg, "getBoundingClientRect", {
      value: () => ({
        left: 0,
        width: 100,
        top: 0,
        height: 100,
        right: 100,
        bottom: 100,
        x: 0,
        y: 0,
        toJSON: () => ({}),
      }),
    })

    waveformSvg.dispatchEvent(new MouseEvent("mousemove", { bubbles: true, clientX: 100 }))
    fixture.detectChanges()
    await fixture.whenStable()

    expect(waveformReadout.textContent).not.toBe(initialWaveformText)

    sweepSvg.dispatchEvent(new MouseEvent("mousemove", { bubbles: true, clientX: 100 }))
    fixture.detectChanges()
    await fixture.whenStable()

    expect(sweepReadout.textContent).not.toBe(initialSweepText)
  })

  it("captures a reference marker and shows comparison deltas", async () => {
    const fixture = TestBed.createComponent(RfMicrowavePage)
    fixture.detectChanges()
    await fixture.whenStable()

    const compiled = fixture.nativeElement as HTMLElement
    const waveformCaptureButton = compiled.querySelector(
      'section[aria-label="Waveform instrument display"] .rf-page__compare-button',
    ) as HTMLButtonElement
    const sweepCaptureButton = compiled.querySelector(
      'section[aria-label="Frequency instrument display"] .rf-page__compare-button',
    ) as HTMLButtonElement
    const waveformMarkerButtons = Array.from(
      compiled.querySelectorAll('div[aria-label="Waveform marker selector"] button'),
    ) as HTMLButtonElement[]
    const sweepMarkerButtons = Array.from(
      compiled.querySelectorAll('div[aria-label="Frequency marker selector"] button'),
    ) as HTMLButtonElement[]

    waveformCaptureButton.click()
    sweepCaptureButton.click()
    fixture.detectChanges()
    await fixture.whenStable()

    waveformMarkerButtons[waveformMarkerButtons.length - 1]?.click()
    sweepMarkerButtons[sweepMarkerButtons.length - 1]?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    expect(compiled.querySelector('div[aria-label="Waveform comparison panel"]')).toBeTruthy()
    expect(compiled.querySelector('div[aria-label="Frequency comparison panel"]')).toBeTruthy()
    expect(compiled.querySelector("line.rf-page__marker-line--reference")).toBeTruthy()
    expect(compiled.querySelector("rect.rf-page__spectrum-reference-bar")).toBeTruthy()
    expect(compiled.textContent).toContain("Reference lock")
    expect(compiled.textContent).toContain("Delta from")
    expect(compiled.textContent).toMatch(/[+-]\d/)
  })

  it("applies guided preset actions and restores baseline metrics on reset", async () => {
    const fixture = TestBed.createComponent(RfMicrowavePage)
    fixture.detectChanges()
    await fixture.whenStable()

    const compiled = fixture.nativeElement as HTMLElement
    const scenarioButtons = Array.from(
      compiled.querySelectorAll("button.rf-page__scenario-action"),
    ) as HTMLButtonElement[]
    const resetButton = compiled.querySelector(
      "button.rf-page__scenario-reset",
    ) as HTMLButtonElement

    const initialReturnLoss = readMetricValue(compiled, "Return Loss")
    const initialVswr = readMetricValue(compiled, "VSWR")

    scenarioButtons.find((button) => button.textContent?.includes("Tighten the match"))?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const tightenedReturnLoss = readMetricValue(compiled, "Return Loss")
    const tightenedVswr = readMetricValue(compiled, "VSWR")

    expect(tightenedReturnLoss).not.toBe(initialReturnLoss)
    expect(tightenedVswr).not.toBe(initialVswr)

    resetButton.click()
    fixture.detectChanges()
    await fixture.whenStable()

    expect(readMetricValue(compiled, "Return Loss")).toBe(initialReturnLoss)
    expect(readMetricValue(compiled, "VSWR")).toBe(initialVswr)
  })

  it("applies band-pass filter scenarios and restores baseline metrics on reset", async () => {
    const fixture = TestBed.createComponent(RfMicrowavePage)
    fixture.detectChanges()
    await fixture.whenStable()

    const compiled = fixture.nativeElement as HTMLElement
    const bandPassPresetButton = Array.from(
      compiled.querySelectorAll(".rf-page__preset-button"),
    ).find((button) => button.textContent?.includes("Band-Pass Filter")) as
      | HTMLButtonElement
      | undefined

    bandPassPresetButton?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const scenarioButtons = Array.from(
      compiled.querySelectorAll("button.rf-page__scenario-action"),
    ) as HTMLButtonElement[]
    const resetButton = compiled.querySelector(
      "button.rf-page__scenario-reset",
    ) as HTMLButtonElement

    const initialBandwidth = readMetricValue(compiled, "Bandwidth")
    const initialInsertionLoss = readMetricValue(compiled, "Insertion Loss")

    scenarioButtons.find((button) => button.textContent?.includes("Narrow the pass-band"))?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const narrowedBandwidth = readMetricValue(compiled, "Bandwidth")
    const narrowedInsertionLoss = readMetricValue(compiled, "Insertion Loss")

    expect(narrowedBandwidth).not.toBe(initialBandwidth)
    expect(narrowedInsertionLoss).not.toBe(initialInsertionLoss)

    resetButton.click()
    fixture.detectChanges()
    await fixture.whenStable()

    expect(readMetricValue(compiled, "Bandwidth")).toBe(initialBandwidth)
    expect(readMetricValue(compiled, "Insertion Loss")).toBe(initialInsertionLoss)
  })

  it("applies transmission-line scenarios and restores baseline metrics on reset", async () => {
    const fixture = TestBed.createComponent(RfMicrowavePage)
    fixture.detectChanges()
    await fixture.whenStable()

    const compiled = fixture.nativeElement as HTMLElement
    const transmissionPresetButton = Array.from(
      compiled.querySelectorAll(".rf-page__preset-button"),
    ).find((button) => button.textContent?.includes("Transmission Line Mismatch")) as
      | HTMLButtonElement
      | undefined

    transmissionPresetButton?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const scenarioButtons = Array.from(
      compiled.querySelectorAll("button.rf-page__scenario-action"),
    ) as HTMLButtonElement[]
    const resetButton = compiled.querySelector(
      "button.rf-page__scenario-reset",
    ) as HTMLButtonElement

    const initialDelay = readMetricValue(compiled, "Delay")

    scenarioButtons.find((button) => button.textContent?.includes("Lengthen the line"))?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const stretchedDelay = readMetricValue(compiled, "Delay")

    expect(stretchedDelay).not.toBe(initialDelay)

    resetButton.click()
    fixture.detectChanges()
    await fixture.whenStable()

    expect(readMetricValue(compiled, "Delay")).toBe(initialDelay)
  })

  it("applies mixer scenarios and restores baseline metrics on reset", async () => {
    const fixture = TestBed.createComponent(RfMicrowavePage)
    fixture.detectChanges()
    await fixture.whenStable()

    const compiled = fixture.nativeElement as HTMLElement
    const mixerPresetButton = Array.from(compiled.querySelectorAll(".rf-page__preset-button")).find(
      (button) => button.textContent?.includes("Mixer Downconversion"),
    ) as HTMLButtonElement | undefined

    mixerPresetButton?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const scenarioButtons = Array.from(
      compiled.querySelectorAll("button.rf-page__scenario-action"),
    ) as HTMLButtonElement[]
    const resetButton = compiled.querySelector(
      "button.rf-page__scenario-reset",
    ) as HTMLButtonElement

    const initialIfFrequency = readMetricValue(compiled, "IF Frequency")
    const initialConversionLoss = readMetricValue(compiled, "Conversion Loss")

    scenarioButtons.find((button) => button.textContent?.includes("Tighten IF spacing"))?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const tightenedIfFrequency = readMetricValue(compiled, "IF Frequency")
    const tightenedConversionLoss = readMetricValue(compiled, "Conversion Loss")

    expect(tightenedIfFrequency).not.toBe(initialIfFrequency)
    expect(tightenedConversionLoss).not.toBe(initialConversionLoss)

    resetButton.click()
    fixture.detectChanges()
    await fixture.whenStable()

    expect(readMetricValue(compiled, "IF Frequency")).toBe(initialIfFrequency)
    expect(readMetricValue(compiled, "Conversion Loss")).toBe(initialConversionLoss)
  })

  it("applies antenna scenarios and restores baseline metrics on reset", async () => {
    const fixture = TestBed.createComponent(RfMicrowavePage)
    fixture.detectChanges()
    await fixture.whenStable()

    const compiled = fixture.nativeElement as HTMLElement
    const antennaPresetButton = Array.from(
      compiled.querySelectorAll(".rf-page__preset-button"),
    ).find((button) => button.textContent?.includes("Antenna Match Basics")) as
      | HTMLButtonElement
      | undefined

    antennaPresetButton?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const scenarioButtons = Array.from(
      compiled.querySelectorAll("button.rf-page__scenario-action"),
    ) as HTMLButtonElement[]
    const resetButton = compiled.querySelector(
      "button.rf-page__scenario-reset",
    ) as HTMLButtonElement

    const initialEfficiency = readMetricValue(compiled, "Efficiency")
    const initialReturnLoss = readMetricValue(compiled, "Return Loss")

    scenarioButtons
      .find((button) => button.textContent?.includes("Improve the feed match"))
      ?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const improvedEfficiency = readMetricValue(compiled, "Efficiency")
    const improvedReturnLoss = readMetricValue(compiled, "Return Loss")

    expect(improvedEfficiency).not.toBe(initialEfficiency)
    expect(improvedReturnLoss).not.toBe(initialReturnLoss)

    resetButton.click()
    fixture.detectChanges()
    await fixture.whenStable()

    expect(readMetricValue(compiled, "Efficiency")).toBe(initialEfficiency)
    expect(readMetricValue(compiled, "Return Loss")).toBe(initialReturnLoss)
  })

  it("applies AM modulation scenarios and restores baseline metrics on reset", async () => {
    const fixture = TestBed.createComponent(RfMicrowavePage)
    fixture.detectChanges()
    await fixture.whenStable()

    const compiled = fixture.nativeElement as HTMLElement
    const modulationPresetButton = Array.from(
      compiled.querySelectorAll(".rf-page__preset-button"),
    ).find((button) => button.textContent?.includes("AM Modulation")) as
      | HTMLButtonElement
      | undefined

    modulationPresetButton?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const scenarioButtons = Array.from(
      compiled.querySelectorAll("button.rf-page__scenario-action"),
    ) as HTMLButtonElement[]
    const resetButton = compiled.querySelector(
      "button.rf-page__scenario-reset",
    ) as HTMLButtonElement

    const initialToneFrequency = readMetricValue(compiled, "Tone Frequency")
    const initialSidebandSpacing = readMetricValue(compiled, "Sideband Spacing")

    scenarioButtons.find((button) => button.textContent?.includes("Spread sidebands"))?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const widenedToneFrequency = readMetricValue(compiled, "Tone Frequency")
    const widenedSidebandSpacing = readMetricValue(compiled, "Sideband Spacing")

    expect(widenedToneFrequency).not.toBe(initialToneFrequency)
    expect(widenedSidebandSpacing).not.toBe(initialSidebandSpacing)

    resetButton.click()
    fixture.detectChanges()
    await fixture.whenStable()

    expect(readMetricValue(compiled, "Tone Frequency")).toBe(initialToneFrequency)
    expect(readMetricValue(compiled, "Sideband Spacing")).toBe(initialSidebandSpacing)
  })

  it("applies RF gain-stage scenarios and restores baseline metrics on reset", async () => {
    const fixture = TestBed.createComponent(RfMicrowavePage)
    fixture.detectChanges()
    await fixture.whenStable()

    const compiled = fixture.nativeElement as HTMLElement
    const gainPresetButton = Array.from(compiled.querySelectorAll(".rf-page__preset-button")).find(
      (button) => button.textContent?.includes("RF Gain Stage"),
    ) as HTMLButtonElement | undefined

    gainPresetButton?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const scenarioButtons = Array.from(
      compiled.querySelectorAll("button.rf-page__scenario-action"),
    ) as HTMLButtonElement[]
    const resetButton = compiled.querySelector(
      "button.rf-page__scenario-reset",
    ) as HTMLButtonElement

    const initialGain = readMetricValue(compiled, "Small-Signal Gain")
    const initialOutputPower = readMetricValue(compiled, "Output Power")

    scenarioButtons.find((button) => button.textContent?.includes("Boost gain"))?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const boostedGain = readMetricValue(compiled, "Small-Signal Gain")
    const boostedOutputPower = readMetricValue(compiled, "Output Power")

    expect(boostedGain).not.toBe(initialGain)
    expect(boostedOutputPower).not.toBe(initialOutputPower)

    resetButton.click()
    fixture.detectChanges()
    await fixture.whenStable()

    expect(readMetricValue(compiled, "Small-Signal Gain")).toBe(initialGain)
    expect(readMetricValue(compiled, "Output Power")).toBe(initialOutputPower)
  })
})

function readMetricValue(root: HTMLElement, label: string): string {
  const items = Array.from(root.querySelectorAll(".rf-page__card li")) as HTMLLIElement[]
  const row = items.find((item) => item.querySelector("span")?.textContent?.trim() === label)

  return row?.querySelector("strong")?.textContent?.trim() ?? ""
}
