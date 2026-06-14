// @vitest-environment jsdom

import { readFile } from "node:fs/promises"

import { PLATFORM_ID, ɵresolveComponentResources as resolveComponentResources } from "@angular/core"
import { getTestBed, TestBed } from "@angular/core/testing"
import { BrowserTestingModule, platformBrowserTesting } from "@angular/platform-browser/testing"
import { afterEach, beforeEach, describe, expect, it, vi } from "vitest"

import {
  createBatteryManagementParityPack,
  serializeBatteryManagementParityPack,
} from "./battery-management.fixtures"
import type {
  BatteryManagementPreset,
  BatteryMetric,
  RendererStatus,
} from "./battery-management.models"
import { BatteryManagementPage } from "./battery-management.page"
import { BatteryRendererService } from "./battery-renderer.service"

interface BatteryParityImportStatus {
  readonly tone: "neutral" | "success" | "warning" | "error"
  readonly summary: string
}

interface BatteryManagementPageHarness {
  readonly selectedPreset: () => BatteryManagementPreset
  readonly activeCircuit: () => BatteryManagementPreset
  readonly metrics: () => readonly BatteryMetric[]
  readonly checkpointSummary: () => string
  readonly parityCheckpointCards: () => readonly { id: string; mismatchedSignalCount: number }[]
  readonly parityImportStatus: () => BatteryParityImportStatus
  readonly presetActions: () => readonly { id: string }[]
  readonly updateComponentValue: (componentId: string, rawValue: string) => void
  readonly applyPresetAction: (actionId: string) => void
  readonly importParityPack: (event: Event) => Promise<void>
}

if (
  !(globalThis as { __batteryPageTestEnvironmentInitialized?: boolean })
    .__batteryPageTestEnvironmentInitialized
) {
  getTestBed().initTestEnvironment(BrowserTestingModule, platformBrowserTesting())
  ;(
    globalThis as { __batteryPageTestEnvironmentInitialized?: boolean }
  ).__batteryPageTestEnvironmentInitialized = true
}

describe("BatteryManagementPage", () => {
  const rendererStatus: RendererStatus = {
    preferred: "webgpu",
    active: "canvas2d",
    available: ["canvas2d"],
    summary: "Canvas fallback active for test rendering.",
  }

  beforeEach(async () => {
    await resolveComponentResources((url) => readFile(new URL(url, import.meta.url), "utf8"))

    await TestBed.configureTestingModule({
      imports: [BatteryManagementPage],
      providers: [
        { provide: PLATFORM_ID, useValue: "server" },
        {
          provide: BatteryRendererService,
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

  it("renders the phase 11 shell with preset, preview, and waveform sections", async () => {
    const fixture = TestBed.createComponent(BatteryManagementPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement

    expect(host.textContent).toContain("Battery management workbench")
    expect(host.textContent).toContain("Cell Monitoring Baseline")
    expect(host.textContent).toContain("Schematic preview")
    expect(host.textContent).toContain("BMS analysis")
    expect(host.textContent).toContain("Component editor")
    expect(host.textContent).toContain("Waveform scope")
    expect(host.textContent).toContain("Fixture checkpoints")
    expect(host.textContent).toContain("Phase 11 contract")
    expect(host.textContent).toContain("Preset scenarios")
    expect(host.textContent).toContain("Download Phase 11 parity pack")
    expect(host.textContent).toContain("Verify imported parity pack")
    expect(
      host.querySelector(
        'canvas[aria-label="Canvas preview of the selected battery-management circuit"]',
      ),
    ).toBeTruthy()
    expect(
      host.querySelector('svg[aria-label="Battery waveform scope for the selected preset"]'),
    ).toBeTruthy()
  })

  it("switches presets and recomputes active metrics", async () => {
    const fixture = TestBed.createComponent(BatteryManagementPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const protectionButton = Array.from(
      host.querySelectorAll<HTMLButtonElement>(".battery-page__preset-button"),
    ).find((button) => button.textContent?.includes("Pack Protection Trip"))

    expect(protectionButton).toBeTruthy()

    protectionButton?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as BatteryManagementPageHarness
    const switchLoss = page.metrics().find((metric) => metric.label === "Switch Loss")

    expect(page.selectedPreset().id).toBe("pack-protection-trip")
    expect(page.activeCircuit().title).toBe("Pack Protection Trip")
    expect(switchLoss?.value).toBe(49)
  })

  it("restores authored component values on reset", async () => {
    const fixture = TestBed.createComponent(BatteryManagementPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const resetButton = host.querySelector<HTMLButtonElement>(".battery-page__reset-button")
    const page = fixture.componentInstance as BatteryManagementPageHarness

    page.updateComponentValue("cell1", "4.05")
    fixture.detectChanges()
    await fixture.whenStable()

    expect(
      page.activeCircuit().components.find((component) => component.id === "cell1")?.value,
    ).toBe(4.05)

    resetButton?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    expect(
      page.activeCircuit().components.find((component) => component.id === "cell1")?.value,
    ).toBe(3.95)
  })

  it("applies a guided scenario and restores the authored baseline on reset", async () => {
    const fixture = TestBed.createComponent(BatteryManagementPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const scenarioButtons = Array.from(
      host.querySelectorAll<HTMLButtonElement>(".battery-page__scenario-action"),
    )
    const resetButton = host.querySelector<HTMLButtonElement>(".battery-page__scenario-reset")
    const page = fixture.componentInstance as BatteryManagementPageHarness
    const initialCurrent = page
      .activeCircuit()
      .components.find((component) => component.id === "packCurrent")?.value

    expect(page.presetActions().length).toBeGreaterThan(0)

    scenarioButtons[0]?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const updatedCurrent = page
      .activeCircuit()
      .components.find((component) => component.id === "packCurrent")?.value

    expect(updatedCurrent).not.toBe(initialCurrent)
    expect(updatedCurrent).toBe(26)

    resetButton?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    expect(
      page.activeCircuit().components.find((component) => component.id === "packCurrent")?.value,
    ).toBe(initialCurrent)
  })

  it("renders authored fixture checkpoints for the active preset", async () => {
    const fixture = TestBed.createComponent(BatteryManagementPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const page = fixture.componentInstance as BatteryManagementPageHarness

    expect(page.parityCheckpointCards()).toHaveLength(3)
    expect(page.parityCheckpointCards().every((card) => card.mismatchedSignalCount === 0)).toBe(
      true,
    )
    expect(page.checkpointSummary()).toContain("currently match the authored Phase 11 fixture")
    expect(host.querySelectorAll(".battery-page__checkpoint-card")).toHaveLength(3)
  })

  it("validates an imported parity pack against the local phase 11 coverage", async () => {
    const fixture = TestBed.createComponent(BatteryManagementPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as BatteryManagementPageHarness
    const serializedParityPack = serializeBatteryManagementParityPack(
      createBatteryManagementParityPack(),
    )
    const importedFile = new File(
      [serializedParityPack],
      "phase-11-battery-management-parity-pack.json",
      {
        type: "application/json",
      },
    )

    await page.importParityPack({
      target: {
        files: {
          item: () => importedFile,
        },
        value: "phase-11-battery-management-parity-pack.json",
      },
    } as unknown as Event)

    fixture.detectChanges()
    await fixture.whenStable()

    expect(page.parityImportStatus().tone).toBe("success")
    expect(page.parityImportStatus().summary).toContain(
      "matches the current Phase 11 preset library",
    )
  })
})
