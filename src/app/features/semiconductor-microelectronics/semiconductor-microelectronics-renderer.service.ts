import { Injectable } from "@angular/core"

import {
  type RendererStatus,
  type SemiconductorMicroelectronicsPreset,
} from "./semiconductor-microelectronics.models"

@Injectable({ providedIn: "root" })
export class SemiconductorMicroelectronicsRendererService {
  getRendererStatus(): RendererStatus {
    const webgpuAvailable = typeof navigator !== "undefined" && "gpu" in navigator
    const active = webgpuAvailable ? "webgpu" : "canvas2d"

    return {
      preferred: "webgpu",
      active,
      available: webgpuAvailable ? ["webgpu", "canvas2d"] : ["canvas2d"],
      summary: webgpuAvailable
        ? "WebGPU preview path available with Canvas 2D fallback for semiconductor diagrams."
        : "Canvas 2D fallback active because WebGPU is unavailable in this environment.",
    }
  }

  renderSemiconductorDiagram(
    canvas: HTMLCanvasElement,
    preset: SemiconductorMicroelectronicsPreset,
  ): void {
    const context = canvas.getContext("2d")
    if (!context) {
      return
    }

    context.clearRect(0, 0, canvas.width, canvas.height)
    context.fillStyle = "#0d1117"
    context.fillRect(0, 0, canvas.width, canvas.height)
    context.fillStyle = "#f7e8c6"
    context.strokeStyle = "#f2b84b"
    context.lineWidth = 2
    context.font = "14px Avenir Next"

    preset.scene.forEach((primitive) => {
      switch (primitive.kind) {
        case "source":
          context.beginPath()
          context.arc(primitive.x + 28, primitive.y + 22, 22, 0, Math.PI * 2)
          context.stroke()
          break
        case "device":
          context.strokeRect(primitive.x, primitive.y, 116, 44)
          context.beginPath()
          context.moveTo(primitive.x + 20, primitive.y + 22)
          context.lineTo(primitive.x + 92, primitive.y + 22)
          context.stroke()
          break
        case "load":
          context.strokeRect(primitive.x, primitive.y, 116, 44)
          context.beginPath()
          for (let index = 0; index < 6; index += 1) {
            const x = primitive.x + 10 + index * 16
            const y = primitive.y + (index % 2 === 0 ? 18 : 28)
            if (index === 0) {
              context.moveTo(x, y)
            } else {
              context.lineTo(x, y)
            }
          }
          context.stroke()
          break
        case "probe":
          context.strokeRect(primitive.x, primitive.y, 116, 44)
          context.beginPath()
          context.moveTo(primitive.x + 58, primitive.y + 8)
          context.lineTo(primitive.x + 58, primitive.y + 36)
          context.stroke()
          break
        case "label":
          break
      }

      if (primitive.label) {
        context.fillText(
          primitive.label,
          primitive.x + 8,
          primitive.y + 24,
          primitive.kind === "label" ? 560 : 156,
        )
      }
    })
  }
}
