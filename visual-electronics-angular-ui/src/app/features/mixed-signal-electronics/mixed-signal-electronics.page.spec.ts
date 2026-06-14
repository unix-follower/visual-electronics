// @vitest-environment jsdom

import { readFile } from "node:fs/promises"

import { PLATFORM_ID, ɵresolveComponentResources as resolveComponentResources } from "@angular/core"
import { getTestBed, TestBed } from "@angular/core/testing"
import { BrowserTestingModule, platformBrowserTesting } from "@angular/platform-browser/testing"
import { afterEach, beforeEach, describe, expect, it, vi } from "vitest"

import {
  createMixedSignalParityPack,
  serializeMixedSignalParityPack,
} from "./mixed-signal-electronics.fixtures"
import type {
  MixedSignalCircuitPreset,
  MixedSignalMetric,
  RendererStatus,
} from "./mixed-signal-electronics.models"
import { MixedSignalElectronicsPage } from "./mixed-signal-electronics.page"
import { MixedSignalRendererService } from "./mixed-signal-renderer.service"

interface MixedSignalElectronicsPageHarness {
  readonly selectedPreset: () => MixedSignalCircuitPreset
  readonly activeCircuit: () => MixedSignalCircuitPreset
  readonly metrics: () => readonly MixedSignalMetric[]
}

if (
  !(globalThis as { __mixedSignalPageTestEnvironmentInitialized?: boolean })
    .__mixedSignalPageTestEnvironmentInitialized
) {
  getTestBed().initTestEnvironment(BrowserTestingModule, platformBrowserTesting())
  ;(
    globalThis as { __mixedSignalPageTestEnvironmentInitialized?: boolean }
  ).__mixedSignalPageTestEnvironmentInitialized = true
}

