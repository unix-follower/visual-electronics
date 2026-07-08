import { Injectable } from "@angular/core"

import type {
  DigitalCircuitPreset,
  DigitalScenePrimitive,
  RendererStatus,
} from "./digital-electronics.models"

const GPU_BUFFER_USAGE_COPY_DST = 0x08
const GPU_BUFFER_USAGE_VERTEX = 0x20
const DEFAULT_STROKE_WIDTH = 2.4

interface GpuLike {
  requestAdapter(): Promise<GpuAdapterLike | null>
  getPreferredCanvasFormat?(): string
}

interface NavigatorWithGpu extends Navigator {
  gpu?: GpuLike
}

interface GpuAdapterLike {
  requestDevice(): Promise<GpuDeviceLike>
}

interface GpuDeviceLike {
  queue: GpuQueueLike
  createShaderModule(descriptor: { code: string }): GpuShaderModuleLike
  createBuffer(descriptor: { size: number; usage: number }): GpuBufferLike
  createRenderPipeline(descriptor: unknown): GpuRenderPipelineLike
  createCommandEncoder(): GpuCommandEncoderLike
}

interface GpuQueueLike {
  writeBuffer(buffer: GpuBufferLike, bufferOffset: number, data: Float32Array): void
  submit(commandBuffers: unknown[]): void
}

interface GpuCanvasContextLike {
  configure(configuration: unknown): void
  getCurrentTexture(): GpuTextureLike
}

interface GpuBufferLike {
  destroy?(): void
}

interface GpuTextureLike {
  createView(): GpuTextureViewLike
}

interface GpuTextureViewLike {}
interface GpuShaderModuleLike {}
interface GpuRenderPipelineLike {}

interface GpuCommandEncoderLike {
  beginRenderPass(descriptor: unknown): GpuRenderPassEncoderLike
  finish(): unknown
}

interface GpuRenderPassEncoderLike {
  setPipeline(pipeline: GpuRenderPipelineLike): void
  setVertexBuffer(slot: number, buffer: GpuBufferLike): void
  draw(
    vertexCount: number,
    instanceCount?: number,
    firstVertex?: number,
    firstInstance?: number,
  ): void
  end(): void
}

interface WebGpuSession {
  readonly context: GpuCanvasContextLike
  readonly device: GpuDeviceLike
  readonly linePipeline: GpuRenderPipelineLike
  readonly trianglePipeline: GpuRenderPipelineLike
}

interface WebGpuGeometry {
  readonly lineVertices: Float32Array
  readonly triangleVertices: Float32Array
}

const STROKE_COLOR = hexToRgb("#93c5fd")
const FILL_COLOR = hexToRgb("#dbeafe")
const LABEL_COLOR = hexToRgb("#bfdbfe")
const ACCENT_COLOR = hexToRgb("#f59e0b")

@Injectable({ providedIn: "root" })
export class DigitalRendererService {
  private readonly webGpuSessions = new WeakMap<HTMLCanvasElement, WebGpuSession>()

  getRendererStatus(): RendererStatus {
    const hasWebGpu = this.getNavigatorGpu() !== undefined

    return {
      preferred: "webgpu",
      active: hasWebGpu ? "webgpu" : "canvas2d",
      available: hasWebGpu ? ["webgpu", "canvas2d"] : ["canvas2d"],
      summary: hasWebGpu
        ? "WebGPU is available on this device; the digital preview will prefer native WebGPU primitives and fall back to Canvas 2D if initialization fails."
        : "WebGPU is unavailable here, so the digital preview uses the Canvas 2D fallback contract.",
    }
  }

  async renderCircuit(
    canvas: HTMLCanvasElement,
    circuit: DigitalCircuitPreset,
  ): Promise<RendererStatus> {
    const webGpuStatus = await this.tryRenderWithWebGpu(canvas, circuit)

    if (webGpuStatus) {
      return webGpuStatus
    }

    this.renderWithCanvas(canvas, circuit)

    return {
      preferred: "webgpu",
      active: "canvas2d",
      available: this.getNavigatorGpu() ? ["webgpu", "canvas2d"] : ["canvas2d"],
      summary: "Canvas 2D fallback is active for this digital preview.",
    }
  }

