// @vitest-environment jsdom

import { readFile } from "node:fs/promises"

import { PLATFORM_ID, ɵresolveComponentResources as resolveComponentResources } from "@angular/core"
import { getTestBed, TestBed } from "@angular/core/testing"
import { BrowserTestingModule, platformBrowserTesting } from "@angular/platform-browser/testing"
import { afterEach, beforeEach, describe, expect, it, vi } from "vitest"

import { createDigitalParityPack, serializeDigitalParityPack } from "./digital-electronics.fixtures"
import type {
  DigitalCircuitPreset,
  DigitalMetric,
  RendererStatus,
} from "./digital-electronics.models"
import { DigitalElectronicsPage } from "./digital-electronics.page"
import { DigitalRendererService } from "./digital-renderer.service"

interface DigitalElectronicsPageHarness {
  readonly selectedPreset: () => DigitalCircuitPreset
  readonly activeCircuit: () => DigitalCircuitPreset
  readonly metrics: () => readonly DigitalMetric[]
}

if (
  !(globalThis as { __digitalPageTestEnvironmentInitialized?: boolean })
    .__digitalPageTestEnvironmentInitialized
) {
  getTestBed().initTestEnvironment(BrowserTestingModule, platformBrowserTesting())
  ;(
    globalThis as { __digitalPageTestEnvironmentInitialized?: boolean }
  ).__digitalPageTestEnvironmentInitialized = true
}

