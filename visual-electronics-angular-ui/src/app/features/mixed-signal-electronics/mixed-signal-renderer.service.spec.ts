import { describe, expect, it, vi } from "vitest"

import {
  MIXED_SIGNAL_PRESETS,
  type MixedSignalScenePrimitive,
} from "./mixed-signal-electronics.models"
import { MixedSignalRendererService } from "./mixed-signal-renderer.service"

describe("MixedSignalRendererService", () => {
  it("builds native WebGPU geometry from mixed-signal scene primitives", () => {
    const service = new MixedSignalRendererService()
    const canvas = { width: 460, height: 260 } as HTMLCanvasElement
    const comparatorPreset = MIXED_SIGNAL_PRESETS.find(
      (preset) => preset.id === "comparator-threshold",
    )

    if (!comparatorPreset) {
      throw new Error("Missing comparator-threshold preset")
    }

    const geometry = (
      service as unknown as {
        buildWebGpuGeometry(
          targetCanvas: HTMLCanvasElement,
          primitives: readonly MixedSignalScenePrimitive[],
        ): {
          lineVertices: Float32Array
          triangleVertices: Float32Array
        }
      }
    ).buildWebGpuGeometry(canvas, comparatorPreset.scene)

    expect(geometry.lineVertices.length).toBeGreaterThan(0)
    expect(geometry.triangleVertices.length).toBeGreaterThan(0)
    expect(
      Array.from(geometry.lineVertices.slice(0, 6)).every((value) => Number.isFinite(value)),
    ).toBe(true)
  })

  it("emits label geometry with the label accent color", () => {
    const service = new MixedSignalRendererService()
    const canvas = { width: 460, height: 260 } as HTMLCanvasElement
    const geometry = (
      service as unknown as {
        buildWebGpuGeometry(
          targetCanvas: HTMLCanvasElement,
          primitives: readonly MixedSignalScenePrimitive[],
        ): {
          lineVertices: Float32Array
          triangleVertices: Float32Array
        }
      }
    ).buildWebGpuGeometry(canvas, [
      { id: "label-1", kind: "label", x: 50, y: 60, label: "PLL lock trace" },
    ])

    expectFloatArrayCloseTo(
      Array.from(geometry.lineVertices.slice(2, 6)),
      [0.7490196078431373, 0.8588235294117647, 0.996078431372549, 1],
    )
    expect(geometry.lineVertices.length).toBeGreaterThan(10)
    expect(geometry.triangleVertices.length).toBeGreaterThan(10)
  })

  it("uploads non-empty vertex data and skips queue writes for empty buffers", () => {
    const service = new MixedSignalRendererService()
    const writeBuffer = vi.fn()
    const createBuffer = vi.fn(() => ({ destroy: vi.fn() }))
    const device = {
      queue: { writeBuffer },
      createBuffer,
    }

    ;(
      service as unknown as {
        createVertexBuffer(targetDevice: typeof device, vertices: Float32Array): unknown
      }
    ).createVertexBuffer(device, new Float32Array([1, 2, 3, 4, 5, 6]))

    expect(createBuffer).toHaveBeenCalledWith({
      size: 24,
      usage: 40,
    })
    expect(writeBuffer).toHaveBeenCalledTimes(1)

    createBuffer.mockClear()
    writeBuffer.mockClear()

    ;(
      service as unknown as {
        createVertexBuffer(targetDevice: typeof device, vertices: Float32Array): unknown
      }
    ).createVertexBuffer(device, new Float32Array())

    expect(createBuffer).toHaveBeenCalledWith({
      size: 24,
      usage: 40,
    })
    expect(writeBuffer).not.toHaveBeenCalled()
  })
})

function expectFloatArrayCloseTo(actual: readonly number[], expected: readonly number[]): void {
  expect(actual).toHaveLength(expected.length)

  actual.forEach((value, index) => {
    expect(value).toBeCloseTo(expected[index] ?? 0, 6)
  })
}
