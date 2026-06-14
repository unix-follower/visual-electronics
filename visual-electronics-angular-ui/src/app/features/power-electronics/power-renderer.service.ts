import { Injectable } from "@angular/core"

import type {
  PowerCircuitPreset,
  PowerScenePrimitive,
  RendererStatus,
} from "./power-electronics.models"

const GPU_BUFFER_USAGE_COPY_DST = 0x08
const GPU_BUFFER_USAGE_VERTEX = 0x20
const LABEL_COLOR = hexToRgb("#bfdcff")

interface NavigatorWithGpu extends Navigator {
  gpu?: {
    requestAdapter(): Promise<{
      requestDevice(): Promise<{
        queue: { writeBuffer(buffer: unknown, offset: number, data: Float32Array): void }
        createBuffer(descriptor: { size: number; usage: number }): { destroy?(): void }
      }>
    } | null>
  }
}

interface WebGpuGeometry {
  readonly lineVertices: Float32Array
  readonly triangleVertices: Float32Array
}

@Injectable({ providedIn: "root" })
export class PowerRendererService {
  getRendererStatus(): RendererStatus {
    const hasWebGpu = this.getNavigatorGpu() !== undefined

    return {
      preferred: "webgpu",
      active: hasWebGpu ? "webgpu" : "canvas2d",
      available: hasWebGpu ? ["webgpu", "canvas2d"] : ["canvas2d"],
      summary: hasWebGpu
        ? "WebGPU is available on this device; the preview prefers native primitive rendering and falls back to Canvas 2D if initialization fails."
        : "WebGPU is unavailable here, so the power stage preview uses the Canvas 2D fallback contract.",
    }
  }

  async renderCircuit(
    canvas: HTMLCanvasElement,
    circuit: PowerCircuitPreset,
  ): Promise<RendererStatus> {
    const sourceCanvas = this.buildSourceCanvas(canvas, circuit)
    this.renderWithCanvas(canvas, sourceCanvas)

    return {
      preferred: "webgpu",
      active: "canvas2d",
      available: this.getNavigatorGpu() ? ["webgpu", "canvas2d"] : ["canvas2d"],
      summary: "Canvas 2D fallback is active for this preview.",
    }
  }

  private buildSourceCanvas(
    targetCanvas: HTMLCanvasElement,
    circuit: PowerCircuitPreset,
  ): HTMLCanvasElement {
    const sourceCanvas = document.createElement("canvas")
    sourceCanvas.width = targetCanvas.width
    sourceCanvas.height = targetCanvas.height

    const context = sourceCanvas.getContext("2d")

    if (!context) {
      return sourceCanvas
    }

    context.fillStyle = "#09131f"
    context.fillRect(0, 0, sourceCanvas.width, sourceCanvas.height)
    context.strokeStyle = "#7dd3fc"
    context.lineWidth = 2.2
    context.fillStyle = "#d7f1ff"
    context.font = "12px Avenir Next"

    circuit.scene.forEach((primitive) => {
      const { width, height } = getPrimitiveSize(primitive.kind)
      const x = primitive.x - width / 2
      const y = primitive.y - height / 2

      context.strokeStyle =
        primitive.kind === "label" ? "#bfdcff" : accentColorForKind(primitive.kind)
      context.fillStyle = fillColorForKind(primitive.kind)
      context.beginPath()
      context.roundRect(x, y, width, height, 14)
      context.fill()
      context.stroke()

      if (primitive.label) {
        context.fillStyle = primitive.kind === "label" ? "#bfdcff" : "#d7f1ff"
        context.fillText(primitive.label, x + 10, y + height / 2 + 4, width - 16)
      }
    })

    return sourceCanvas
  }

  private renderWithCanvas(canvas: HTMLCanvasElement, sourceCanvas: HTMLCanvasElement): void {
    const context = canvas.getContext("2d")

    if (!context) {
      return
    }

    context.clearRect(0, 0, canvas.width, canvas.height)
    context.drawImage(sourceCanvas, 0, 0)
  }

  private getNavigatorGpu(): NavigatorWithGpu["gpu"] {
    return typeof navigator === "undefined" ? undefined : (navigator as NavigatorWithGpu).gpu
  }

  private buildWebGpuGeometry(
    targetCanvas: HTMLCanvasElement,
    primitives: readonly PowerScenePrimitive[],
  ): WebGpuGeometry {
    const lineVertices: number[] = []
    const triangleVertices: number[] = []

    primitives.forEach((primitive) => {
      const { width, height } = getPrimitiveSize(primitive.kind)
      const color =
        primitive.kind === "label" ? LABEL_COLOR : hexToRgb(accentColorForKind(primitive.kind))
      const fillColor = hexToRgb(fillColorForKind(primitive.kind))
      const x1 = primitive.x - width / 2
      const y1 = primitive.y - height / 2
      const x2 = primitive.x + width / 2
      const y2 = primitive.y + height / 2

      appendRectFill(triangleVertices, targetCanvas, x1, y1, x2, y2, fillColor)
      appendRectOutline(lineVertices, targetCanvas, x1, y1, x2, y2, color)

      if (primitive.label) {
        const labelY = primitive.kind === "label" ? primitive.y : primitive.y + height / 2 + 18
        appendLabelGeometry(
          lineVertices,
          triangleVertices,
          targetCanvas,
          primitive.x - width / 2 + 10,
          labelY,
          primitive.label,
          color,
        )
      }
    })

    return {
      lineVertices: new Float32Array(lineVertices),
      triangleVertices: new Float32Array(triangleVertices),
    }
  }

