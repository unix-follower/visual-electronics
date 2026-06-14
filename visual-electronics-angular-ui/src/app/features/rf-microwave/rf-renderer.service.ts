import { Injectable } from "@angular/core"

import type { RendererStatus, RfCircuitPreset, RfScenePrimitive } from "./rf-microwave.models"

const GPU_BUFFER_USAGE_COPY_DST = 0x08
const GPU_BUFFER_USAGE_VERTEX = 0x20
const DEFAULT_STROKE_WIDTH = 2.6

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

const STROKE_COLOR = hexToRgb("#7dd3fc")
const FILL_COLOR = hexToRgb("#d6f5ff")
const MATCH_COLOR = hexToRgb("#f4b942")
const GAIN_COLOR = hexToRgb("#34d399")
const RADIATION_COLOR = hexToRgb("#fb7185")
const LABEL_COLOR = "#d7edf8"

@Injectable({ providedIn: "root" })
export class RfRendererService {
  private readonly webGpuSessions = new WeakMap<HTMLCanvasElement, WebGpuSession>()

  getRendererStatus(): RendererStatus {
    const hasWebGpu = this.getNavigatorGpu() !== undefined

    return {
      preferred: "webgpu",
      active: hasWebGpu ? "webgpu" : "canvas2d",
      available: hasWebGpu ? ["webgpu", "canvas2d"] : ["canvas2d"],
      summary: hasWebGpu
        ? "WebGPU is available; the RF preview will render schematic primitives natively and fall back to Canvas 2D if initialization fails."
        : "WebGPU is unavailable here, so the RF workbench preview currently uses the Canvas 2D fallback path.",
    }
  }

