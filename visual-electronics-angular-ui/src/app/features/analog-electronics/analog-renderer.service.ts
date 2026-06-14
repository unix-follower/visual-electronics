import { Injectable } from "@angular/core"

import type {
  AnalogCircuitPreset,
  AnalogScenePrimitive,
  RendererStatus,
} from "./analog-electronics.models"

const GPU_BUFFER_USAGE_COPY_DST = 0x08
const GPU_BUFFER_USAGE_VERTEX = 0x20
const DEFAULT_STROKE_WIDTH = 2.6
const LABEL_STROKE_WIDTH = 1.4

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
  readonly format: string
  readonly linePipeline: GpuRenderPipelineLike
  readonly trianglePipeline: GpuRenderPipelineLike
}

interface WebGpuGeometry {
  readonly lineVertices: Float32Array
  readonly triangleVertices: Float32Array
}

const STROKE_COLOR = hexToRgb("#7dd3fc")
const FILL_COLOR = hexToRgb("#d5f3ff")
const LABEL_COLOR = hexToRgb("#9fb4c7")
const RESISTOR_COLOR = hexToRgb("#fbbf24")

@Injectable({ providedIn: "root" })
export class AnalogRendererService {
  private readonly webGpuSessions = new WeakMap<HTMLCanvasElement, WebGpuSession>()

  getRendererStatus(): RendererStatus {
    const hasWebGpu = this.getNavigatorGpu() !== undefined

    return {
      preferred: "webgpu",
      active: hasWebGpu ? "webgpu" : "canvas2d",
      available: hasWebGpu ? ["webgpu", "canvas2d"] : ["canvas2d"],
      summary: hasWebGpu
        ? "WebGPU is available on this device; the preview will prefer native WebGPU primitive rendering and fall back to Canvas 2D if initialization fails."
        : "WebGPU is unavailable here, so the starter build uses the Canvas 2D fallback contract.",
    }
  }

  async renderCircuit(
    canvas: HTMLCanvasElement,
    circuit: AnalogCircuitPreset,
  ): Promise<RendererStatus> {
    const webGpuStatus = await this.tryRenderWithWebGpu(canvas, circuit)

    if (webGpuStatus) {
      return webGpuStatus
    }

    const sourceCanvas = this.buildSourceCanvas(canvas, circuit)
    this.renderWithCanvas(canvas, sourceCanvas)

    return {
      preferred: "webgpu",
      active: "canvas2d",
      available: this.getNavigatorGpu() ? ["webgpu", "canvas2d"] : ["canvas2d"],
      summary: "Canvas 2D fallback is active for this preview.",
    }
  }

  private async tryRenderWithWebGpu(
    canvas: HTMLCanvasElement,
    circuit: AnalogCircuitPreset,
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
            clearValue: { r: 0.035, g: 0.074, b: 0.121, a: 1 },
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
          "WebGPU preview is rendering schematic primitives directly for the current circuit.",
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
      format,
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
    primitives: readonly AnalogScenePrimitive[],
  ): WebGpuGeometry {
    const builder = new PrimitiveGeometryBuilder(canvas.width, canvas.height)

    for (const primitive of primitives) {
      this.appendPrimitiveGeometry(builder, primitive)
    }

    return builder.build()
  }

  private appendPrimitiveGeometry(
    builder: PrimitiveGeometryBuilder,
    primitive: AnalogScenePrimitive,
  ): void {
    switch (primitive.kind) {
      case "wire":
        this.appendWireGeometry(builder, primitive)
        break
      case "node":
        this.appendNodeGeometry(builder, primitive)
        break
      case "source":
        this.appendSourceGeometry(builder, primitive)
        break
      case "resistor":
        this.appendResistorGeometry(builder, primitive)
        break
      case "capacitor":
        this.appendCapacitorGeometry(builder, primitive)
        break
      case "inductor":
        this.appendInductorGeometry(builder, primitive)
        break
      case "ground":
        this.appendGroundGeometry(builder, primitive)
        break
      case "op-amp":
        this.appendOpAmpGeometry(builder, primitive)
        break
      case "label":
        this.appendStandaloneLabelGeometry(builder, primitive)
        break
    }
  }

