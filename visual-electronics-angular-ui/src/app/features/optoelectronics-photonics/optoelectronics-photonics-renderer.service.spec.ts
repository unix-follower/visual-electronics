import { describe, expect, it, vi } from "vitest"

import { OPTOELECTRONICS_PHOTONICS_PRESETS } from "./optoelectronics-photonics.models"
import { OptoelectronicsPhotonicsRendererService } from "./optoelectronics-photonics-renderer.service"

interface CanvasContextStub {
  clearRect: ReturnType<typeof vi.fn>
  fillRect: ReturnType<typeof vi.fn>
  beginPath: ReturnType<typeof vi.fn>
  arc: ReturnType<typeof vi.fn>
  stroke: ReturnType<typeof vi.fn>
  strokeRect: ReturnType<typeof vi.fn>
  moveTo: ReturnType<typeof vi.fn>
  lineTo: ReturnType<typeof vi.fn>
  fillText: ReturnType<typeof vi.fn>
  fillStyle: string
  strokeStyle: string
  lineWidth: number
  font: string
}

const createCanvasContextStub = (): CanvasContextStub => ({
  clearRect: vi.fn(),
  fillRect: vi.fn(),
  beginPath: vi.fn(),
  arc: vi.fn(),
  stroke: vi.fn(),
  strokeRect: vi.fn(),
  moveTo: vi.fn(),
  lineTo: vi.fn(),
  fillText: vi.fn(),
  fillStyle: "",
  strokeStyle: "",
  lineWidth: 0,
  font: "",
})

describe("OptoelectronicsPhotonicsRendererService", () => {
  it("reports canvas fallback when WebGPU is unavailable", () => {
    const renderer = new OptoelectronicsPhotonicsRendererService()

    const status = renderer.getRendererStatus()

    expect(status.preferred).toBe("webgpu")
    expect(status.active).toBe("canvas2d")
    expect(status.available).toEqual(["canvas2d"])
    expect(status.summary).toContain("Canvas 2D fallback active")
  })

  it("reports WebGPU availability when navigator.gpu exists", () => {
    const renderer = new OptoelectronicsPhotonicsRendererService()
    const originalNavigator = globalThis.navigator

    Object.defineProperty(globalThis, "navigator", {
      configurable: true,
      value: { gpu: {} },
    })

    try {
      const status = renderer.getRendererStatus()

      expect(status.active).toBe("webgpu")
      expect(status.available).toEqual(["webgpu", "canvas2d"])
      expect(status.summary).toContain("WebGPU preview path available")
    } finally {
      Object.defineProperty(globalThis, "navigator", {
        configurable: true,
        value: originalNavigator,
      })
    }
  })

  it("renders the active preset primitives onto a canvas context", () => {
    const renderer = new OptoelectronicsPhotonicsRendererService()
    const context = createCanvasContextStub()
    const canvas = {
      width: 620,
      height: 220,
      getContext: vi.fn(() => context as unknown as CanvasRenderingContext2D),
    } as unknown as HTMLCanvasElement

    renderer.renderOptoelectronicsDiagram(canvas, OPTOELECTRONICS_PHOTONICS_PRESETS[0])

    expect(context.clearRect).toHaveBeenCalledWith(0, 0, 620, 220)
    expect(context.fillRect).toHaveBeenCalledWith(0, 0, 620, 220)
    expect(context.arc).toHaveBeenCalled()
    expect(context.strokeRect).toHaveBeenCalled()
    expect(context.moveTo).toHaveBeenCalled()
    expect(context.lineTo).toHaveBeenCalled()
    expect(context.fillText).toHaveBeenCalled()
  })

  it("exits cleanly when the canvas does not provide a 2d context", () => {
    const renderer = new OptoelectronicsPhotonicsRendererService()
    const getContextSpy = vi.fn(() => null)
    const canvas = {
      width: 620,
      height: 220,
      getContext: getContextSpy,
    } as unknown as HTMLCanvasElement

    expect(() =>
      renderer.renderOptoelectronicsDiagram(canvas, OPTOELECTRONICS_PHOTONICS_PRESETS[1]),
    ).not.toThrow()
    expect(getContextSpy).toHaveBeenCalledWith("2d")
  })
})
