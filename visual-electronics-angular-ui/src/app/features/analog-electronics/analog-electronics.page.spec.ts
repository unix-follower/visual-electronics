// @vitest-environment jsdom

import { readFile } from "node:fs/promises"

import { PLATFORM_ID, ɵresolveComponentResources as resolveComponentResources } from "@angular/core"
import { getTestBed, TestBed } from "@angular/core/testing"
import { BrowserTestingModule, platformBrowserTesting } from "@angular/platform-browser/testing"
import { afterEach, beforeEach, describe, expect, it, vi } from "vitest"

import { createAnalogParityPack, serializeAnalogParityPack } from "./analog-electronics.fixtures"
import type { AnalogCircuitPreset, AnalogMetric, RendererStatus } from "./analog-electronics.models"
import { AnalogElectronicsPage } from "./analog-electronics.page"
import { AnalogRendererService } from "./analog-renderer.service"

interface AnalogElectronicsPageHarness {
  readonly selectedPreset: () => AnalogCircuitPreset
  readonly activeCircuit: () => AnalogCircuitPreset
  readonly metrics: () => readonly AnalogMetric[]
}

if (
  !(globalThis as { __analogPageTestEnvironmentInitialized?: boolean })
    .__analogPageTestEnvironmentInitialized
) {
  getTestBed().initTestEnvironment(BrowserTestingModule, platformBrowserTesting())
  ;(
    globalThis as { __analogPageTestEnvironmentInitialized?: boolean }
  ).__analogPageTestEnvironmentInitialized = true
}

describe("AnalogElectronicsPage", () => {
  const rendererStatus: RendererStatus = {
    preferred: "webgpu",
    active: "canvas2d",
    available: ["canvas2d"],
    summary: "Canvas fallback active for test rendering.",
  }

  beforeEach(async () => {
    await resolveComponentResources((url) => readFile(new URL(url, import.meta.url), "utf8"))

    await TestBed.configureTestingModule({
      imports: [AnalogElectronicsPage],
      providers: [
        { provide: PLATFORM_ID, useValue: "server" },
        {
          provide: AnalogRendererService,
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
    const fixture = TestBed.createComponent(AnalogElectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const rlStepButton = Array.from(host.querySelectorAll<HTMLButtonElement>(".preset-card")).find(
      (button) => {
        return button.textContent?.includes("RL Step Network")
      },
    )

    expect(rlStepButton).toBeTruthy()

    rlStepButton?.click()
    fixture.detectChanges()

    const page = fixture.componentInstance as unknown as AnalogElectronicsPageHarness

    expect(page.selectedPreset().id).toBe("rl-step")
    expect(page.activeCircuit().title).toBe("RL Step Network")
    expect(host.textContent).toContain("weekly")
  })

  it("recomputes the working circuit when a component value changes", async () => {
    const fixture = TestBed.createComponent(AnalogElectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const resistorField = Array.from(
      host.querySelectorAll<HTMLElement>(".component-form__field"),
    ).find((field) => {
      return field.textContent?.includes("R1")
    })
    const resistorInput = resistorField?.querySelector<HTMLInputElement>("input")

    if (!resistorInput) {
      throw new Error("Expected resistor input for r1")
    }

    resistorInput.value = "2200"
    resistorInput.dispatchEvent(new Event("input"))
    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as AnalogElectronicsPageHarness
    const resistor = page.activeCircuit().components.find((component) => component.id === "r1")
    const cutoffMetric = page.metrics().find((metric) => metric.label === "Cutoff")
    const resistorPrimitive = page.activeCircuit().scene.find((primitive) => primitive.id === "r1")

    expect(resistor?.value).toBe(2200)
    expect(cutoffMetric?.value).toBeCloseTo(72.3432, 4)
    expect(resistorPrimitive?.label).toBe("R1 2.20 kOhm")
  })

  it("accepts an imported parity pack that matches current Phase 1 coverage", async () => {
    const fixture = TestBed.createComponent(AnalogElectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const parityInput = host.querySelector<HTMLInputElement>(".parity-export__input input")

    if (!parityInput) {
      throw new Error("Expected parity import input")
    }

    const parityFile = new File(
      [serializeAnalogParityPack(createAnalogParityPack())],
      "phase-1-analog-parity-pack.json",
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
      "Imported parity pack matches the current Phase 1 preset library.",
    )
    expect(host.textContent).toContain(
      "3 presets and 3 fixtures are aligned for downstream handoff.",
    )
    expect(host.textContent).toContain("Format phase-1-analog-v1")
    expect(host.textContent).toContain("Generated 2026-06-05T00:00:00.000Z")
  })

  it("surfaces a warning when an imported parity pack is missing current fixture coverage", async () => {
    const fixture = TestBed.createComponent(AnalogElectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const parityInput = host.querySelector<HTMLInputElement>(".parity-export__input input")

    if (!parityInput) {
      throw new Error("Expected parity import input")
    }

    const incompleteParityPack = {
      ...createAnalogParityPack(),
      presets: [
        ...createAnalogParityPack().presets,
        {
          ...createAnalogParityPack().presets[0],
          id: "bench-only-preset",
          title: "Bench-only preset",
        },
      ],
      fixtures: createAnalogParityPack().fixtures.slice(0, 2),
    }
    const parityFile = new File(
      [JSON.stringify(incompleteParityPack)],
      "incomplete-phase-1-pack.json",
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
      "Imported parity pack parsed, but its coverage differs from the current Phase 1 preset library.",
    )
    expect(host.textContent).toContain(
      "Review the listed preset and fixture deltas before handing this artifact to downstream tooling.",
    )
    expect(host.textContent).toContain("Format phase-1-analog-v1")
    expect(host.textContent).toContain("4 presets")
    expect(host.textContent).toContain("2 fixtures")
    expect(host.textContent).toContain("Extra presets: bench-only-preset")
    expect(host.textContent).toContain("Missing fixtures: op-amp-stage")
  })
})