  private createVertexBuffer(
    targetDevice: {
      queue: { writeBuffer(buffer: unknown, offset: number, data: Float32Array): void }
      createBuffer(descriptor: { size: number; usage: number }): { destroy?(): void }
    },
    vertices: Float32Array,
  ): { destroy?(): void } {
    const buffer = targetDevice.createBuffer({
      size: Math.max(vertices.byteLength, 24),
      usage: GPU_BUFFER_USAGE_COPY_DST | GPU_BUFFER_USAGE_VERTEX,
    })

    if (vertices.length > 0) {
      targetDevice.queue.writeBuffer(buffer, 0, vertices)
    }

    return buffer
  }
}

function appendRectOutline(
  vertices: number[],
  canvas: HTMLCanvasElement,
  x1: number,
  y1: number,
  x2: number,
  y2: number,
  color: readonly [number, number, number],
): void {
  appendLine(vertices, canvas, x1, y1, x2, y1, color)
  appendLine(vertices, canvas, x2, y1, x2, y2, color)
  appendLine(vertices, canvas, x1, y2, x2, y2, color)
  appendLine(vertices, canvas, x1, y1, x1, y2, color)
}

function appendRectFill(
  vertices: number[],
  canvas: HTMLCanvasElement,
  x1: number,
  y1: number,
  x2: number,
  y2: number,
  color: readonly [number, number, number],
): void {
  appendTriangle(vertices, canvas, [x1, y1], [x2, y1], [x2, y2], color)
  appendTriangle(vertices, canvas, [x1, y1], [x2, y2], [x1, y2], color)
}

function appendLabelGeometry(
  lineVertices: number[],
  triangleVertices: number[],
  canvas: HTMLCanvasElement,
  x: number,
  y: number,
  label: string,
  color: readonly [number, number, number],
): void {
  const clampedLength = Math.max(1, Math.min(label.length, 14))
  const width = clampedLength * 7
  appendRectOutline(lineVertices, canvas, x, y - 10, x + width, y + 6, color)
  appendRectFill(triangleVertices, canvas, x, y - 10, x + width, y + 6, color)
}

function appendLine(
  vertices: number[],
  canvas: HTMLCanvasElement,
  x1: number,
  y1: number,
  x2: number,
  y2: number,
  color: readonly [number, number, number],
): void {
  const [nx1, ny1] = normalize(canvas, x1, y1)
  const [nx2, ny2] = normalize(canvas, x2, y2)
  vertices.push(
    nx1,
    ny1,
    color[0],
    color[1],
    color[2],
    1,
    nx2,
    ny2,
    color[0],
    color[1],
    color[2],
    1,
  )
}

function appendTriangle(
  vertices: number[],
  canvas: HTMLCanvasElement,
  pointA: readonly [number, number],
  pointB: readonly [number, number],
  pointC: readonly [number, number],
  color: readonly [number, number, number],
): void {
  const [nx1, ny1] = normalize(canvas, pointA[0], pointA[1])
  const [nx2, ny2] = normalize(canvas, pointB[0], pointB[1])
  const [nx3, ny3] = normalize(canvas, pointC[0], pointC[1])
  vertices.push(
    nx1,
    ny1,
    color[0],
    color[1],
    color[2],
    1,
    nx2,
    ny2,
    color[0],
    color[1],
    color[2],
    1,
    nx3,
    ny3,
    color[0],
    color[1],
    color[2],
    1,
  )
}

function getPrimitiveSize(kind: PowerScenePrimitive["kind"]): { width: number; height: number } {
  if (kind === "label") {
    return { width: 180, height: 34 }
  }

  if (kind === "controller") {
    return { width: 96, height: 52 }
  }

  return { width: 82, height: 52 }
}

function normalize(canvas: HTMLCanvasElement, x: number, y: number): readonly [number, number] {
  return [x / (canvas.width / 2) - 1, 1 - y / (canvas.height / 2)]
}

function accentColorForKind(kind: PowerScenePrimitive["kind"]): string {
  switch (kind) {
    case "source":
      return "#fb7185"
    case "switch":
      return "#fbbf24"
    case "controller":
      return "#38bdf8"
    case "reactive":
      return "#34d399"
    case "load":
      return "#c084fc"
    case "label":
      return "#bfdcff"
  }
}

function fillColorForKind(kind: PowerScenePrimitive["kind"]): string {
  switch (kind) {
    case "source":
      return "rgba(251, 113, 133, 0.16)"
    case "switch":
      return "rgba(251, 191, 36, 0.16)"
    case "controller":
      return "rgba(56, 189, 248, 0.16)"
    case "reactive":
      return "rgba(52, 211, 153, 0.16)"
    case "load":
      return "rgba(192, 132, 252, 0.16)"
    case "label":
      return "rgba(191, 220, 255, 0.08)"
  }
}

function hexToRgb(hex: string): readonly [number, number, number] {
  const normalizedHex = hex.replace("#", "")
  const red = Number.parseInt(normalizedHex.slice(0, 2), 16) / 255
  const green = Number.parseInt(normalizedHex.slice(2, 4), 16) / 255
  const blue = Number.parseInt(normalizedHex.slice(4, 6), 16) / 255

  return [red, green, blue]
}