  private appendWireGeometry(
    builder: PrimitiveGeometryBuilder,
    primitive: AnalogScenePrimitive,
  ): void {
    builder.addStrokeLine(
      primitive.x,
      primitive.y,
      primitive.x2 ?? primitive.x,
      primitive.y2 ?? primitive.y,
      STROKE_COLOR,
      DEFAULT_STROKE_WIDTH,
    )
  }

  private appendNodeGeometry(
    builder: PrimitiveGeometryBuilder,
    primitive: AnalogScenePrimitive,
  ): void {
    builder.addFilledCircle(primitive.x, primitive.y, 5, FILL_COLOR, 12)

    if (primitive.label) {
      builder.addTextLabel(primitive.label, primitive.x + 10, primitive.y - 8, LABEL_COLOR, 0.8)
    }
  }

  private appendSourceGeometry(
    builder: PrimitiveGeometryBuilder,
    primitive: AnalogScenePrimitive,
  ): void {
    builder.addCircleOutline(primitive.x, primitive.y, 18, STROKE_COLOR, 24, DEFAULT_STROKE_WIDTH)
    builder.addStrokeLine(
      primitive.x - 6,
      primitive.y,
      primitive.x + 6,
      primitive.y,
      STROKE_COLOR,
      DEFAULT_STROKE_WIDTH,
    )
    builder.addStrokeLine(
      primitive.x,
      primitive.y - 6,
      primitive.x,
      primitive.y + 6,
      STROKE_COLOR,
      DEFAULT_STROKE_WIDTH,
    )

    if (primitive.label) {
      builder.addTextLabel(primitive.label, primitive.x - 14, primitive.y - 28, FILL_COLOR, 0.9)
    }
  }

  private appendResistorGeometry(
    builder: PrimitiveGeometryBuilder,
    primitive: AnalogScenePrimitive,
  ): void {
    this.appendBoxElementGeometry(builder, primitive, RESISTOR_COLOR)

    if (primitive.label) {
      builder.addTextLabel(primitive.label, primitive.x + 8, primitive.y - 20, FILL_COLOR, 0.8)
    }
  }

  private appendCapacitorGeometry(
    builder: PrimitiveGeometryBuilder,
    primitive: AnalogScenePrimitive,
  ): void {
    builder.addStrokeLine(
      primitive.x,
      primitive.y + 12,
      primitive.x,
      primitive.y + 44,
      STROKE_COLOR,
      DEFAULT_STROKE_WIDTH,
    )
    builder.addStrokeLine(
      primitive.x + 10,
      primitive.y + 12,
      primitive.x + 10,
      primitive.y + 44,
      STROKE_COLOR,
      DEFAULT_STROKE_WIDTH,
    )
    builder.addStrokeLine(
      primitive.x + 5,
      primitive.y,
      primitive.x + 5,
      primitive.y + 12,
      STROKE_COLOR,
      DEFAULT_STROKE_WIDTH,
    )
    builder.addStrokeLine(
      primitive.x + 5,
      primitive.y + 44,
      primitive.x + 5,
      primitive.y2 ?? primitive.y + 70,
      STROKE_COLOR,
      DEFAULT_STROKE_WIDTH,
    )

    if (primitive.label) {
      builder.addTextLabel(primitive.label, primitive.x + 18, primitive.y + 30, FILL_COLOR, 0.8)
    }
  }

  private appendInductorGeometry(
    builder: PrimitiveGeometryBuilder,
    primitive: AnalogScenePrimitive,
  ): void {
    builder.addStrokeLine(
      primitive.x,
      primitive.y,
      primitive.x + 6,
      primitive.y,
      STROKE_COLOR,
      DEFAULT_STROKE_WIDTH,
    )

    for (let index = 0; index < 4; index += 1) {
      builder.addArcOutline(
        primitive.x + 14 + index * 16,
        primitive.y,
        8,
        [Math.PI, 0],
        STROKE_COLOR,
        10,
        DEFAULT_STROKE_WIDTH,
      )
    }

    builder.addStrokeLine(
      primitive.x + 78,
      primitive.y,
      primitive.x2 ?? primitive.x + 80,
      primitive.y,
      STROKE_COLOR,
      DEFAULT_STROKE_WIDTH,
    )

    if (primitive.label) {
      builder.addTextLabel(primitive.label, primitive.x + 12, primitive.y - 16, FILL_COLOR, 0.8)
    }
  }

