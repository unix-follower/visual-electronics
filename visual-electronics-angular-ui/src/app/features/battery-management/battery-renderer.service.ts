import { Injectable } from "@angular/core"

import type {
  BatteryManagementPreset,
  BatteryPrimitiveKind,
  RendererStatus,
} from "./battery-management.models"

interface NavigatorWithGpu extends Navigator {
  gpu?: unknown
}

@Injectable({ providedIn: "root" })
export class BatteryRendererService {
  getRendererStatus(): RendererStatus {
    const hasWebGpu = this.getNavigatorGpu() !== undefined

    return {
      preferred: "webgpu",
      active: hasWebGpu ? "webgpu" : "canvas2d",
      available: hasWebGpu ? ["webgpu", "canvas2d"] : ["canvas2d"],
      summary: hasWebGpu
        ? "WebGPU is available on this device; the battery-management preview can promote native rendering later while preserving a Canvas 2D fallback today."
        : "WebGPU is unavailable here, so the battery-management preview is using the Canvas 2D fallback contract.",
    }
  }

  async renderCircuit(
    canvas: HTMLCanvasElement,
    circuit: BatteryManagementPreset,
  ): Promise<RendererStatus> {
    const context = canvas.getContext("2d")
    if (!context) {
      return this.getRendererStatus()
    }

    context.clearRect(0, 0, canvas.width, canvas.height)
    context.fillStyle = "#081217"
    context.fillRect(0, 0, canvas.width, canvas.height)
    context.font = "12px Avenir Next"
    context.textBaseline = "middle"

    circuit.scene.forEach((primitive) => {
      const size = getPrimitiveSize(primitive.kind)
      const x = primitive.x - size.width / 2
      const y = primitive.y - size.height / 2

      context.fillStyle = fillColorForKind(primitive.kind)
      context.strokeStyle = strokeColorForKind(primitive.kind)
      context.lineWidth = 2
      context.beginPath()
      context.roundRect(x, y, size.width, size.height, primitive.kind === "label" ? 10 : 16)
      context.fill()
      context.stroke()

      if (primitive.label) {
        context.fillStyle = "#d9f6ff"
        context.fillText(primitive.label, x + 10, y + size.height / 2, size.width - 16)
      }
    })

    return {
      preferred: "webgpu",
      active: "canvas2d",
      available: this.getNavigatorGpu() ? ["webgpu", "canvas2d"] : ["canvas2d"],
      summary: "Canvas 2D fallback is active for the current battery-management preview.",
    }
  }

  private getNavigatorGpu(): NavigatorWithGpu["gpu"] {
    return typeof navigator === "undefined" ? undefined : (navigator as NavigatorWithGpu).gpu
  }
}

function getPrimitiveSize(kind: BatteryPrimitiveKind): { width: number; height: number } {
  switch (kind) {
    case "label":
      return { width: 388, height: 34 }
    case "pack":
      return { width: 108, height: 42 }
    case "controller":
      return { width: 112, height: 38 }
    case "sensor":
      return { width: 104, height: 34 }
    case "balancer":
      return { width: 114, height: 40 }
    case "switch":
      return { width: 110, height: 38 }
    case "thermal":
      return { width: 118, height: 38 }
  }
}

function fillColorForKind(kind: BatteryPrimitiveKind): string {
  switch (kind) {
    case "pack":
      return "#113246"
    case "controller":
      return "#274b59"
    case "sensor":
      return "#2f4952"
    case "balancer":
      return "#4a4122"
    case "switch":
      return "#4a2f2a"
    case "thermal":
      return "#4a3a2a"
    case "label":
      return "#0f1b22"
  }
}

function strokeColorForKind(kind: BatteryPrimitiveKind): string {
  switch (kind) {
    case "pack":
      return "#82d8ff"
    case "controller":
      return "#8ce7c3"
    case "sensor":
      return "#9ee6ff"
    case "balancer":
      return "#f7c66f"
    case "switch":
      return "#f48a77"
    case "thermal":
      return "#ffb16c"
    case "label":
      return "#bfdcff"
  }
}
