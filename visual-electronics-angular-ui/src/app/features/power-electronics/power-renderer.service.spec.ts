import { describe, expect, it, vi } from "vitest"

import { POWER_ELECTRONICS_PRESETS, type PowerScenePrimitive } from "./power-electronics.models"
import { PowerRendererService } from "./power-renderer.service"

describe("PowerRendererService", () => {
  it("builds native WebGPU geometry from power scene primitives", () => {
    const service = new PowerRendererService()
    const canvas = { width: 460, height: 260 } as HTMLCanvasElement
    const buckPreset = POWER_ELECTRONICS_PRESETS.find(
      (preset) => preset.id === "buck-converter-basics",
    )

    if (!buckPreset) {
      throw new Error("Missing buck-converter-basics preset")
    }

    const geometry = (
      service as unknown as {
        buildWebGpuGeometry(
          targetCanvas: HTMLCanvasElement,
          primitives: readonly PowerScenePrimitive[],
        ): {
          lineVertices: Float32Array
          triangleVertices: Float32Array
        }
      }
    ).buildWebGpuGeometry(canvas, buckPreset.scene)

    expect(geometry.lineVertices.length).toBeGreaterThan(0)
    expect(geometry.triangleVertices.length).toBeGreaterThan(0)
    expect(
      Array.from(geometry.lineVertices.slice(0, 6)).every((value) => Number.isFinite(value)),
    ).toBe(true)
  })

  it("emits label geometry with the label accent color", () => {
    const service = new PowerRendererService()
    const canvas = { width: 460, height: 260 } as HTMLCanvasElement
    const geometry = (
      service as unknown as {
        buildWebGpuGeometry(
          targetCanvas: HTMLCanvasElement,
          primitives: readonly PowerScenePrimitive[],
        ): {
          lineVertices: Float32Array
          triangleVertices: Float32Array
        }
      }
    ).buildWebGpuGeometry(canvas, [
      { id: "label-1", kind: "label", x: 50, y: 60, label: "Thermal margin trace" },
    ])

    expectFloatArrayCloseTo(
      Array.from(geometry.lineVertices.slice(2, 6)),
      [0.7490196078431373, 0.8627450980392157, 1, 1],
    )
    expect(geometry.lineVertices.length).toBeGreaterThan(10)
    expect(geometry.triangleVertices.length).toBeGreaterThan(10)
  })

  it("uploads non-empty vertex data and skips queue writes for empty buffers", () => {
    const service = new PowerRendererService()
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
