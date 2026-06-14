// @vitest-environment jsdom

import { readFile } from "node:fs/promises"

import { PLATFORM_ID, ɵresolveComponentResources as resolveComponentResources } from "@angular/core"
import { getTestBed, TestBed } from "@angular/core/testing"
import { BrowserTestingModule, platformBrowserTesting } from "@angular/platform-browser/testing"
import { afterEach, beforeEach, describe, expect, it, vi } from "vitest"

import { createPcbDesignParityPack, serializePcbDesignParityPack } from "./pcb-design.fixtures"
import type { PcbDesignMetric, PcbDesignPreset, RendererStatus } from "./pcb-design.models"
import { PcbDesignPage } from "./pcb-design.page"
import { PcbDesignRendererService } from "./pcb-design-renderer.service"

interface PcbDesignPageHarness {
  readonly activePreset: () => PcbDesignPreset
  readonly workingPreset: () => PcbDesignPreset
  readonly metrics: () => readonly PcbDesignMetric[]
  readonly waveformSamples: () => readonly { timeMs: number }[]
  readonly checkpointSummary: () => string
  readonly parityCheckpointCards: () => readonly { id: string; mismatchedSignalCount: number }[]
  readonly parityImportStatus: () => { tone: string; summary: string }
  readonly selectPreset: (presetId: string) => void
  readonly resetPresetValues: () => void
  readonly applyPresetAction: (actionId: string) => void
  readonly updateComponent: (componentId: string, event: Event) => void
  readonly importParityPack: (event: Event) => Promise<void>
}

if (
  !(globalThis as { __pcbDesignPageTestEnvironmentInitialized?: boolean })
    .__pcbDesignPageTestEnvironmentInitialized
) {
  getTestBed().initTestEnvironment(BrowserTestingModule, platformBrowserTesting())
  ;(
    globalThis as { __pcbDesignPageTestEnvironmentInitialized?: boolean }
  ).__pcbDesignPageTestEnvironmentInitialized = true
}

