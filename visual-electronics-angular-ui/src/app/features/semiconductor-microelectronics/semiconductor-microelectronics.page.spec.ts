// @vitest-environment jsdom

import { readFile } from "node:fs/promises"

import { PLATFORM_ID, ɵresolveComponentResources as resolveComponentResources } from "@angular/core"
import { getTestBed, TestBed } from "@angular/core/testing"
import { BrowserTestingModule, platformBrowserTesting } from "@angular/platform-browser/testing"
import { afterEach, beforeEach, describe, expect, it, vi } from "vitest"

import {
  createSemiconductorMicroelectronicsParityPack,
  serializeSemiconductorMicroelectronicsParityPack,
} from "./semiconductor-microelectronics.fixtures"
import type {
  RendererStatus,
  SemiconductorMetric,
  SemiconductorMicroelectronicsPreset,
} from "./semiconductor-microelectronics.models"
import { SemiconductorMicroelectronicsPage } from "./semiconductor-microelectronics.page"
import { SemiconductorMicroelectronicsRendererService } from "./semiconductor-microelectronics-renderer.service"

interface SemiconductorMicroelectronicsPageHarness {
  readonly activePreset: () => SemiconductorMicroelectronicsPreset
  readonly workingPreset: () => SemiconductorMicroelectronicsPreset
  readonly metrics: () => readonly SemiconductorMetric[]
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
  !(globalThis as { __semiconductorPageTestEnvironmentInitialized?: boolean })
    .__semiconductorPageTestEnvironmentInitialized
) {
  getTestBed().initTestEnvironment(BrowserTestingModule, platformBrowserTesting())
  ;(
    globalThis as { __semiconductorPageTestEnvironmentInitialized?: boolean }
  ).__semiconductorPageTestEnvironmentInitialized = true
}