  private async tryRenderWithWebGpu(
    canvas: HTMLCanvasElement,
    circuit: DigitalCircuitPreset,
  ): Promise<RendererStatus | null> {
    const gpu = this.getNavigatorGpu()

    if (!gpu) {
      return null
    }

    try {
      const session = await this.getOrCreateWebGpuSession(canvas, gpu)
      const geometry = this.buildWebGpuGeometry(canvas, circuit.scene)
      const encoder = session.device.createCommandEncoder()
      const pass = encoder.beginRenderPass({
        colorAttachments: [
          {
            view: session.context.getCurrentTexture().createView(),
            clearValue: { r: 0.031, g: 0.058, b: 0.109, a: 1 },
            loadOp: "clear",
            storeOp: "store",
          },
        ],
      })

      const lineBuffer = this.createVertexBuffer(session.device, geometry.lineVertices)
      const triangleBuffer = this.createVertexBuffer(session.device, geometry.triangleVertices)

      if (geometry.triangleVertices.length > 0) {
        pass.setPipeline(session.trianglePipeline)
        pass.setVertexBuffer(0, triangleBuffer)
        pass.draw(geometry.triangleVertices.length / 6)
      }

      if (geometry.lineVertices.length > 0) {
        pass.setPipeline(session.linePipeline)
        pass.setVertexBuffer(0, lineBuffer)
        pass.draw(geometry.lineVertices.length / 6)
      }

      pass.end()
      session.device.queue.submit([encoder.finish()])
      lineBuffer.destroy?.()
      triangleBuffer.destroy?.()

      return {
        preferred: "webgpu",
        active: "webgpu",
        available: ["webgpu", "canvas2d"],
        summary:
          "WebGPU preview is rendering the current digital circuit directly from schematic primitives.",
      }
    } catch {
      return null
    }
  }

  private async getOrCreateWebGpuSession(
    canvas: HTMLCanvasElement,
    gpu: GpuLike,
  ): Promise<WebGpuSession> {
    const existingSession = this.webGpuSessions.get(canvas)

    if (existingSession) {
      return existingSession
    }

    const adapter = await gpu.requestAdapter()

    if (!adapter) {
      throw new Error("WebGPU adapter unavailable")
    }

    const context = canvas.getContext("webgpu") as GpuCanvasContextLike | null

    if (!context) {
      throw new Error("WebGPU canvas context unavailable")
    }

    const device = await adapter.requestDevice()
    const format = gpu.getPreferredCanvasFormat?.() ?? "bgra8unorm"
    const shaderModule = device.createShaderModule({
      code: `
        struct VertexIn {
          @location(0) position : vec2f,
          @location(1) color : vec4f
        };

        struct VertexOut {
          @builtin(position) position : vec4f,
          @location(0) color : vec4f
        };

        @vertex
        fn vs_main(vertex : VertexIn) -> VertexOut {
          var output : VertexOut;
          output.position = vec4f(vertex.position, 0.0, 1.0);
          output.color = vertex.color;
          return output;
        }

        @fragment
        fn fs_main(@location(0) color : vec4f) -> @location(0) vec4f {
          return color;
        }
      `,
    })
    const vertexBufferLayout = {
      arrayStride: 24,
      attributes: [
        {
          shaderLocation: 0,
          offset: 0,
          format: "float32x2",
        },
        {
          shaderLocation: 1,
          offset: 8,
          format: "float32x4",
        },
      ],
    }
    const linePipeline = device.createRenderPipeline({
      layout: "auto",
      vertex: {
        module: shaderModule,
        entryPoint: "vs_main",
        buffers: [vertexBufferLayout],
      },
      fragment: {
        module: shaderModule,
        entryPoint: "fs_main",
        targets: [{ format }],
      },
      primitive: { topology: "line-list" },
    })
    const trianglePipeline = device.createRenderPipeline({
      layout: "auto",
      vertex: {
        module: shaderModule,
        entryPoint: "vs_main",
        buffers: [vertexBufferLayout],
      },
      fragment: {
        module: shaderModule,
        entryPoint: "fs_main",
        targets: [{ format }],
      },
      primitive: { topology: "triangle-list" },
    })

    context.configure({
      device,
      format,
      alphaMode: "opaque",
    })

    const session: WebGpuSession = {
      context,
      device,
      linePipeline,
      trianglePipeline,
    }

    this.webGpuSessions.set(canvas, session)

    return session
  }

  private createVertexBuffer(device: GpuDeviceLike, vertices: Float32Array): GpuBufferLike {
    const size = Math.max(vertices.byteLength, 24)
    const buffer = device.createBuffer({
      size,
      usage: GPU_BUFFER_USAGE_VERTEX | GPU_BUFFER_USAGE_COPY_DST,
    })

    if (vertices.byteLength > 0) {
      device.queue.writeBuffer(buffer, 0, vertices)
    }

    return buffer
  }

  private buildWebGpuGeometry(
    canvas: HTMLCanvasElement,
    primitives: readonly DigitalScenePrimitive[],
  ): WebGpuGeometry {
    const builder = new PrimitiveGeometryBuilder(canvas.width, canvas.height)

    for (const primitive of primitives) {
      this.appendPrimitiveGeometry(builder, primitive)
    }

    return builder.build()
  }

