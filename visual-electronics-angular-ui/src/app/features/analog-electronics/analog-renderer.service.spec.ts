import { describe, expect, it, vi } from "vitest"

import { ANALOG_PRESETS, type AnalogScenePrimitive } from "./analog-electronics.models"
import { AnalogRendererService } from "./analog-renderer.service"

describe("AnalogRendererService", () => {
  it("builds native WebGPU geometry from analog scene primitives", () => {
    const service = new AnalogRendererService()
    const canvas = { width: 460, height: 260 } as HTMLCanvasElement
    const rcPreset = ANALOG_PRESETS.find((preset) => preset.id === "rc-low-pass")

    if (!rcPreset) {
      throw new Error("Missing rc-low-pass preset")
    }

    const geometry = (
      service as unknown as {
        buildWebGpuGeometry(
          targetCanvas: HTMLCanvasElement,
          primitives: readonly AnalogScenePrimitive[],
        ): {
          lineVertices: Float32Array
          triangleVertices: Float32Array
        }
      }
    ).buildWebGpuGeometry(canvas, rcPreset.scene)

    expect(geometry.lineVertices.length).toBeGreaterThan(0)
    expect(geometry.triangleVertices.length).toBeGreaterThan(0)
    expectFloatArrayCloseTo(
      Array.from(geometry.lineVertices.slice(0, 12)),
      [
        -0.8260869383811951, 0.3076923191547394, 0.49019607843137253, 0.8274509803921568,
        0.9882352941176471, 1, -0.6086956262588501, 0.3076923191547394, 0.49019607843137253,
        0.8274509803921568, 0.9882352941176471, 1,
      ],
    )
    expect(geometry.triangleVertices.length).toBeGreaterThan(2000)
  })

  it("emits label geometry with the label accent color", () => {
    const service = new AnalogRendererService()
    const canvas = { width: 460, height: 260 } as HTMLCanvasElement
    const geometry = (
      service as unknown as {
        buildWebGpuGeometry(
          targetCanvas: HTMLCanvasElement,
          primitives: readonly AnalogScenePrimitive[],
        ): {
          lineVertices: Float32Array
          triangleVertices: Float32Array
        }
      }
    ).buildWebGpuGeometry(canvas, [
      { id: "label-1", kind: "label", x: 50, y: 60, label: "Gain trace" },
    ])

    expectFloatArrayCloseTo(
      Array.from(geometry.lineVertices.slice(2, 6)),
      [0.6235294117647059, 0.7058823529411765, 0.7803921568627451, 1],
    )
    expect(geometry.lineVertices.length).toBeGreaterThan(100)
    expect(geometry.triangleVertices.length).toBeGreaterThan(100)
  })

  it("uploads non-empty vertex data and skips queue writes for empty buffers", () => {
    const service = new AnalogRendererService()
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
    expect(writeBuffer.mock.calls[0]?.[2]).toBeInstanceOf(Float32Array)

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
