// @vitest-environment jsdom

import { readFile } from "node:fs/promises"

import { PLATFORM_ID, ɵresolveComponentResources as resolveComponentResources } from "@angular/core"
import { getTestBed, TestBed } from "@angular/core/testing"
import { BrowserTestingModule, platformBrowserTesting } from "@angular/platform-browser/testing"
import { afterEach, beforeEach, describe, expect, it, vi } from "vitest"

import {
  createControlSystemsParityPack,
  serializeControlSystemsParityPack,
} from "./control-systems.fixtures"
import type { ControlMetric, ControlSystemsPreset, RendererStatus } from "./control-systems.models"
import { ControlSystemsPage } from "./control-systems.page"
import { ControlSystemsRendererService } from "./control-systems-renderer.service"

interface ControlSystemsPageHarness {
  readonly activePreset: () => ControlSystemsPreset
  readonly workingPreset: () => ControlSystemsPreset
  readonly metrics: () => readonly ControlMetric[]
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
  !(globalThis as { __controlSystemsPageTestEnvironmentInitialized?: boolean })
    .__controlSystemsPageTestEnvironmentInitialized
) {
  getTestBed().initTestEnvironment(BrowserTestingModule, platformBrowserTesting())
  ;(
    globalThis as { __controlSystemsPageTestEnvironmentInitialized?: boolean }
  ).__controlSystemsPageTestEnvironmentInitialized = true
}

describe("ControlSystemsPage", () => {
  const rendererStatus: RendererStatus = {
    preferred: "webgpu",
    active: "canvas2d",
    available: ["canvas2d"],
    summary: "Canvas fallback active for control-systems test rendering.",
  }

  beforeEach(async () => {
    await resolveComponentResources((url) => readFile(new URL(url, import.meta.url), "utf8"))

    await TestBed.configureTestingModule({
      imports: [ControlSystemsPage],
      providers: [
        { provide: PLATFORM_ID, useValue: "server" },
        {
          provide: ControlSystemsRendererService,
          useValue: {
            getRendererStatus: vi.fn(() => rendererStatus),
            renderControlDiagram: vi.fn(),
          },
        },
      ],
    }).compileComponents()
  })

  afterEach(() => {
    TestBed.resetTestingModule()
  })

  it("renders the phase 13 shell with presets, preview, metrics, and waveform sections", async () => {
    const fixture = TestBed.createComponent(ControlSystemsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement

    expect(host.textContent).toContain("Control Systems Workbench")
    expect(host.textContent).toContain("PI Speed Tracking")
    expect(host.textContent).toContain("Block diagram")
    expect(host.textContent).toContain("Editable parameters")
    expect(host.textContent).toContain("Time window (ms)")
    expect(host.textContent).toContain("Samples")
    expect(host.textContent).toContain("Preset scenarios")
    expect(host.textContent).toContain("Response metrics")
    expect(host.textContent).toContain("Waveform scope")
    expect(host.textContent).toContain("Fixture checkpoints")
    expect(host.textContent).toContain("Phase 13 contract")
    expect(host.textContent).toContain("Download Phase 13 parity pack")
    expect(host.textContent).toContain("Verify imported parity pack")
    expect(
      host.querySelector(
        'canvas[aria-label="Canvas preview of the selected control-system block diagram"]',
      ),
    ).toBeTruthy()
    expect(
      host.querySelector(
        'svg[aria-label="Control-systems waveform scope for the selected preset"]',
      ),
    ).toBeTruthy()
  })

  it("switches presets and recomputes metrics for the active control scenario", async () => {
    const fixture = TestBed.createComponent(ControlSystemsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as ControlSystemsPageHarness
    page.selectPreset("load-disturbance-rejection")
    fixture.detectChanges()
    await fixture.whenStable()

    expect(page.activePreset().id).toBe("load-disturbance-rejection")
    expect(
      page.metrics().find((metric) => metric.label === "Settling Time")?.value,
    ).toBeGreaterThan(0)
    expect(page.waveformSamples()).toHaveLength(9)
  })

  it("applies waveform analysis settings to the sampled scope", async () => {
    const fixture = TestBed.createComponent(ControlSystemsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const inputs = host.querySelectorAll<HTMLInputElement>(
      ".control-systems-page__analysis-form input",
    )

    inputs[0].value = "8000"
    inputs[0].dispatchEvent(new Event("input"))
    inputs[1].value = "13"
    inputs[1].dispatchEvent(new Event("input"))
    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as ControlSystemsPageHarness
    expect(page.waveformSamples()).toHaveLength(13)
    expect(page.waveformSamples().at(-1)?.timeMs).toBe(8000)
  })

  it("updates component values and rebuilds the working preset labels", async () => {
    const fixture = TestBed.createComponent(ControlSystemsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as ControlSystemsPageHarness
    page.updateComponent("kp", {
      target: { value: "2.6" },
    } as unknown as Event)
    fixture.detectChanges()
    await fixture.whenStable()

    expect(page.workingPreset().components.find((component) => component.id === "kp")?.value).toBe(
      2.6,
    )
    expect(
      page.workingPreset().scene.find((primitive) => primitive.componentId === "kp")?.label,
    ).toBe("Kp 2.60")
  })

  it("applies a guided scenario and restores the authored baseline on reset", async () => {
    const fixture = TestBed.createComponent(ControlSystemsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as ControlSystemsPageHarness

    page.selectPreset("load-disturbance-rejection")
    fixture.detectChanges()
    await fixture.whenStable()

    const initialDisturbance = page
      .workingPreset()
      .components.find((component) => component.id === "disturbance")?.value

    page.applyPresetAction("heavier-disturbance")
    fixture.detectChanges()
    await fixture.whenStable()

    expect(
      page.workingPreset().components.find((component) => component.id === "disturbance")?.value,
    ).toBe(0.34)

    page.resetPresetValues()
    fixture.detectChanges()
    await fixture.whenStable()

    expect(
      page.workingPreset().components.find((component) => component.id === "disturbance")?.value,
    ).toBe(initialDisturbance)
  })

  it("renders authored fixture checkpoints for the active preset", async () => {
    const fixture = TestBed.createComponent(ControlSystemsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const page = fixture.componentInstance as unknown as ControlSystemsPageHarness

    expect(page.parityCheckpointCards()).toHaveLength(3)
    expect(page.parityCheckpointCards().every((card) => card.mismatchedSignalCount === 0)).toBe(
      true,
    )
    expect(page.checkpointSummary()).toContain("currently match the authored Phase 13 fixture")
    expect(host.querySelectorAll(".control-systems-page__checkpoint-card")).toHaveLength(3)
  })

  it("validates an imported parity pack against the local phase 13 coverage", async () => {
    const fixture = TestBed.createComponent(ControlSystemsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as ControlSystemsPageHarness
    const serializedParityPack = serializeControlSystemsParityPack(createControlSystemsParityPack())
    const importedFile = new File(
      [serializedParityPack],
      "phase-13-control-systems-parity-pack.json",
      {
        type: "application/json",
      },
    )

    await page.importParityPack({
      target: {
        files: {
          item: () => importedFile,
        },
        value: "phase-13-control-systems-parity-pack.json",
      },
    } as unknown as Event)

    fixture.detectChanges()
    await fixture.whenStable()

    expect(page.parityImportStatus().tone).toBe("success")
    expect(page.parityImportStatus().summary).toContain(
      "matches the current Phase 13 preset library",
    )
  })
})