  private appendPrimitiveGeometry(
    builder: PrimitiveGeometryBuilder,
    primitive: DigitalScenePrimitive,
  ): void {
    switch (primitive.kind) {
      case "wire":
        builder.addStrokeLine(
          primitive.x,
          primitive.y,
          primitive.x2 ?? primitive.x,
          primitive.y2 ?? primitive.y,
          STROKE_COLOR,
          DEFAULT_STROKE_WIDTH,
        )
        return
      case "input":
        this.appendInputGeometry(builder, primitive)
        return
      case "output":
        this.appendOutputGeometry(builder, primitive)
        return
      case "gate":
      case "register":
        this.appendGateGeometry(builder, primitive)
        return
      case "clock":
        this.appendClockGeometry(builder, primitive)
        return
      case "node":
        builder.addFilledRect(primitive.x - 4, primitive.y - 4, 8, 8, FILL_COLOR)
        return
      case "label":
        if (primitive.label) {
          builder.addTextLabel(primitive.label, primitive.x, primitive.y, LABEL_COLOR)
        }
        return
    }
  }

  private appendInputGeometry(
    builder: PrimitiveGeometryBuilder,
    primitive: DigitalScenePrimitive,
  ): void {
    builder.addFilledRect(primitive.x, primitive.y, 44, 22, FILL_COLOR)
    builder.addOutlinedRect(primitive.x, primitive.y, 44, 22, STROKE_COLOR, DEFAULT_STROKE_WIDTH)

    if (primitive.label) {
      builder.addTextLabel(primitive.label, primitive.x + 4, primitive.y + 14, LABEL_COLOR)
    }
  }

  private appendOutputGeometry(
    builder: PrimitiveGeometryBuilder,
    primitive: DigitalScenePrimitive,
  ): void {
    builder.addFilledRect(primitive.x, primitive.y, 52, 24, ACCENT_COLOR)
    builder.addOutlinedRect(primitive.x, primitive.y, 52, 24, STROKE_COLOR, DEFAULT_STROKE_WIDTH)

    if (primitive.label) {
      builder.addTextLabel(primitive.label, primitive.x + 5, primitive.y + 15, LABEL_COLOR)
    }
  }

  private appendGateGeometry(
    builder: PrimitiveGeometryBuilder,
    primitive: DigitalScenePrimitive,
  ): void {
    builder.addFilledRect(primitive.x, primitive.y, 88, 54, FILL_COLOR)
    builder.addOutlinedRect(primitive.x, primitive.y, 88, 54, STROKE_COLOR, DEFAULT_STROKE_WIDTH)

    if (primitive.label) {
      builder.addTextLabel(primitive.label, primitive.x + 10, primitive.y + 28, LABEL_COLOR)
    }
  }

  private appendClockGeometry(
    builder: PrimitiveGeometryBuilder,
    primitive: DigitalScenePrimitive,
  ): void {
    builder.addStrokeLine(
      primitive.x,
      primitive.y + 12,
      primitive.x + 12,
      primitive.y + 12,
      STROKE_COLOR,
      DEFAULT_STROKE_WIDTH,
    )
    builder.addStrokeLine(
      primitive.x + 12,
      primitive.y + 12,
      primitive.x + 12,
      primitive.y,
      STROKE_COLOR,
      DEFAULT_STROKE_WIDTH,
    )
    builder.addStrokeLine(
      primitive.x + 12,
      primitive.y,
      primitive.x + 28,
      primitive.y,
      STROKE_COLOR,
      DEFAULT_STROKE_WIDTH,
    )
    builder.addStrokeLine(
      primitive.x + 28,
      primitive.y,
      primitive.x + 28,
      primitive.y + 24,
      STROKE_COLOR,
      DEFAULT_STROKE_WIDTH,
    )
    builder.addStrokeLine(
      primitive.x + 28,
      primitive.y + 24,
      primitive.x + 44,
      primitive.y + 24,
      STROKE_COLOR,
      DEFAULT_STROKE_WIDTH,
    )

    if (primitive.label) {
      builder.addTextLabel(primitive.label, primitive.x + 50, primitive.y + 14, LABEL_COLOR)
    }
  }