describe("PcbDesignPage", () => {
  const rendererStatus: RendererStatus = {
    preferred: "webgpu",
    active: "canvas2d",
    available: ["canvas2d"],
    summary: "Canvas fallback active for PCB layout test rendering.",
  }

  beforeEach(async () => {
    await resolveComponentResources((url) => readFile(new URL(url, import.meta.url), "utf8"))

    await TestBed.configureTestingModule({
      imports: [PcbDesignPage],
      providers: [
        { provide: PLATFORM_ID, useValue: "server" },
        {
          provide: PcbDesignRendererService,
          useValue: {
            getRendererStatus: vi.fn(() => rendererStatus),
            renderBoardLayout: vi.fn(),
          },
        },
      ],
    }).compileComponents()
  })

  afterEach(() => {
    TestBed.resetTestingModule()
  })

  it("renders the phase 19 shell with presets, preview, metrics, waveform, and parity sections", async () => {
    const fixture = TestBed.createComponent(PcbDesignPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement

    expect(host.textContent).toContain("PCB Design Workbench")
    expect(host.textContent).toContain("Differential Pair Impedance")
    expect(host.textContent).toContain("Board layout preview")
    expect(host.textContent).toContain("Editable parameters")
    expect(host.textContent).toContain("Time window (ms)")
    expect(host.textContent).toContain("Samples")
    expect(host.textContent).toContain("Preset scenarios")
    expect(host.textContent).toContain("Derived metrics")
    expect(host.textContent).toContain("Waveform and checkpoint viewer")
    expect(host.textContent).toContain("Fixture checkpoints")
    expect(host.textContent).toContain("Phase 19 contract")
    expect(host.textContent).toContain("Download Phase 19 parity pack")
    expect(host.textContent).toContain("Verify imported parity pack")
    expect(
      host.querySelector('canvas[aria-label="Canvas preview of the selected PCB board layout"]'),
    ).toBeTruthy()
    expect(
      host.querySelector('svg[aria-label="PCB waveform viewer for the selected preset"]'),
    ).toBeTruthy()
  })

  it("switches presets and recomputes metrics for the active PCB scenario", async () => {
    const fixture = TestBed.createComponent(PcbDesignPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const page: PcbDesignPageHarness = fixture.componentInstance
    page.selectPreset("thermal-via-spreading")
    fixture.detectChanges()
    await fixture.whenStable()

    expect(page.activePreset().id).toBe("thermal-via-spreading")
    expect(
      page.metrics().find((metric) => metric.label === "Hotspot Temperature")?.value,
    ).toBeGreaterThan(0)
    expect(page.waveformSamples()).toHaveLength(9)
  })

  it("applies waveform analysis settings to the sampled viewer", async () => {
    const fixture = TestBed.createComponent(PcbDesignPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const inputs = host.querySelectorAll<HTMLInputElement>(".pcb-design-page__analysis-form input")

    inputs[0].value = "8000"
    inputs[0].dispatchEvent(new Event("input"))
    inputs[1].value = "13"
    inputs[1].dispatchEvent(new Event("input"))
    fixture.detectChanges()
    await fixture.whenStable()

    const page: PcbDesignPageHarness = fixture.componentInstance
    expect(page.waveformSamples()).toHaveLength(13)
    expect(page.waveformSamples().at(-1)?.timeMs).toBe(8000)
  })

  it("updates component values and rebuilds the working preset labels", async () => {
    const fixture = TestBed.createComponent(PcbDesignPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const page: PcbDesignPageHarness = fixture.componentInstance
    page.updateComponent("traceWidth", {
      target: { value: "0.24" },
    } as unknown as Event)
    fixture.detectChanges()
    await fixture.whenStable()

    expect(
      page.workingPreset().components.find((component) => component.id === "traceWidth")?.value,
    ).toBe(0.24)
    expect(
      page.workingPreset().scene.find((primitive) => primitive.componentId === "traceWidth")?.label,
    ).toBe("Trace width 0.24 mm")
  })

  it("applies a guided scenario and restores the authored baseline on reset", async () => {
    const fixture = TestBed.createComponent(PcbDesignPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const page: PcbDesignPageHarness = fixture.componentInstance

    page.selectPreset("emi-crosstalk-guarding")
    fixture.detectChanges()
    await fixture.whenStable()

    const initialClearance = page
      .workingPreset()
      .components.find((component) => component.id === "clearance")?.value

    page.applyPresetAction("expand-clearance")
    fixture.detectChanges()
    await fixture.whenStable()

    expect(
      page.workingPreset().components.find((component) => component.id === "clearance")?.value,
    ).toBe(0.36)

    page.resetPresetValues()
    fixture.detectChanges()
    await fixture.whenStable()

    expect(
      page.workingPreset().components.find((component) => component.id === "clearance")?.value,
    ).toBe(initialClearance)
  })

  it("renders authored fixture checkpoints for the active preset", async () => {
    const fixture = TestBed.createComponent(PcbDesignPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const page: PcbDesignPageHarness = fixture.componentInstance

    expect(page.parityCheckpointCards()).toHaveLength(3)
    expect(page.parityCheckpointCards().every((card) => card.mismatchedSignalCount === 0)).toBe(
      true,
    )
    expect(page.checkpointSummary()).toContain("currently match the authored Phase 19 fixture")
    expect(host.querySelectorAll(".pcb-design-page__checkpoint-card")).toHaveLength(3)
  })

  it("validates an imported parity pack against the local phase 19 coverage", async () => {
    const fixture = TestBed.createComponent(PcbDesignPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const page: PcbDesignPageHarness = fixture.componentInstance
    const serializedParityPack = serializePcbDesignParityPack(createPcbDesignParityPack())
    const importedFile = new File([serializedParityPack], "phase-19-pcb-design-parity-pack.json", {
      type: "application/json",
    })

    await page.importParityPack({
      target: {
        files: {
          item: () => importedFile,
        },
        value: "phase-19-pcb-design-parity-pack.json",
      },
    } as unknown as Event)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    expect(page.parityImportStatus().tone).toBe("success")
    expect(page.parityImportStatus().summary).toContain(
      "matches the current Phase 19 preset library",
    )
    expect(host.textContent).toContain("phase-19-pcb-design-v1")
    expect(host.textContent).toContain("Imported presets")
    expect(host.textContent).toContain("Imported fixtures")
  })

  it("renders imported parity coverage deltas when the pack differs from the local contract", async () => {
    const fixture = TestBed.createComponent(PcbDesignPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const page: PcbDesignPageHarness = fixture.componentInstance
    const parityPack = createPcbDesignParityPack()
    const importedParityPack = {
      ...parityPack,
      presets: parityPack.presets.slice(0, 3),
      fixtures: parityPack.fixtures.slice(0, 3),
    }
    const importedFile = new File(
      [serializePcbDesignParityPack(importedParityPack)],
      "phase-19-pcb-design-partial-pack.json",
      {
        type: "application/json",
      },
    )

    await page.importParityPack({
      target: {
        files: {
          item: () => importedFile,
        },
        value: "phase-19-pcb-design-partial-pack.json",
      },
    } as unknown as Event)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    expect(page.parityImportStatus().tone).toBe("warning")
    expect(page.parityImportStatus().summary).toContain("coverage differs")
    expect(host.textContent).toContain("Missing presets")
    expect(host.textContent).toContain("emi-crosstalk-guarding")
    expect(host.textContent).toContain("Missing fixtures")
  })
})
