// @vitest-environment jsdom

import { readFile } from "node:fs/promises"

import { ɵresolveComponentResources as resolveComponentResources } from "@angular/core"
import { getTestBed, TestBed } from "@angular/core/testing"
import { provideRouter } from "@angular/router"
import { BrowserTestingModule, platformBrowserTesting } from "@angular/platform-browser/testing"
import { afterEach, beforeEach, describe, expect, it } from "vitest"

import { App } from "./app"
import { routes } from "./app.routes"

if (
  !(globalThis as { __appTestEnvironmentInitialized?: boolean }).__appTestEnvironmentInitialized
) {
  getTestBed().initTestEnvironment(BrowserTestingModule, platformBrowserTesting())
  ;(globalThis as { __appTestEnvironmentInitialized?: boolean }).__appTestEnvironmentInitialized =
    true
}

describe("App", () => {
  beforeEach(async () => {
    await resolveComponentResources((url) => readFile(new URL(url, import.meta.url), "utf8"))

    await TestBed.configureTestingModule({
      imports: [App],
      providers: [provideRouter(routes)],
    }).compileComponents()
  })

  afterEach(() => {
    TestBed.resetTestingModule()
  })

  it("should create the app", () => {
    const fixture = TestBed.createComponent(App)
    const app = fixture.componentInstance
    expect(app).toBeTruthy()
  })

  it("should render the application shell navigation", async () => {
    const fixture = TestBed.createComponent(App)
    fixture.detectChanges()
    await fixture.whenStable()

    const compiled = fixture.nativeElement as HTMLElement

    expect(compiled.querySelector("router-outlet")).toBeTruthy()
    expect(compiled.textContent).toContain("Interactive electronics workbenches")
    expect(compiled.textContent).toContain("Analog workbench")
    expect(compiled.textContent).toContain("Digital workbench")
    expect(compiled.textContent).toContain("Mixed-signal workbench")
    expect(compiled.textContent).toContain("RF workbench")
    expect(compiled.textContent).toContain("Power workbench")
    expect(compiled.textContent).toContain("Battery management workbench")
    expect(compiled.textContent).toContain("Control systems workbench")
    expect(compiled.textContent).toContain("Semiconductor microelectronics workbench")
    expect(compiled.textContent).toContain("Optoelectronics and photonics workbench")
    expect(compiled.textContent).toContain("PCB design workbench")
  })
})