  private renderWithCanvas(canvas: HTMLCanvasElement, circuit: DigitalCircuitPreset): void {
    const context = canvas.getContext("2d")

    if (!context) {
      return
    }

    context.clearRect(0, 0, canvas.width, canvas.height)
    context.fillStyle = "#08111d"
    context.fillRect(0, 0, canvas.width, canvas.height)
    context.strokeStyle = "#93c5fd"
    context.fillStyle = "#dbeafe"
    context.lineWidth = DEFAULT_STROKE_WIDTH
    context.font = "12px Menlo, monospace"

    for (const primitive of circuit.scene) {
      switch (primitive.kind) {
        case "wire":
          context.beginPath()
          context.moveTo(primitive.x, primitive.y)
          context.lineTo(primitive.x2 ?? primitive.x, primitive.y2 ?? primitive.y)
          context.stroke()
          break
        case "input":
        case "output":
          context.fillRect(primitive.x, primitive.y, 48, 24)
          context.strokeRect(primitive.x, primitive.y, 48, 24)
          break
        case "gate":
        case "register":
          context.fillRect(primitive.x, primitive.y, 88, 54)
          context.strokeRect(primitive.x, primitive.y, 88, 54)
          break
        case "clock":
          context.beginPath()
          context.moveTo(primitive.x, primitive.y + 12)
          context.lineTo(primitive.x + 12, primitive.y + 12)
          context.lineTo(primitive.x + 12, primitive.y)
          context.lineTo(primitive.x + 28, primitive.y)
          context.lineTo(primitive.x + 28, primitive.y + 24)
          context.lineTo(primitive.x + 44, primitive.y + 24)
          context.stroke()
          break
        case "label":
          break
        case "node":
          context.fillRect(primitive.x - 4, primitive.y - 4, 8, 8)
          break
      }

      if (primitive.label) {
        context.fillStyle = "#bfdbfe"
        context.fillText(primitive.label, primitive.x + 4, primitive.y - 6)
        context.fillStyle = "#dbeafe"
      }
    }
  }

  private getNavigatorGpu(): GpuLike | undefined {
    return (globalThis.navigator as NavigatorWithGpu | undefined)?.gpu
  }
}

class PrimitiveGeometryBuilder {
  private readonly lineVertices: number[] = []
  private readonly triangleVertices: number[] = []

  constructor(
    private readonly width: number,
    private readonly height: number,
  ) {}

  build(): WebGpuGeometry {
    return {
      lineVertices: new Float32Array(this.lineVertices),
      triangleVertices: new Float32Array(this.triangleVertices),
    }
  }

  addStrokeLine(
    x1: number,
    y1: number,
    x2: number,
    y2: number,
    color: readonly number[],
    _strokeWidth: number,
  ): void {
    this.pushLineVertex(x1, y1, color)
    this.pushLineVertex(x2, y2, color)
  }

  addFilledRect(
    x: number,
    y: number,
    width: number,
    height: number,
    color: readonly number[],
  ): void {
    this.pushTriangleVertex(x, y, color)
    this.pushTriangleVertex(x + width, y, color)
    this.pushTriangleVertex(x + width, y + height, color)
    this.pushTriangleVertex(x, y, color)
    this.pushTriangleVertex(x + width, y + height, color)
    this.pushTriangleVertex(x, y + height, color)
  }

  addOutlinedRect(
    x: number,
    y: number,
    width: number,
    height: number,
    color: readonly number[],
    strokeWidth: number,
  ): void {
    this.addStrokeLine(x, y, x + width, y, color, strokeWidth)
    this.addStrokeLine(x + width, y, x + width, y + height, color, strokeWidth)
    this.addStrokeLine(x + width, y + height, x, y + height, color, strokeWidth)
    this.addStrokeLine(x, y + height, x, y, color, strokeWidth)
  }

  addTextLabel(text: string, x: number, y: number, color: readonly number[]): void {
    const width = Math.max(18, text.length * 4.5)
    this.addStrokeLine(x, y, x + width, y, color, 1.2)
    this.addFilledRect(x, y - 6, Math.min(width, 16), 6, color)
  }

  private pushLineVertex(x: number, y: number, color: readonly number[]): void {
    const [clipX, clipY] = this.toClipSpace(x, y)
    this.lineVertices.push(clipX, clipY, color[0] ?? 0, color[1] ?? 0, color[2] ?? 0, color[3] ?? 1)
  }

  private pushTriangleVertex(x: number, y: number, color: readonly number[]): void {
    const [clipX, clipY] = this.toClipSpace(x, y)
    this.triangleVertices.push(
      clipX,
      clipY,
      color[0] ?? 0,
      color[1] ?? 0,
      color[2] ?? 0,
      color[3] ?? 1,
    )
  }

  private toClipSpace(x: number, y: number): [number, number] {
    return [(x / this.width) * 2 - 1, 1 - (y / this.height) * 2]
  }
}

function hexToRgb(hex: string): readonly number[] {
  const normalizedHex = hex.replace("#", "")
  const red = Number.parseInt(normalizedHex.slice(0, 2), 16) / 255
  const green = Number.parseInt(normalizedHex.slice(2, 4), 16) / 255
  const blue = Number.parseInt(normalizedHex.slice(4, 6), 16) / 255

  return [red, green, blue, 1]
}