  private appendGroundGeometry(
    builder: PrimitiveGeometryBuilder,
    primitive: AnalogScenePrimitive,
  ): void {
    builder.addStrokeLine(
      primitive.x,
      primitive.y - 18,
      primitive.x,
      primitive.y - 4,
      STROKE_COLOR,
      DEFAULT_STROKE_WIDTH,
    )
    builder.addStrokeLine(
      primitive.x - 16,
      primitive.y,
      primitive.x + 16,
      primitive.y,
      STROKE_COLOR,
      DEFAULT_STROKE_WIDTH,
    )
    builder.addStrokeLine(
      primitive.x - 10,
      primitive.y + 6,
      primitive.x + 10,
      primitive.y + 6,
      STROKE_COLOR,
      DEFAULT_STROKE_WIDTH,
    )
    builder.addStrokeLine(
      primitive.x - 4,
      primitive.y + 12,
      primitive.x + 4,
      primitive.y + 12,
      STROKE_COLOR,
      DEFAULT_STROKE_WIDTH,
    )
  }

  private appendOpAmpGeometry(
    builder: PrimitiveGeometryBuilder,
    primitive: AnalogScenePrimitive,
  ): void {
    builder.addStrokePolyline(
      [
        [primitive.x - 28, primitive.y - 36],
        [primitive.x - 28, primitive.y + 36],
        [primitive.x + 26, primitive.y],
        [primitive.x - 28, primitive.y - 36],
      ],
      STROKE_COLOR,
      DEFAULT_STROKE_WIDTH,
    )
    builder.addTextLabel("+", primitive.x - 18, primitive.y - 10, LABEL_COLOR, 0.75)
    builder.addTextLabel("-", primitive.x - 18, primitive.y + 18, LABEL_COLOR, 0.75)

    if (primitive.label) {
      builder.addTextLabel(primitive.label, primitive.x - 10, primitive.y - 48, FILL_COLOR, 0.85)
    }
  }

  private appendStandaloneLabelGeometry(
    builder: PrimitiveGeometryBuilder,
    primitive: AnalogScenePrimitive,
  ): void {
    if (primitive.label) {
      builder.addTextLabel(primitive.label, primitive.x, primitive.y, LABEL_COLOR, 0.9)
    }
  }

  private buildSourceCanvas(
    canvas: HTMLCanvasElement,
    circuit: AnalogCircuitPreset,
  ): HTMLCanvasElement {
    const sourceCanvas = document.createElement("canvas")

    sourceCanvas.width = canvas.width
    sourceCanvas.height = canvas.height

    const context = sourceCanvas.getContext("2d")

    if (!context) {
      return sourceCanvas
    }

    context.clearRect(0, 0, sourceCanvas.width, sourceCanvas.height)
    context.fillStyle = "#09131f"
    context.fillRect(0, 0, sourceCanvas.width, sourceCanvas.height)

    for (const primitive of circuit.scene) {
      this.drawPrimitive(context, primitive)
    }

    return sourceCanvas
  }

  private renderWithCanvas(targetCanvas: HTMLCanvasElement, sourceCanvas: HTMLCanvasElement): void {
    const context = targetCanvas.getContext("2d")

    if (!context) {
      return
    }

    context.clearRect(0, 0, targetCanvas.width, targetCanvas.height)
    context.drawImage(sourceCanvas, 0, 0, targetCanvas.width, targetCanvas.height)
  }

  private getNavigatorGpu(): GpuLike | undefined {
    if (typeof navigator === "undefined") {
      return undefined
    }

    return (navigator as NavigatorWithGpu).gpu
  }

