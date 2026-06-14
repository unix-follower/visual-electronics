import { Injectable } from "@angular/core"

import { type ControlSystemsPreset, type RendererStatus } from "./control-systems.models"

@Injectable({ providedIn: "root" })
export class ControlSystemsRendererService {
  getRendererStatus(): RendererStatus {
    const webgpuAvailable = typeof navigator !== "undefined" && "gpu" in navigator
    const active = webgpuAvailable ? "webgpu" : "canvas2d"

    return {
      preferred: "webgpu",
      active,
      available: webgpuAvailable ? ["webgpu", "canvas2d"] : ["canvas2d"],
      summary: webgpuAvailable
        ? "WebGPU preview path available with Canvas 2D fallback."
        : "Canvas 2D fallback active because WebGPU is unavailable in this environment.",
    }
  }

  renderControlDiagram(canvas: HTMLCanvasElement, preset: ControlSystemsPreset): void {
    const context = canvas.getContext("2d")
    if (!context) {
      return
    }

    context.clearRect(0, 0, canvas.width, canvas.height)
    context.fillStyle = "#081824"
    context.fillRect(0, 0, canvas.width, canvas.height)
    context.strokeStyle = "#8fd3ff"
    context.lineWidth = 2
    context.fillStyle = "#e6f6ff"
    context.font = "14px Avenir Next"

    preset.scene.forEach((primitive) => {
      context.strokeRect(primitive.x, primitive.y, 112, 44)
      if (primitive.label) {
        context.fillText(primitive.label, primitive.x + 8, primitive.y + 24, 140)
      }
    })
  }
}