  async renderCircuit(
    canvas: HTMLCanvasElement,
    circuit: RfCircuitPreset,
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
      summary: "Canvas 2D fallback is active for the current RF preset preview.",
    }
  }

  private async tryRenderWithWebGpu(
    canvas: HTMLCanvasElement,
    circuit: RfCircuitPreset,
  ): Promise<RendererStatus | null> {
    const gpu = this.getNavigatorGpu()

    if (!gpu) {
      return null
    }

    try {
      const session = await this.getOrCreateWebGpuSession(canvas, gpu)
      const geometry = this.buildWebGpuGeometry(canvas, circuit.scene, circuit.analysisFocus)
      const encoder = session.device.createCommandEncoder()
      const pass = encoder.beginRenderPass({
        colorAttachments: [
          {
            view: session.context.getCurrentTexture().createView(),
            clearValue: { r: 0.03, g: 0.07, b: 0.11, a: 1 },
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
        summary: "WebGPU preview is rendering RF schematic primitives for the selected preset.",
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
        { shaderLocation: 0, offset: 0, format: "float32x2" },
        { shaderLocation: 1, offset: 8, format: "float32x4" },
      ],
    }

    const linePipeline = device.createRenderPipeline({
      layout: "auto",
      vertex: { module: shaderModule, entryPoint: "vs_main", buffers: [vertexBufferLayout] },
      fragment: { module: shaderModule, entryPoint: "fs_main", targets: [{ format }] },
      primitive: { topology: "line-list" },
    })

    const trianglePipeline = device.createRenderPipeline({
      layout: "auto",
      vertex: { module: shaderModule, entryPoint: "vs_main", buffers: [vertexBufferLayout] },
      fragment: { module: shaderModule, entryPoint: "fs_main", targets: [{ format }] },
      primitive: { topology: "triangle-list" },
    })

    context.configure({ device, format, alphaMode: "opaque" })

    const session: WebGpuSession = { context, device, linePipeline, trianglePipeline }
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
    primitives: readonly RfScenePrimitive[],
    analysisFocus: RfCircuitPreset["analysisFocus"],
  ): WebGpuGeometry {
    const builder = new PrimitiveGeometryBuilder(canvas.width, canvas.height)
    const accentColor = getAccentColor(analysisFocus)

    for (const primitive of primitives) {
      this.appendPrimitiveGeometry(builder, primitive, accentColor)
    }

    return builder.build()
  }

  private appendPrimitiveGeometry(
    builder: PrimitiveGeometryBuilder,
    primitive: RfScenePrimitive,
    accentColor: readonly [number, number, number, number],
  ): void {
    switch (primitive.kind) {
      case "port":
        builder.addCircleOutline(primitive.x, primitive.y, 16, STROKE_COLOR, DEFAULT_STROKE_WIDTH)
        builder.addFilledCircle(primitive.x, primitive.y, 3.5, FILL_COLOR, 10)
        break
      case "block":
        builder.addFilledRect(primitive.x, primitive.y, 78, 44, accentColor)
        builder.addRectOutline(primitive.x, primitive.y, 78, 44, STROKE_COLOR, DEFAULT_STROKE_WIDTH)
        break
      case "transmission-line":
        builder.addStrokeLine(
          primitive.x,
          primitive.y,
          primitive.x2 ?? primitive.x + 160,
          primitive.y2 ?? primitive.y,
          STROKE_COLOR,
          DEFAULT_STROKE_WIDTH,
        )
        builder.addStrokeLine(
          primitive.x,
          primitive.y + 10,
          primitive.x2 ?? primitive.x + 160,
          (primitive.y2 ?? primitive.y) + 10,
          STROKE_COLOR,
          DEFAULT_STROKE_WIDTH,
        )
        break
      case "antenna":
        builder.addStrokeLine(
          primitive.x,
          primitive.y,
          primitive.x,
          primitive.y + 42,
          STROKE_COLOR,
          DEFAULT_STROKE_WIDTH,
        )
        builder.addStrokeLine(
          primitive.x,
          primitive.y,
          primitive.x - 24,
          primitive.y - 24,
          STROKE_COLOR,
          DEFAULT_STROKE_WIDTH,
        )
        builder.addStrokeLine(
          primitive.x,
          primitive.y,
          primitive.x + 24,
          primitive.y - 24,
          STROKE_COLOR,
          DEFAULT_STROKE_WIDTH,
        )
        break
      case "label":
        builder.addStrokeLine(
          primitive.x,
          primitive.y,
          primitive.x + 28,
          primitive.y,
          accentColor,
          1.4,
        )
        break
    }
  }

  private renderWithCanvas(canvas: HTMLCanvasElement, circuit: RfCircuitPreset): void {
    const context = canvas.getContext("2d")

    if (!context) {
      return
    }

    const accentColor = getCssAccent(circuit.analysisFocus)
    context.clearRect(0, 0, canvas.width, canvas.height)
    context.fillStyle = "#09131f"
    context.fillRect(0, 0, canvas.width, canvas.height)
    context.strokeStyle = "#7dd3fc"
    context.fillStyle = "#d6f5ff"
    context.font = "12px Menlo, Monaco, monospace"
    context.lineWidth = DEFAULT_STROKE_WIDTH

    for (const primitive of circuit.scene) {
      this.drawPrimitive(context, primitive, accentColor)
    }

    context.fillStyle = "#b8d8e6"
    context.fillText(circuit.title, 20, canvas.height - 18)
  }

  private drawPrimitive(
    context: CanvasRenderingContext2D,
    primitive: RfScenePrimitive,
    accentColor: string,
  ): void {
    context.save()

    switch (primitive.kind) {
      case "port":
        context.beginPath()
        context.arc(primitive.x, primitive.y, 16, 0, Math.PI * 2)
        context.stroke()
        context.beginPath()
        context.arc(primitive.x, primitive.y, 3.5, 0, Math.PI * 2)
        context.fill()
        break
      case "block":
        context.fillStyle = accentColor
        context.fillRect(primitive.x, primitive.y, 78, 44)
        context.strokeRect(primitive.x, primitive.y, 78, 44)
        break
      case "transmission-line":
        context.beginPath()
        context.moveTo(primitive.x, primitive.y)
        context.lineTo(primitive.x2 ?? primitive.x + 160, primitive.y2 ?? primitive.y)
        context.moveTo(primitive.x, primitive.y + 10)
        context.lineTo(primitive.x2 ?? primitive.x + 160, (primitive.y2 ?? primitive.y) + 10)
        context.stroke()
        break
      case "antenna":
        context.beginPath()
        context.moveTo(primitive.x, primitive.y)
        context.lineTo(primitive.x, primitive.y + 42)
        context.moveTo(primitive.x, primitive.y)
        context.lineTo(primitive.x - 24, primitive.y - 24)
        context.moveTo(primitive.x, primitive.y)
        context.lineTo(primitive.x + 24, primitive.y - 24)
        context.stroke()
        break
      case "label":
        context.strokeStyle = accentColor
        context.lineWidth = 1.4
        context.beginPath()
        context.moveTo(primitive.x, primitive.y)
        context.lineTo(primitive.x + 28, primitive.y)
        context.stroke()
        context.strokeStyle = "#7dd3fc"
        context.lineWidth = DEFAULT_STROKE_WIDTH
        break
    }

    if (primitive.label) {
      context.fillStyle = LABEL_COLOR
      context.fillText(
        primitive.label,
        primitive.x + 8,
        primitive.kind === "label" ? primitive.y - 8 : primitive.y - 18,
      )
    }

    context.restore()
  }

  private getNavigatorGpu(): GpuLike | undefined {
    if (typeof navigator === "undefined") {
      return undefined
    }

    return (navigator as NavigatorWithGpu).gpu
  }
}

class PrimitiveGeometryBuilder {
  private readonly lineVertices: number[] = []
  private readonly triangleVertices: number[] = []

  constructor(
    private readonly width: number,
    private readonly height: number,
  ) {}

  addStrokeLine(
    x1: number,
    y1: number,
    x2: number,
    y2: number,
    color: readonly [number, number, number, number],
    strokeWidth: number,
  ): void {
    const dx = x2 - x1
    const dy = y2 - y1
    const length = Math.hypot(dx, dy) || 1
    const offsetX = (-dy / length) * (strokeWidth / 2)
    const offsetY = (dx / length) * (strokeWidth / 2)

    this.addTriangle(
      [x1 - offsetX, y1 - offsetY],
      [x1 + offsetX, y1 + offsetY],
      [x2 + offsetX, y2 + offsetY],
      color,
    )
    this.addTriangle(
      [x1 - offsetX, y1 - offsetY],
      [x2 + offsetX, y2 + offsetY],
      [x2 - offsetX, y2 - offsetY],
      color,
    )
  }

  addRectOutline(
    x: number,
    y: number,
    width: number,
    height: number,
    color: readonly [number, number, number, number],
    strokeWidth: number,
  ): void {
    this.addStrokeLine(x, y, x + width, y, color, strokeWidth)
    this.addStrokeLine(x + width, y, x + width, y + height, color, strokeWidth)
    this.addStrokeLine(x + width, y + height, x, y + height, color, strokeWidth)
    this.addStrokeLine(x, y + height, x, y, color, strokeWidth)
  }

  addFilledRect(
    x: number,
    y: number,
    width: number,
    height: number,
    color: readonly [number, number, number, number],
  ): void {
    this.addTriangle([x, y], [x + width, y], [x + width, y + height], color)
    this.addTriangle([x, y], [x + width, y + height], [x, y + height], color)
  }

  addCircleOutline(
    cx: number,
    cy: number,
    radius: number,
    color: readonly [number, number, number, number],
    strokeWidth: number,
  ): void {
    const segments = 28
    for (let index = 0; index < segments; index += 1) {
      const startAngle = (Math.PI * 2 * index) / segments
      const endAngle = (Math.PI * 2 * (index + 1)) / segments
      this.addStrokeLine(
        cx + Math.cos(startAngle) * radius,
        cy + Math.sin(startAngle) * radius,
        cx + Math.cos(endAngle) * radius,
        cy + Math.sin(endAngle) * radius,
        color,
        strokeWidth,
      )
    }
  }

  addFilledCircle(
    cx: number,
    cy: number,
    radius: number,
    color: readonly [number, number, number, number],
    segments: number,
  ): void {
    for (let index = 0; index < segments; index += 1) {
      const startAngle = (Math.PI * 2 * index) / segments
      const endAngle = (Math.PI * 2 * (index + 1)) / segments
      this.addTriangle(
        [cx, cy],
        [cx + Math.cos(startAngle) * radius, cy + Math.sin(startAngle) * radius],
        [cx + Math.cos(endAngle) * radius, cy + Math.sin(endAngle) * radius],
        color,
      )
    }
  }

  build(): WebGpuGeometry {
    return {
      lineVertices: new Float32Array(this.lineVertices),
      triangleVertices: new Float32Array(this.triangleVertices),
    }
  }

  private addTriangle(
    [aX, aY]: readonly [number, number],
    [bX, bY]: readonly [number, number],
    [cX, cY]: readonly [number, number],
    color: readonly [number, number, number, number],
  ): void {
    this.pushVertex(this.triangleVertices, aX, aY, color)
    this.pushVertex(this.triangleVertices, bX, bY, color)
    this.pushVertex(this.triangleVertices, cX, cY, color)
  }

  private pushVertex(
    target: number[],
    x: number,
    y: number,
    color: readonly [number, number, number, number],
  ): void {
    target.push(
      toClipSpace(x, this.width),
      toClipSpace(y, this.height, true),
      color[0],
      color[1],
      color[2],
      color[3],
    )
  }
}

function getAccentColor(
  analysisFocus: RfCircuitPreset["analysisFocus"],
): readonly [number, number, number, number] {
  switch (analysisFocus) {
    case "matching":
    case "filtering":
    case "conversion":
      return MATCH_COLOR
    case "gain":
    case "modulation":
      return GAIN_COLOR
    case "radiation":
      return RADIATION_COLOR
    case "propagation":
      return STROKE_COLOR
  }
}

function getCssAccent(analysisFocus: RfCircuitPreset["analysisFocus"]): string {
  switch (analysisFocus) {
    case "matching":
    case "filtering":
    case "conversion":
      return "rgba(244, 185, 66, 0.24)"
    case "gain":
    case "modulation":
      return "rgba(52, 211, 153, 0.22)"
    case "radiation":
      return "rgba(251, 113, 133, 0.2)"
    case "propagation":
      return "rgba(125, 211, 252, 0.18)"
  }
}

function toClipSpace(value: number, extent: number, invert = false): number {
  const normalized = (value / extent) * 2 - 1
  return invert ? -normalized : normalized
}

function hexToRgb(hex: string): readonly [number, number, number, number] {
  const sanitizedHex = hex.replace("#", "")
  const red = Number.parseInt(sanitizedHex.slice(0, 2), 16) / 255
  const green = Number.parseInt(sanitizedHex.slice(2, 4), 16) / 255
  const blue = Number.parseInt(sanitizedHex.slice(4, 6), 16) / 255

  return [red, green, blue, 1]
}