  private drawPrimitive(context: CanvasRenderingContext2D, primitive: AnalogScenePrimitive): void {
    context.save()
    context.lineWidth = 3
    context.strokeStyle = "#7dd3fc"
    context.fillStyle = "#d5f3ff"
    context.font = "12px Menlo, Monaco, monospace"

    switch (primitive.kind) {
      case "wire":
        context.beginPath()
        context.moveTo(primitive.x, primitive.y)
        context.lineTo(primitive.x2 ?? primitive.x, primitive.y2 ?? primitive.y)
        context.stroke()
        break
      case "node":
        context.beginPath()
        context.arc(primitive.x, primitive.y, 5, 0, Math.PI * 2)
        context.fill()
        if (primitive.label) {
          context.fillText(primitive.label, primitive.x + 10, primitive.y - 8)
        }
        break
      case "source":
        context.beginPath()
        context.arc(primitive.x, primitive.y, 18, 0, Math.PI * 2)
        context.stroke()
        context.beginPath()
        context.moveTo(primitive.x - 6, primitive.y)
        context.lineTo(primitive.x + 6, primitive.y)
        context.moveTo(primitive.x, primitive.y - 6)
        context.lineTo(primitive.x, primitive.y + 6)
        context.stroke()
        if (primitive.label) {
          context.fillText(primitive.label, primitive.x - 14, primitive.y - 28)
        }
        break
      case "resistor":
        this.drawBoxElement(context, primitive, "#fbbf24")
        break
      case "capacitor":
        context.beginPath()
        context.moveTo(primitive.x, primitive.y + 12)
        context.lineTo(primitive.x, primitive.y + 44)
        context.moveTo(primitive.x + 10, primitive.y + 12)
        context.lineTo(primitive.x + 10, primitive.y + 44)
        context.stroke()
        context.beginPath()
        context.moveTo(primitive.x + 5, primitive.y)
        context.lineTo(primitive.x + 5, primitive.y + 12)
        context.moveTo(primitive.x + 5, primitive.y + 44)
        context.lineTo(primitive.x + 5, primitive.y2 ?? primitive.y + 70)
        context.stroke()
        if (primitive.label) {
          context.fillText(primitive.label, primitive.x + 18, primitive.y + 30)
        }
        break
      case "inductor":
        context.beginPath()
        context.moveTo(primitive.x, primitive.y)
        for (let index = 0; index < 4; index += 1) {
          context.arc(primitive.x + 14 + index * 16, primitive.y, 8, Math.PI, 0)
        }
        context.lineTo(primitive.x2 ?? primitive.x + 80, primitive.y)
        context.stroke()
        if (primitive.label) {
          context.fillText(primitive.label, primitive.x + 12, primitive.y - 16)
        }
        break
      case "ground":
        context.beginPath()
        context.moveTo(primitive.x, primitive.y - 18)
        context.lineTo(primitive.x, primitive.y - 4)
        context.moveTo(primitive.x - 16, primitive.y)
        context.lineTo(primitive.x + 16, primitive.y)
        context.moveTo(primitive.x - 10, primitive.y + 6)
        context.lineTo(primitive.x + 10, primitive.y + 6)
        context.moveTo(primitive.x - 4, primitive.y + 12)
        context.lineTo(primitive.x + 4, primitive.y + 12)
        context.stroke()
        break
      case "op-amp":
        context.beginPath()
        context.moveTo(primitive.x - 28, primitive.y - 36)
        context.lineTo(primitive.x - 28, primitive.y + 36)
        context.lineTo(primitive.x + 26, primitive.y)
        context.closePath()
        context.stroke()
        context.fillText("+", primitive.x - 18, primitive.y - 10)
        context.fillText("-", primitive.x - 18, primitive.y + 18)
        if (primitive.label) {
          context.fillText(primitive.label, primitive.x - 10, primitive.y - 48)
        }
        break
      case "label":
        context.fillStyle = "#9fb4c7"
        if (primitive.label) {
          context.fillText(primitive.label, primitive.x, primitive.y)
        }
        break
    }

    context.restore()
  }