describe("MixedSignalElectronicsPage", () => {
  const rendererStatus: RendererStatus = {
    preferred: "webgpu",
    active: "canvas2d",
    available: ["canvas2d"],
    summary: "Canvas fallback active for mixed-signal test rendering.",
  }

  beforeEach(async () => {
    await resolveComponentResources((url) => readFile(new URL(url, import.meta.url), "utf8"))

    await TestBed.configureTestingModule({
      imports: [MixedSignalElectronicsPage],
      providers: [
        { provide: PLATFORM_ID, useValue: "server" },
        {
          provide: MixedSignalRendererService,
          useValue: {
            getRendererStatus: vi.fn(() => rendererStatus),
            renderCircuit: vi.fn().mockResolvedValue(rendererStatus),
          },
        },
      ],
    }).compileComponents()
  })

  afterEach(() => {
    TestBed.resetTestingModule()
  })

  it("switches presets from the preset library", async () => {
    const fixture = TestBed.createComponent(MixedSignalElectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const adcButton = Array.from(host.querySelectorAll<HTMLButtonElement>(".preset-card")).find(
      (button) => {
        return button.textContent?.includes("ADC Sampling Demo")
      },
    )

    expect(adcButton).toBeTruthy()

    adcButton?.click()
    fixture.detectChanges()

    const page = fixture.componentInstance as unknown as MixedSignalElectronicsPageHarness

    expect(page.selectedPreset().id).toBe("adc-sampling")
    expect(page.activeCircuit().title).toBe("ADC Sampling Demo")
    expect(host.textContent).toContain("Connect analog amplitude to quantized output code")
  })

  it("recomputes mixed-signal outputs when a threshold value changes", async () => {
    const fixture = TestBed.createComponent(MixedSignalElectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const vrefField = Array.from(host.querySelectorAll<HTMLElement>(".component-form__field")).find(
      (field) => {
        return field.textContent?.includes("Vref")
      },
    )
    const vrefInput = vrefField?.querySelector<HTMLInputElement>("input")

    if (!vrefInput) {
      throw new Error("Expected Vref input")
    }

    vrefInput.value = "3.5"
    vrefInput.dispatchEvent(new Event("input"))
    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as MixedSignalElectronicsPageHarness
    const outputMetric = page.metrics().find((metric) => metric.label === "Output")
    const thresholdPrimitive = page
      .activeCircuit()
      .scene.find((primitive) => primitive.componentId === "vref")

    expect(
      page.activeCircuit().components.find((component) => component.id === "vref")?.value,
    ).toBe(3.5)
    expect(outputMetric?.value).toBe(0)
    expect(thresholdPrimitive?.label).toBe("Vref 3.50 V")
  })

  it("renders one waveform lane per tracked signal for the selected preset", async () => {
    const fixture = TestBed.createComponent(MixedSignalElectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const pllButton = Array.from(host.querySelectorAll<HTMLButtonElement>(".preset-card")).find(
      (button) => {
        return button.textContent?.includes("Simple PLL Demo")
      },
    )

    pllButton?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const laneRows = host.querySelectorAll<SVGRectElement>(".wave-lane-row")
    const laneLabels = Array.from(host.querySelectorAll<SVGTextElement>(".wave-label")).map(
      (element) => element.textContent?.trim(),
    )

    expect(laneRows).toHaveLength(4)
    expect(laneLabels).toEqual(["FIN=100", "FVCO=100", "LOCK=1", "VCTRL=0.40"])
  })

  it("renders authored fixture checkpoints for the active preset", async () => {
    const fixture = TestBed.createComponent(MixedSignalElectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const checkpointCards = host.querySelectorAll<HTMLElement>(".checkpoint-card")

    expect(checkpointCards).toHaveLength(3)
    expect(host.textContent).toContain(
      "3 reference checkpoints currently match the authored Phase 5 fixture.",
    )
    expect(host.textContent).toContain("Sample 3")
    expect(host.textContent).toContain("Expected 1 · Actual 1")
  })

  it("applies the comparator scenario to force the output below threshold", async () => {
    const fixture = TestBed.createComponent(MixedSignalElectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const actionButton = Array.from(
      host.querySelectorAll<HTMLButtonElement>(".scenario-panel__action"),
    ).find((button) => {
      return button.textContent?.includes("Force below threshold")
    })

    expect(actionButton).toBeTruthy()

    actionButton?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as MixedSignalElectronicsPageHarness
    const outputMetric = page.metrics().find((metric) => metric.label === "Output")

    expect(page.activeCircuit().components.find((component) => component.id === "vin")?.value).toBe(
      1.1,
    )
    expect(
      page.activeCircuit().components.find((component) => component.id === "vref")?.value,
    ).toBe(2.8)
    expect(outputMetric?.value).toBe(0)
  })

  it("applies the adc scenario to sample a higher output code", async () => {
    const fixture = TestBed.createComponent(MixedSignalElectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const adcButton = Array.from(host.querySelectorAll<HTMLButtonElement>(".preset-card")).find(
      (button) => {
        return button.textContent?.includes("ADC Sampling Demo")
      },
    )

    adcButton?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const actionButton = Array.from(
      host.querySelectorAll<HTMLButtonElement>(".scenario-panel__action"),
    ).find((button) => {
      return button.textContent?.includes("Sample high code")
    })

    expect(actionButton).toBeTruthy()

    actionButton?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as MixedSignalElectronicsPageHarness
    const codeMetric = page.metrics().find((metric) => metric.label === "Quantized Code")

    expect(page.activeCircuit().components.find((component) => component.id === "vin")?.value).toBe(
      4.4,
    )
    expect(page.activeCircuit().components.find((component) => component.id === "fs")?.value).toBe(
      2.5,
    )
    expect(codeMetric?.value ?? 0).toBeGreaterThanOrEqual(6)
  })

  it("applies the 555 timing scenario to retune oscillator frequency", async () => {
    const fixture = TestBed.createComponent(MixedSignalElectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const timerButton = Array.from(host.querySelectorAll<HTMLButtonElement>(".preset-card")).find(
      (button) => {
        return button.textContent?.includes("555 Astable Demo")
      },
    )

    timerButton?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const fasterButton = Array.from(
      host.querySelectorAll<HTMLButtonElement>(".scenario-panel__action"),
    ).find((button) => {
      return button.textContent?.includes("Faster oscillator")
    })

    expect(fasterButton).toBeTruthy()

    fasterButton?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as MixedSignalElectronicsPageHarness
    const frequencyMetric = page.metrics().find((metric) => metric.label === "Frequency")

    expect(page.activeCircuit().components.find((component) => component.id === "ra")?.value).toBe(
      680,
    )
    expect(page.activeCircuit().components.find((component) => component.id === "c1")?.value).toBe(
      0.68,
    )
    expect(frequencyMetric?.value ?? 0).toBeGreaterThan(0.5)
  })

  it("applies the pll timing scenario to pull the loop toward lock", async () => {
    const fixture = TestBed.createComponent(MixedSignalElectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const pllButton = Array.from(host.querySelectorAll<HTMLButtonElement>(".preset-card")).find(
      (button) => {
        return button.textContent?.includes("Simple PLL Demo")
      },
    )

    pllButton?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const captureButton = Array.from(
      host.querySelectorAll<HTMLButtonElement>(".scenario-panel__action"),
    ).find((button) => {
      return button.textContent?.includes("Pull toward lock")
    })

    expect(captureButton).toBeTruthy()

    captureButton?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as MixedSignalElectronicsPageHarness
    const lockMetric = page.metrics().find((metric) => metric.label === "Lock State")
    const errorMetric = page.metrics().find((metric) => metric.label === "Frequency Error")

    expect(
      page.activeCircuit().components.find((component) => component.id === "fvco")?.value,
    ).toBe(99.5)
    expect(
      page.activeCircuit().components.find((component) => component.id === "lock")?.value,
    ).toBe(1)
    expect(lockMetric?.value).toBe(1)
    expect(errorMetric?.value).toBe(0.5)
  })

  it("shows checkpoint drift when the edited circuit diverges from the authored fixture", async () => {
    const fixture = TestBed.createComponent(MixedSignalElectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const vrefField = Array.from(host.querySelectorAll<HTMLElement>(".component-form__field")).find(
      (field) => {
        return field.textContent?.includes("Vref")
      },
    )
    const vrefInput = vrefField?.querySelector<HTMLInputElement>("input")

    if (!vrefInput) {
      throw new Error("Expected Vref input")
    }

    vrefInput.value = "3.5"
    vrefInput.dispatchEvent(new Event("input"))
    fixture.detectChanges()
    await fixture.whenStable()

    expect(host.textContent).toContain(
      "signal comparisons currently diverge from the authored fixture.",
    )
    expect(host.textContent).toContain("Expected 1 · Actual 0")
    expect(host.querySelector(".checkpoint-card--mismatch")).toBeTruthy()
  })

  it("accepts an imported parity pack that matches current Phase 5 mixed-signal coverage", async () => {
    const fixture = TestBed.createComponent(MixedSignalElectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const parityInput = host.querySelector<HTMLInputElement>(".parity-export__input input")

    if (!parityInput) {
      throw new Error("Expected parity import input")
    }

    const parityFile = new File(
      [serializeMixedSignalParityPack(createMixedSignalParityPack())],
      "phase-5-mixed-signal-parity-pack.json",
      {
        type: "application/json",
      },
    )

    Object.defineProperty(parityInput, "files", {
      configurable: true,
      value: {
        item: (index: number) => (index === 0 ? parityFile : null),
        length: 1,
        0: parityFile,
      },
    })

    parityInput.dispatchEvent(new Event("change"))
    await fixture.whenStable()
    fixture.detectChanges()

    expect(host.textContent).toContain(
      "Imported parity pack matches the current Phase 5 mixed-signal preset library.",
    )
    expect(host.textContent).toContain(
      "6 presets and 6 fixtures are aligned for downstream handoff.",
    )
    expect(host.textContent).toContain("Format phase-5-mixed-signal-v1")
    expect(host.textContent).toContain("Generated 2026-06-05T00:00:00.000Z")
  })
})
