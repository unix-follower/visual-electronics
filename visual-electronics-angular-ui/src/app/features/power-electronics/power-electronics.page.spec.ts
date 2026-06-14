// @vitest-environment jsdom

import { readFile } from "node:fs/promises"

import { PLATFORM_ID, ɵresolveComponentResources as resolveComponentResources } from "@angular/core"
import { getTestBed, TestBed } from "@angular/core/testing"
import { BrowserTestingModule, platformBrowserTesting } from "@angular/platform-browser/testing"
import { afterEach, beforeEach, describe, expect, it, vi } from "vitest"

import {
  createPowerElectronicsParityPack,
  serializePowerElectronicsParityPack,
} from "./power-electronics.fixtures"
import type { PowerCircuitPreset, PowerMetric, RendererStatus } from "./power-electronics.models"
import { PowerElectronicsPage } from "./power-electronics.page"
import { PowerRendererService } from "./power-renderer.service"

interface PowerElectronicsPageHarness {
  readonly selectedPreset: () => PowerCircuitPreset
  readonly activeCircuit: () => PowerCircuitPreset
  readonly metrics: () => readonly PowerMetric[]
}

if (
  !(globalThis as { __powerPageTestEnvironmentInitialized?: boolean })
    .__powerPageTestEnvironmentInitialized
) {
  getTestBed().initTestEnvironment(BrowserTestingModule, platformBrowserTesting())
  ;(
    globalThis as { __powerPageTestEnvironmentInitialized?: boolean }
  ).__powerPageTestEnvironmentInitialized = true
}

describe("PowerElectronicsPage", () => {
  const rendererStatus: RendererStatus = {
    preferred: "webgpu",
    active: "canvas2d",
    available: ["canvas2d"],
    summary: "Canvas fallback active for test rendering.",
  }

  beforeEach(async () => {
    await resolveComponentResources((url) => readFile(new URL(url, import.meta.url), "utf8"))

    await TestBed.configureTestingModule({
      imports: [PowerElectronicsPage],
      providers: [
        { provide: PLATFORM_ID, useValue: "server" },
        {
          provide: PowerRendererService,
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

  it("renders the phase 9 shell with preset, preview, and parity sections", async () => {
    const fixture = TestBed.createComponent(PowerElectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement

    expect(host.textContent).toContain("Power electronics workbench")
    expect(host.textContent).toContain("Buck Converter Basics")
    expect(host.textContent).toContain("Schematic preview")
    expect(host.textContent).toContain("Power-stage analysis")
    expect(host.textContent).toContain("Preset scenarios")
    expect(host.textContent).toContain("Waveform scope")
    expect(host.textContent).toContain("Fixture checkpoints")
    expect(host.textContent).toContain("Download Phase 9 parity pack")
    expect(
      host.querySelector('canvas[aria-label="Canvas preview of the selected power circuit"]'),
    ).toBeTruthy()
    expect(
      host.querySelector('svg[aria-label="Power waveform scope for the selected preset"]'),
    ).toBeTruthy()
  })

  it("switches presets and recomputes active metrics", async () => {
    const fixture = TestBed.createComponent(PowerElectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const pfcButton = Array.from(host.querySelectorAll<HTMLButtonElement>(".preset-card")).find(
      (button) => button.textContent?.includes("PFC Boost Stage"),
    )

    expect(pfcButton).toBeTruthy()

    pfcButton?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const page = fixture.componentInstance as unknown as PowerElectronicsPageHarness
    const busMetric = page.metrics().find((metric) => metric.label === "Bus Voltage")

    expect(page.selectedPreset().id).toBe("pfc-boost-stage")
    expect(page.activeCircuit().title).toBe("PFC Boost Stage")
    expect(busMetric?.value).toBe(400)
  })

  it("applies a guided scenario and restores the authored baseline on reset", async () => {
    const fixture = TestBed.createComponent(PowerElectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const scenarioButtons = Array.from(
      host.querySelectorAll<HTMLButtonElement>(".scenario-panel__action"),
    )
    const resetButton = host.querySelector<HTMLButtonElement>(".scenario-panel__reset")
    const page = fixture.componentInstance as unknown as PowerElectronicsPageHarness

    const initialDuty = page
      .activeCircuit()
      .components.find((component) => component.id === "fsw")?.value

    scenarioButtons[0]?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    const updatedFrequency = page
      .activeCircuit()
      .components.find((component) => component.id === "fsw")?.value

    expect(updatedFrequency).not.toBe(initialDuty)
    expect(updatedFrequency).toBe(260)

    resetButton?.click()
    fixture.detectChanges()
    await fixture.whenStable()

    expect(page.activeCircuit().components.find((component) => component.id === "fsw")?.value).toBe(
      initialDuty,
    )
  })

  it("accepts an imported parity pack that matches current Phase 9 coverage", async () => {
    const fixture = TestBed.createComponent(PowerElectronicsPage)

    fixture.detectChanges()
    await fixture.whenStable()

    const host = fixture.nativeElement as HTMLElement
    const parityInput = host.querySelector<HTMLInputElement>(".parity-export__input input")

    if (!parityInput) {
      throw new Error("Expected parity import input")
    }

    const parityFile = new File(
      [serializePowerElectronicsParityPack(createPowerElectronicsParityPack())],
      "phase-9-power-electronics-parity-pack.json",
      { type: "application/json" },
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
      "Imported parity pack matches the current Phase 9 preset library.",
    )
    expect(host.textContent).toContain(
      "7 presets and 7 fixtures are aligned for downstream handoff.",
    )
    expect(host.textContent).toContain("Format phase-9-power-electronics-v1")
    expect(host.textContent).toContain("Generated 2026-06-05T00:00:00.000Z")
  })
})