  private drawBoxElement(
    context: CanvasRenderingContext2D,
    primitive: AnalogScenePrimitive,
    color: string,
  ): void {
    const width = Math.max((primitive.x2 ?? primitive.x + 70) - primitive.x, 54)
    context.fillStyle = color
    context.strokeStyle = color
    context.strokeRect(primitive.x, primitive.y - 14, width, 28)
    context.fillStyle = "#d5f3ff"
    if (primitive.label) {
      context.fillText(primitive.label, primitive.x + 8, primitive.y - 20)
    }
  }

  private appendBoxElementGeometry(
    builder: PrimitiveGeometryBuilder,
    primitive: AnalogScenePrimitive,
    color: readonly [number, number, number, number],
  ): void {
    const width = Math.max((primitive.x2 ?? primitive.x + 70) - primitive.x, 54)

    builder.addRectOutline(primitive.x, primitive.y - 14, width, 28, color, DEFAULT_STROKE_WIDTH)
  }
}

class PrimitiveGeometryBuilder {
  private readonly lineVertices: number[] = []
  private readonly triangleVertices: number[] = []

  constructor(
    private readonly width: number,
    private readonly height: number,
  ) {}

  addLine(
    x1: number,
    y1: number,
    x2: number,
    y2: number,
    color: readonly [number, number, number, number],
  ): void {
    this.pushLineVertex(x1, y1, color)
    this.pushLineVertex(x2, y2, color)
  }

  addStrokeLine(
    x1: number,
    y1: number,
    x2: number,
    y2: number,
    color: readonly [number, number, number, number],
    thickness: number,
  ): void {
    this.addLine(x1, y1, x2, y2, color)

    const deltaX = x2 - x1
    const deltaY = y2 - y1
    const length = Math.hypot(deltaX, deltaY)

    if (length === 0) {
      return
    }

    const offsetX = (-deltaY / length) * (thickness / 2)
    const offsetY = (deltaX / length) * (thickness / 2)

    this.pushQuad(
      [x1 - offsetX, y1 - offsetY],
      [x1 + offsetX, y1 + offsetY],
      [x2 + offsetX, y2 + offsetY],
      [x2 - offsetX, y2 - offsetY],
      color,
    )
  }

  addPolyline(
    points: ReadonlyArray<readonly [number, number]>,
    color: readonly [number, number, number, number],
  ): void {
    for (let index = 0; index < points.length - 1; index += 1) {
      const [x1, y1] = points[index]
      const [x2, y2] = points[index + 1]

      this.addLine(x1, y1, x2, y2, color)
    }
  }

  addStrokePolyline(
    points: ReadonlyArray<readonly [number, number]>,
    color: readonly [number, number, number, number],
    thickness: number,
  ): void {
    for (let index = 0; index < points.length - 1; index += 1) {
      const [x1, y1] = points[index]
      const [x2, y2] = points[index + 1]

      this.addStrokeLine(x1, y1, x2, y2, color, thickness)
    }
  }

  addRectOutline(
    x: number,
    y: number,
    width: number,
    height: number,
    color: readonly [number, number, number, number],
    thickness: number,
  ): void {
    this.addStrokePolyline(
      [
        [x, y],
        [x + width, y],
        [x + width, y + height],
        [x, y + height],
        [x, y],
      ],
      color,
      thickness,
    )
  }

  addCircleOutline(
    centerX: number,
    centerY: number,
    radius: number,
    color: readonly [number, number, number, number],
    segments: number,
    thickness: number,
  ): void {
    this.addArcOutline(centerX, centerY, radius, [0, Math.PI * 2], color, segments, thickness)
  }

