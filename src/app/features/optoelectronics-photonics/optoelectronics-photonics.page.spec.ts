// @vitest-environment jsdom

import { readFile } from "node:fs/promises"

import { PLATFORM_ID, ɵresolveComponentResources as resolveComponentResources } from "@angular/core"
import { getTestBed, TestBed } from "@angular/core/testing"
import { BrowserTestingModule, platformBrowserTesting } from "@angular/platform-browser/testing"
import { afterEach, beforeEach, describe, expect, it, vi } from "vitest"

import {
  createOptoelectronicsPhotonicsParityPack,
  serializeOptoelectronicsPhotonicsParityPack,
} from "./optoelectronics-photonics.fixtures"
import type {
  OptoelectronicsMetric,
  OptoelectronicsPhotonicsPreset,
  RendererStatus,
} from "./optoelectronics-photonics.models"
import { OptoelectronicsPhotonicsPage } from "./optoelectronics-photonics.page"
import { OptoelectronicsPhotonicsRendererService } from "./optoelectronics-photonics-renderer.service"

interface OptoelectronicsPhotonicsPageHarness {
  readonly activePreset: () => OptoelectronicsPhotonicsPreset
  readonly workingPreset: () => OptoelectronicsPhotonicsPreset
  readonly metrics: () => readonly OptoelectronicsMetric[]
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
  !(globalThis as { __optoelectronicsPageTestEnvironmentInitialized?: boolean })
    .__optoelectronicsPageTestEnvironmentInitialized
) {
  getTestBed().initTestEnvironment(BrowserTestingModule, platformBrowserTesting())
  ;(
    globalThis as { __optoelectronicsPageTestEnvironmentInitialized?: boolean }
  ).__optoelectronicsPageTestEnvironmentInitialized = true
}