describe("DigitalElectronicsPage", () => {
  const rendererStatus: RendererStatus = {
    preferred: "webgpu",
    active: "canvas2d",
    available: ["canvas2d"],
    summary: "Canvas fallback active for digital test rendering.",
  }

  beforeEach(async () => {
    await resolveComponentResources((url) => readFile(new URL(url, import.meta.url), "utf8"))

    await TestBed.configureTestingModule({
      imports: [DigitalElectronicsPage],
      providers: [
        { provide: PLATFORM_ID, useValue: "server" },
        {
          provide: DigitalRendererService,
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
    const fixture = TestBed.createComponent(DigitalElectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const fullAdderButton = Array.from(
      host.querySelectorAll<HTMLButtonElement>(".preset-card"),
    ).find((button) => {
      return button.textContent?.includes("Full Adder")
    })

    expect(fullAdderButton).toBeTruthy()

    fullAdderButton?.click()
    fixture.detectChanges()

    const page = fixture.componentInstance as unknown as DigitalElectronicsPageHarness

    expect(page.selectedPreset().id).toBe("full-adder")
    expect(page.activeCircuit().title).toBe("Full Adder")
    expect(host.textContent).toContain("Carry-in extends the arithmetic truth table")
  })

  it("recomputes digital outputs when a selector value changes", async () => {
    const fixture = TestBed.createComponent(DigitalElectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const muxButton = Array.from(host.querySelectorAll<HTMLButtonElement>(".preset-card")).find(
      (button) => {
        return button.textContent?.includes("2:1 Multiplexer")
      },
    )

    muxButton?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const selectorField = Array.from(
      host.querySelectorAll<HTMLElement>(".component-form__field"),
    ).find((field) => {
      return field.textContent?.includes("Sel")
    })
    const selectorInput = selectorField?.querySelector<HTMLInputElement>("input")

    if (!selectorInput) {
      throw new Error("Expected selector input for sel")
    }

    selectorInput.value = "0"
    selectorInput.dispatchEvent(new Event("input"))
    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as DigitalElectronicsPageHarness
    const outputMetric = page.metrics().find((metric) => metric.label === "Output")
    const selectorPrimitive = page
      .activeCircuit()
      .scene.find((primitive) => primitive.componentId === "sel")

    expect(page.activeCircuit().components.find((component) => component.id === "sel")?.value).toBe(
      0,
    )
    expect(outputMetric?.value).toBe(1)
    expect(selectorPrimitive?.label).toBe("Sel 0")
  })

  it("renders one timing lane per tracked signal for the selected preset", async () => {
    const fixture = TestBed.createComponent(DigitalElectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const fullAdderButton = Array.from(
      host.querySelectorAll<HTMLButtonElement>(".preset-card"),
    ).find((button) => {
      return button.textContent?.includes("Full Adder")
    })

    fullAdderButton?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const laneRows = host.querySelectorAll<SVGRectElement>(".wave-lane-row")
    const laneLabels = Array.from(host.querySelectorAll<SVGTextElement>(".wave-label")).map(
      (element) => element.textContent?.trim(),
    )

    expect(laneRows).toHaveLength(5)
    expect(laneLabels).toEqual(["A=1", "B=1", "CIN=1", "SUM=1", "COUT=1"])
  })

  it("steps the sequential counter state on demand", async () => {
    const fixture = TestBed.createComponent(DigitalElectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const counterButton = Array.from(host.querySelectorAll<HTMLButtonElement>(".preset-card")).find(
      (button) => {
        return button.textContent?.includes("2-Bit Counter Stage")
      },
    )

    counterButton?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const stepButton = host.querySelector<HTMLButtonElement>(".sequential-panel__button")

    expect(host.textContent).toContain("Count=1")
    expect(host.textContent).toContain("Count(next)=2")
    expect(stepButton).toBeTruthy()

    stepButton?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as DigitalElectronicsPageHarness

    expect(page.activeCircuit().components.find((component) => component.id === "q0")?.value).toBe(
      0,
    )
    expect(page.activeCircuit().components.find((component) => component.id === "q1")?.value).toBe(
      1,
    )
    expect(host.textContent).toContain("Count=2")
    expect(host.textContent).toContain("Count(next)=3")
  })

  it("resets the sequential preset back to its authored state", async () => {
    const fixture = TestBed.createComponent(DigitalElectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const counterButton = Array.from(host.querySelectorAll<HTMLButtonElement>(".preset-card")).find(
      (button) => {
        return button.textContent?.includes("2-Bit Counter Stage")
      },
    )

    counterButton?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const actionButtons = Array.from(
      host.querySelectorAll<HTMLButtonElement>(".sequential-panel__button"),
    )
    const stepButton = actionButtons.find((button) =>
      button.textContent?.includes("Step clock edge"),
    )
    const resetButton = actionButtons.find((button) =>
      button.textContent?.includes("Reset preset state"),
    )

    stepButton?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    resetButton?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as DigitalElectronicsPageHarness

    expect(page.activeCircuit().components.find((component) => component.id === "q0")?.value).toBe(
      1,
    )
    expect(page.activeCircuit().components.find((component) => component.id === "q1")?.value).toBe(
      0,
    )
    expect(host.textContent).toContain("Count=1")
    expect(host.textContent).toContain("Count(next)=2")
  })

  it("accepts an imported parity pack that matches current Phase 3 digital coverage", async () => {
    const fixture = TestBed.createComponent(DigitalElectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const parityInput = host.querySelector<HTMLInputElement>(".parity-export__input input")

    if (!parityInput) {
      throw new Error("Expected parity import input")
    }

    const parityFile = new File(
      [serializeDigitalParityPack(createDigitalParityPack())],
      "phase-3-digital-parity-pack.json",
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
      "Imported parity pack matches the current Phase 3 digital preset library.",
    )
    expect(host.textContent).toContain(
      "6 presets and 6 fixtures are aligned for downstream handoff.",
    )
    expect(host.textContent).toContain("Format phase-3-digital-v1")
    expect(host.textContent).toContain("Generated 2026-06-05T00:00:00.000Z")
  })

  it("surfaces a warning when an imported parity pack is missing current fixture coverage", async () => {
    const fixture = TestBed.createComponent(DigitalElectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const parityInput = host.querySelector<HTMLInputElement>(".parity-export__input input")

    if (!parityInput) {
      throw new Error("Expected parity import input")
    }

    const incompleteParityPack = {
      ...createDigitalParityPack(),
      presets: [
        ...createDigitalParityPack().presets,
        {
          ...createDigitalParityPack().presets[0],
          id: "bench-only-digital-preset",
          title: "Bench-only digital preset",
        },
      ],
      fixtures: createDigitalParityPack().fixtures.slice(0, 5),
    }
    const parityFile = new File(
      [JSON.stringify(incompleteParityPack)],
      "incomplete-phase-3-pack.json",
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
      "Imported parity pack parsed, but its coverage differs from the current Phase 3 digital preset library.",
    )
    expect(host.textContent).toContain(
      "Review the listed preset and fixture deltas before handing this artifact to downstream tooling.",
    )
    expect(host.textContent).toContain("Format phase-3-digital-v1")
    expect(host.textContent).toContain("7 presets")
    expect(host.textContent).toContain("5 fixtures")
    expect(host.textContent).toContain("Extra presets: bench-only-digital-preset")
    expect(host.textContent).toContain("Missing fixtures: two-bit-counter")
  })
})