describe("SemiconductorMicroelectronicsPage", () => {
  const rendererStatus: RendererStatus = {
    preferred: "webgpu",
    active: "canvas2d",
    available: ["canvas2d"],
    summary: "Canvas fallback active for semiconductor test rendering.",
  }

  beforeEach(async () => {
    await resolveComponentResources((url) => readFile(new URL(url, import.meta.url), "utf8"))

    await TestBed.configureTestingModule({
      imports: [SemiconductorMicroelectronicsPage],
      providers: [
        { provide: PLATFORM_ID, useValue: "server" },
        {
          provide: SemiconductorMicroelectronicsRendererService,
          useValue: {
            getRendererStatus: vi.fn(() => rendererStatus),
            renderSemiconductorDiagram: vi.fn(),
          },
        },
      ],
    }).compileComponents()
  })

  afterEach(() => {
    TestBed.resetTestingModule()
  })

  it("renders the phase 15 shell with presets, preview, metrics, and waveform sections", async () => {
    const fixture = TestBed.createComponent(SemiconductorMicroelectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement

    expect(host.textContent).toContain("Semiconductor Microelectronics Workbench")
    expect(host.textContent).toContain("Silicon Diode Forward Bias")
    expect(host.textContent).toContain("Device schematic")
    expect(host.textContent).toContain("Editable parameters")
    expect(host.textContent).toContain("Time window (ms)")
    expect(host.textContent).toContain("Samples")
    expect(host.textContent).toContain("Preset scenarios")
    expect(host.textContent).toContain("Derived metrics")
    expect(host.textContent).toContain("Curve and transient viewer")
    expect(host.textContent).toContain("Fixture checkpoints")
    expect(host.textContent).toContain("Phase 15 contract")
    expect(host.textContent).toContain("Download Phase 15 parity pack")
    expect(host.textContent).toContain("Verify imported parity pack")
    expect(
      host.querySelector(
        'canvas[aria-label="Canvas preview of the selected semiconductor microelectronics diagram"]',
      ),
    ).toBeTruthy()
    expect(
      host.querySelector('svg[aria-label="Semiconductor waveform viewer for the selected preset"]'),
    ).toBeTruthy()
  })

  it("switches presets and recomputes metrics for the active semiconductor scenario", async () => {
    const fixture = TestBed.createComponent(SemiconductorMicroelectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as SemiconductorMicroelectronicsPageHarness
    page.selectPreset("mosfet-gate-drive-cell")
    fixture.detectChanges()
    await fixture.whenStable()

    expect(page.activePreset().id).toBe("mosfet-gate-drive-cell")
    expect(page.metrics().find((metric) => metric.label === "Efficiency")?.value).toBeGreaterThan(0)
    expect(page.waveformSamples()).toHaveLength(9)
  })

  it("applies waveform analysis settings to the sampled viewer", async () => {
    const fixture = TestBed.createComponent(SemiconductorMicroelectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const inputs = host.querySelectorAll<HTMLInputElement>(
      ".semiconductor-microelectronics-page__analysis-form input",
    )

    inputs[0].value = "8000"
    inputs[0].dispatchEvent(new Event("input"))
    inputs[1].value = "13"
    inputs[1].dispatchEvent(new Event("input"))
    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as SemiconductorMicroelectronicsPageHarness
    expect(page.waveformSamples()).toHaveLength(13)
    expect(page.waveformSamples().at(-1)?.timeMs).toBe(8000)
  })

  it("updates component values and rebuilds the working preset labels", async () => {
    const fixture = TestBed.createComponent(SemiconductorMicroelectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as SemiconductorMicroelectronicsPageHarness
    page.updateComponent("sourceVoltage", {
      target: { value: "1.08" },
    } as unknown as Event)
    fixture.detectChanges()
    await fixture.whenStable()

    expect(
      page.workingPreset().components.find((component) => component.id === "sourceVoltage")?.value,
    ).toBe(1.08)
    expect(
      page.workingPreset().scene.find((primitive) => primitive.componentId === "sourceVoltage")
        ?.label,
    ).toBe("Source 1.08 V")
  })

  it("applies a guided scenario and restores the authored baseline on reset", async () => {
    const fixture = TestBed.createComponent(SemiconductorMicroelectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as SemiconductorMicroelectronicsPageHarness

    page.selectPreset("common-emitter-amplifier")
    fixture.detectChanges()
    await fixture.whenStable()

    const initialTransconductance = page
      .workingPreset()
      .components.find((component) => component.id === "transconductance")?.value

    page.applyPresetAction("increase-gm")
    fixture.detectChanges()
    await fixture.whenStable()

    expect(
      page.workingPreset().components.find((component) => component.id === "transconductance")
        ?.value,
    ).toBe(42)

    page.resetPresetValues()
    fixture.detectChanges()
    await fixture.whenStable()

    expect(
      page.workingPreset().components.find((component) => component.id === "transconductance")
        ?.value,
    ).toBe(initialTransconductance)
  })

  it("renders authored fixture checkpoints for the active preset", async () => {
    const fixture = TestBed.createComponent(SemiconductorMicroelectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const page = fixture.componentInstance as unknown as SemiconductorMicroelectronicsPageHarness

    expect(page.parityCheckpointCards()).toHaveLength(3)
    expect(page.parityCheckpointCards().every((card) => card.mismatchedSignalCount === 0)).toBe(
      true,
    )
    expect(page.checkpointSummary()).toContain("currently match the authored Phase 15 fixture")
    expect(
      host.querySelectorAll(".semiconductor-microelectronics-page__checkpoint-card"),
    ).toHaveLength(3)
  })

  it("validates an imported parity pack against the local phase 15 coverage", async () => {
    const fixture = TestBed.createComponent(SemiconductorMicroelectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as SemiconductorMicroelectronicsPageHarness
    const serializedParityPack = serializeSemiconductorMicroelectronicsParityPack(
      createSemiconductorMicroelectronicsParityPack(),
    )
    const importedFile = new File(
      [serializedParityPack],
      "phase-15-semiconductor-microelectronics-parity-pack.json",
      {
        type: "application/json",
      },
    )

    await page.importParityPack({
      target: {
        files: {
          item: () => importedFile,
        },
        value: "phase-15-semiconductor-microelectronics-parity-pack.json",
      },
    } as unknown as Event)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    expect(page.parityImportStatus().tone).toBe("success")
    expect(page.parityImportStatus().summary).toContain(
      "matches the current Phase 15 preset library",
    )
    expect(host.textContent).toContain("phase-15-semiconductor-microelectronics-v1")
    expect(host.textContent).toContain("Imported presets")
    expect(host.textContent).toContain("Imported fixtures")
  })

  it("renders imported parity coverage deltas when the pack differs from the local contract", async () => {
    const fixture = TestBed.createComponent(SemiconductorMicroelectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as SemiconductorMicroelectronicsPageHarness
    const parityPack = createSemiconductorMicroelectronicsParityPack()
    const importedParityPack = {
      ...parityPack,
      presets: parityPack.presets.slice(0, 3),
      fixtures: parityPack.fixtures.slice(0, 3),
    }
    const importedFile = new File(
      [serializeSemiconductorMicroelectronicsParityPack(importedParityPack)],
      "phase-15-semiconductor-microelectronics-partial-pack.json",
      { type: "application/json" },
    )

    await page.importParityPack({
      target: {
        files: {
          item: () => importedFile,
        },
        value: "phase-15-semiconductor-microelectronics-partial-pack.json",
      },
    } as unknown as Event)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    expect(page.parityImportStatus().tone).toBe("warning")
    expect(page.parityImportStatus().summary).toContain("coverage differs")
    expect(host.textContent).toContain("Missing presets")
    expect(host.textContent).toContain("common-emitter-amplifier")
    expect(host.textContent).toContain("Missing fixtures")
  })
})