describe("OptoelectronicsPhotonicsPage", () => {
  const rendererStatus: RendererStatus = {
    preferred: "webgpu",
    active: "canvas2d",
    available: ["canvas2d"],
    summary: "Canvas fallback active for optoelectronics test rendering.",
  }

  beforeEach(async () => {
    await resolveComponentResources((url) => readFile(new URL(url, import.meta.url), "utf8"))

    await TestBed.configureTestingModule({
      imports: [OptoelectronicsPhotonicsPage],
      providers: [
        { provide: PLATFORM_ID, useValue: "server" },
        {
          provide: OptoelectronicsPhotonicsRendererService,
          useValue: {
            getRendererStatus: vi.fn(() => rendererStatus),
            renderOptoelectronicsDiagram: vi.fn(),
          },
        },
      ],
    }).compileComponents()
  })

  afterEach(() => {
    TestBed.resetTestingModule()
  })

  it("renders the phase 17 shell with presets, preview, metrics, waveform, and parity sections", async () => {
    const fixture = TestBed.createComponent(OptoelectronicsPhotonicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement

    expect(host.textContent).toContain("Optoelectronics & Photonics Workbench")
    expect(host.textContent).toContain("LED Forward Efficiency")
    expect(host.textContent).toContain("Optical schematic")
    expect(host.textContent).toContain("Editable parameters")
    expect(host.textContent).toContain("Time window (ms)")
    expect(host.textContent).toContain("Samples")
    expect(host.textContent).toContain("Preset scenarios")
    expect(host.textContent).toContain("Derived metrics")
    expect(host.textContent).toContain("Optical transient viewer")
    expect(host.textContent).toContain("Fixture checkpoints")
    expect(host.textContent).toContain("Phase 17 contract")
    expect(host.textContent).toContain("Download Phase 17 parity pack")
    expect(host.textContent).toContain("Verify imported parity pack")
    expect(
      host.querySelector(
        'canvas[aria-label="Canvas preview of the selected optoelectronics photonics diagram"]',
      ),
    ).toBeTruthy()
    expect(
      host.querySelector(
        'svg[aria-label="Optoelectronics waveform viewer for the selected preset"]',
      ),
    ).toBeTruthy()
  })

  it("switches presets and recomputes metrics for the active optoelectronics scenario", async () => {
    const fixture = TestBed.createComponent(OptoelectronicsPhotonicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as OptoelectronicsPhotonicsPageHarness
    page.selectPreset("optical-link-attenuation")
    fixture.detectChanges()
    await fixture.whenStable()

    expect(page.activePreset().id).toBe("optical-link-attenuation")
    expect(page.metrics().find((metric) => metric.label === "Link Margin")?.value).toBeGreaterThan(
      0,
    )
    expect(page.waveformSamples()).toHaveLength(9)
  })

  it("applies waveform analysis settings to the sampled viewer", async () => {
    const fixture = TestBed.createComponent(OptoelectronicsPhotonicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const inputs = host.querySelectorAll<HTMLInputElement>(
      ".optoelectronics-photonics-page__analysis-form input",
    )

    inputs[0].value = "8000"
    inputs[0].dispatchEvent(new Event("input"))
    inputs[1].value = "13"
    inputs[1].dispatchEvent(new Event("input"))
    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as OptoelectronicsPhotonicsPageHarness
    expect(page.waveformSamples()).toHaveLength(13)
    expect(page.waveformSamples().at(-1)?.timeMs).toBe(8000)
  })

  it("updates component values and rebuilds the working preset labels", async () => {
    const fixture = TestBed.createComponent(OptoelectronicsPhotonicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as OptoelectronicsPhotonicsPageHarness
    page.updateComponent("sourceVoltage", {
      target: { value: "3.55" },
    } as unknown as Event)
    fixture.detectChanges()
    await fixture.whenStable()

    expect(
      page.workingPreset().components.find((component) => component.id === "sourceVoltage")?.value,
    ).toBe(3.55)
    expect(
      page.workingPreset().scene.find((primitive) => primitive.componentId === "sourceVoltage")
        ?.label,
    ).toBe("Source 3.55 V")
  })

  it("applies a guided scenario and restores the authored baseline on reset", async () => {
    const fixture = TestBed.createComponent(OptoelectronicsPhotonicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as OptoelectronicsPhotonicsPageHarness

    page.selectPreset("laser-diode-driver-margin")
    fixture.detectChanges()
    await fixture.whenStable()

    const initialBiasCurrent = page
      .workingPreset()
      .components.find((component) => component.id === "biasCurrent")?.value

    page.applyPresetAction("increase-bias")
    fixture.detectChanges()
    await fixture.whenStable()

    expect(
      page.workingPreset().components.find((component) => component.id === "biasCurrent")?.value,
    ).toBe(36)

    page.resetPresetValues()
    fixture.detectChanges()
    await fixture.whenStable()

    expect(
      page.workingPreset().components.find((component) => component.id === "biasCurrent")?.value,
    ).toBe(initialBiasCurrent)
  })

  it("renders authored fixture checkpoints for the active preset", async () => {
    const fixture = TestBed.createComponent(OptoelectronicsPhotonicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const page = fixture.componentInstance as unknown as OptoelectronicsPhotonicsPageHarness

    expect(page.parityCheckpointCards()).toHaveLength(3)
    expect(page.parityCheckpointCards().every((card) => card.mismatchedSignalCount === 0)).toBe(
      true,
    )
    expect(page.checkpointSummary()).toContain("currently match the authored Phase 17 fixture")
    expect(host.querySelectorAll(".optoelectronics-photonics-page__checkpoint-card")).toHaveLength(
      3,
    )
  })

  it("validates an imported parity pack against the local phase 17 coverage", async () => {
    const fixture = TestBed.createComponent(OptoelectronicsPhotonicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as OptoelectronicsPhotonicsPageHarness
    const serializedParityPack = serializeOptoelectronicsPhotonicsParityPack(
      createOptoelectronicsPhotonicsParityPack(),
    )
    const importedFile = new File(
      [serializedParityPack],
      "phase-17-optoelectronics-photonics-parity-pack.json",
      {
        type: "application/json",
      },
    )

    await page.importParityPack({
      target: {
        files: {
          item: () => importedFile,
        },
        value: "phase-17-optoelectronics-photonics-parity-pack.json",
      },
    } as unknown as Event)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    expect(page.parityImportStatus().tone).toBe("success")
    expect(page.parityImportStatus().summary).toContain(
      "matches the current Phase 17 preset library",
    )
    expect(host.textContent).toContain("phase-17-optoelectronics-photonics-v1")
    expect(host.textContent).toContain("Imported presets")
    expect(host.textContent).toContain("Imported fixtures")
  })

  it("renders imported parity coverage deltas when the pack differs from the local contract", async () => {
    const fixture = TestBed.createComponent(OptoelectronicsPhotonicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as OptoelectronicsPhotonicsPageHarness
    const parityPack = createOptoelectronicsPhotonicsParityPack()
    const importedParityPack = {
      ...parityPack,
      presets: parityPack.presets.slice(0, 3),
      fixtures: parityPack.fixtures.slice(0, 3),
    }
    const importedFile = new File(
      [serializeOptoelectronicsPhotonicsParityPack(importedParityPack)],
      "phase-17-optoelectronics-photonics-partial-pack.json",
      { type: "application/json" },
    )

    await page.importParityPack({
      target: {
        files: {
          item: () => importedFile,
        },
        value: "phase-17-optoelectronics-photonics-partial-pack.json",
      },
    } as unknown as Event)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    expect(page.parityImportStatus().tone).toBe("warning")
    expect(page.parityImportStatus().summary).toContain("coverage differs")
    expect(host.textContent).toContain("Missing presets")
    expect(host.textContent).toContain("optical-link-attenuation")
    expect(host.textContent).toContain("Missing fixtures")
  })
})