  addArcOutline(
    centerX: number,
    centerY: number,
    radius: number,
    angleRange: readonly [number, number],
    color: readonly [number, number, number, number],
    segments: number,
    thickness: number,
  ): void {
    const [startAngle, endAngle] = angleRange
    const step = (endAngle - startAngle) / segments
    let previousX = centerX + Math.cos(startAngle) * radius
    let previousY = centerY + Math.sin(startAngle) * radius

    for (let segment = 1; segment <= segments; segment += 1) {
      const angle = startAngle + step * segment
      const x = centerX + Math.cos(angle) * radius
      const y = centerY + Math.sin(angle) * radius

      this.addStrokeLine(previousX, previousY, x, y, color, thickness)
      previousX = x
      previousY = y
    }
  }

  addFilledCircle(
    centerX: number,
    centerY: number,
    radius: number,
    color: readonly [number, number, number, number],
    segments: number,
  ): void {
    for (let segment = 0; segment < segments; segment += 1) {
      const startAngle = (segment / segments) * Math.PI * 2
      const endAngle = ((segment + 1) / segments) * Math.PI * 2

      this.pushTriangleVertex(centerX, centerY, color)
      this.pushTriangleVertex(
        centerX + Math.cos(startAngle) * radius,
        centerY + Math.sin(startAngle) * radius,
        color,
      )
      this.pushTriangleVertex(
        centerX + Math.cos(endAngle) * radius,
        centerY + Math.sin(endAngle) * radius,
        color,
      )
    }
  }

  addTextLabel(
    text: string,
    x: number,
    y: number,
    color: readonly [number, number, number, number],
    scale: number,
  ): void {
    let cursorX = x

    for (const character of text.toUpperCase()) {
      if (character === " ") {
        cursorX += 6 * scale
        continue
      }

      const glyph = GLYPH_SEGMENTS[character] ?? GLYPH_SEGMENTS["?"]

      for (const segment of glyph) {
        this.addStrokeLine(
          cursorX + segment[0] * scale,
          y + segment[1] * scale,
          cursorX + segment[2] * scale,
          y + segment[3] * scale,
          color,
          LABEL_STROKE_WIDTH * scale,
        )
      }

      cursorX += 7 * scale
    }
  }

  build(): WebGpuGeometry {
    return {
      lineVertices: new Float32Array(this.lineVertices),
      triangleVertices: new Float32Array(this.triangleVertices),
    }
  }

  private pushQuad(
    a: readonly [number, number],
    b: readonly [number, number],
    c: readonly [number, number],
    d: readonly [number, number],
    color: readonly [number, number, number, number],
  ): void {
    this.pushTriangleVertex(a[0], a[1], color)
    this.pushTriangleVertex(b[0], b[1], color)
    this.pushTriangleVertex(c[0], c[1], color)
    this.pushTriangleVertex(a[0], a[1], color)
    this.pushTriangleVertex(c[0], c[1], color)
    this.pushTriangleVertex(d[0], d[1], color)
  }

  private pushLineVertex(
    x: number,
    y: number,
    color: readonly [number, number, number, number],
  ): void {
    const [clipX, clipY] = this.toClipSpace(x, y)

    this.lineVertices.push(clipX, clipY, ...color)
  }

  private pushTriangleVertex(
    x: number,
    y: number,
    color: readonly [number, number, number, number],
  ): void {
    const [clipX, clipY] = this.toClipSpace(x, y)

    this.triangleVertices.push(clipX, clipY, ...color)
  }

  private toClipSpace(x: number, y: number): readonly [number, number] {
    const safeWidth = Math.max(this.width, 1)
    const safeHeight = Math.max(this.height, 1)

    return [(x / safeWidth) * 2 - 1, 1 - (y / safeHeight) * 2]
  }
}

function hexToRgb(hex: string): readonly [number, number, number, number] {
  const normalized = hex.replace("#", "")
  const red = Number.parseInt(normalized.slice(0, 2), 16) / 255
  const green = Number.parseInt(normalized.slice(2, 4), 16) / 255
  const blue = Number.parseInt(normalized.slice(4, 6), 16) / 255

  return [red, green, blue, 1]
}

const GLYPH_SEGMENTS: Record<string, readonly (readonly [number, number, number, number])[]> = {
  "?": [
    [0, 0, 4, 0],
    [4, 0, 4, 2],
    [4, 2, 2, 4],
    [2, 4, 2, 5],
    [2, 7, 2, 7.5],
  ],
  "+": [
    [2, 1, 2, 7],
    [0, 4, 4, 4],
  ],
  "-": [[0, 4, 4, 4]],
  ".": [[2, 7, 2, 7.5]],
  "0": [
    [0, 0, 4, 0],
    [4, 0, 4, 7],
    [4, 7, 0, 7],
    [0, 7, 0, 0],
  ],
  "1": [
    [2, 0, 2, 7],
    [1, 1, 2, 0],
    [1, 7, 3, 7],
  ],
  "2": [
    [0, 0, 4, 0],
    [4, 0, 4, 3],
    [4, 3, 0, 3],
    [0, 3, 0, 7],
    [0, 7, 4, 7],
  ],
  "4": [
    [0, 0, 0, 3],
    [0, 3, 4, 3],
    [4, 0, 4, 7],
  ],
  "5": [
    [4, 0, 0, 0],
    [0, 0, 0, 3],
    [0, 3, 4, 3],
    [4, 3, 4, 7],
    [4, 7, 0, 7],
  ],
  A: [
    [0, 7, 2, 0],
    [2, 0, 4, 7],
    [1, 4, 3, 4],
  ],
  C: [
    [4, 0, 0, 0],
    [0, 0, 0, 7],
    [0, 7, 4, 7],
  ],
  E: [
    [4, 0, 0, 0],
    [0, 0, 0, 7],
    [0, 3.5, 3, 3.5],
    [0, 7, 4, 7],
  ],
  F: [
    [0, 0, 0, 7],
    [0, 0, 4, 0],
    [0, 3.5, 3, 3.5],
  ],
  G: [
    [4, 0, 0, 0],
    [0, 0, 0, 7],
    [0, 7, 4, 7],
    [4, 7, 4, 4],
    [4, 4, 2, 4],
  ],
  H: [
    [0, 0, 0, 7],
    [4, 0, 4, 7],
    [0, 3.5, 4, 3.5],
  ],
  I: [
    [0, 0, 4, 0],
    [2, 0, 2, 7],
    [0, 7, 4, 7],
  ],
  K: [
    [0, 0, 0, 7],
    [4, 0, 0, 4],
    [0, 4, 4, 7],
  ],
  L: [
    [0, 0, 0, 7],
    [0, 7, 4, 7],
  ],
  M: [
    [0, 7, 0, 0],
    [0, 0, 2, 3],
    [2, 3, 4, 0],
    [4, 0, 4, 7],
  ],
  N: [
    [0, 7, 0, 0],
    [0, 0, 4, 7],
    [4, 7, 4, 0],
  ],
  O: [
    [0, 0, 4, 0],
    [4, 0, 4, 7],
    [4, 7, 0, 7],
    [0, 7, 0, 0],
  ],
  P: [
    [0, 7, 0, 0],
    [0, 0, 4, 0],
    [4, 0, 4, 3.5],
    [4, 3.5, 0, 3.5],
  ],
  R: [
    [0, 7, 0, 0],
    [0, 0, 4, 0],
    [4, 0, 4, 3.5],
    [4, 3.5, 0, 3.5],
    [0, 3.5, 4, 7],
  ],
  S: [
    [4, 0, 0, 0],
    [0, 0, 0, 3.5],
    [0, 3.5, 4, 3.5],
    [4, 3.5, 4, 7],
    [4, 7, 0, 7],
  ],
  T: [
    [0, 0, 4, 0],
    [2, 0, 2, 7],
  ],
  U: [
    [0, 0, 0, 7],
    [0, 7, 4, 7],
    [4, 7, 4, 0],
  ],
  V: [
    [0, 0, 2, 7],
    [2, 7, 4, 0],
  ],
  W: [
    [0, 0, 1, 7],
    [1, 7, 2, 4],
    [2, 4, 3, 7],
    [3, 7, 4, 0],
  ],
  Y: [
    [0, 0, 2, 3.5],
    [4, 0, 2, 3.5],
    [2, 3.5, 2, 7],
  ],
}
