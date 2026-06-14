import { Injectable } from "@angular/core"

import {
  type OptoelectronicsPhotonicsPreset,
  type RendererStatus,
} from "./optoelectronics-photonics.models"

@Injectable({ providedIn: "root" })
export class OptoelectronicsPhotonicsRendererService {
  getRendererStatus(): RendererStatus {
    const webgpuAvailable = typeof navigator !== "undefined" && "gpu" in navigator
    const active = webgpuAvailable ? "webgpu" : "canvas2d"

    return {
      preferred: "webgpu",
      active,
      available: webgpuAvailable ? ["webgpu", "canvas2d"] : ["canvas2d"],
      summary: webgpuAvailable
        ? "WebGPU preview path available with Canvas 2D fallback for optoelectronic diagrams."
        : "Canvas 2D fallback active because WebGPU is unavailable in this environment.",
    }
  }

  renderOptoelectronicsDiagram(
    canvas: HTMLCanvasElement,
    preset: OptoelectronicsPhotonicsPreset,
  ): void {
    const context = canvas.getContext("2d")
    if (!context) {
      return
    }

    context.clearRect(0, 0, canvas.width, canvas.height)
    context.fillStyle = "#081319"
    context.fillRect(0, 0, canvas.width, canvas.height)
    context.strokeStyle = "#78e7f2"
    context.fillStyle = "#ecfbff"
    context.lineWidth = 2
    context.font = "14px Avenir Next"

    preset.scene.forEach((primitive) => {
      switch (primitive.kind) {
        case "source":
          context.beginPath()
          context.arc(primitive.x + 28, primitive.y + 22, 20, 0, Math.PI * 2)
          context.stroke()
          break
        case "driver":
          context.strokeRect(primitive.x, primitive.y, 122, 44)
          context.beginPath()
          context.moveTo(primitive.x + 18, primitive.y + 28)
          context.lineTo(primitive.x + 94, primitive.y + 28)
          context.lineTo(primitive.x + 82, primitive.y + 16)
          context.moveTo(primitive.x + 94, primitive.y + 28)
          context.lineTo(primitive.x + 82, primitive.y + 40)
          context.stroke()
          break
        case "emitter":
          context.strokeRect(primitive.x, primitive.y, 122, 44)
          context.beginPath()
          context.moveTo(primitive.x + 18, primitive.y + 30)
          context.lineTo(primitive.x + 70, primitive.y + 30)
          context.lineTo(primitive.x + 54, primitive.y + 16)
          context.moveTo(primitive.x + 70, primitive.y + 30)
          context.lineTo(primitive.x + 54, primitive.y + 44)
          context.moveTo(primitive.x + 80, primitive.y + 18)
          context.lineTo(primitive.x + 100, primitive.y + 10)
          context.moveTo(primitive.x + 84, primitive.y + 30)
          context.lineTo(primitive.x + 106, primitive.y + 22)
          context.stroke()
          break
        case "sensor":
          context.strokeRect(primitive.x, primitive.y, 122, 44)
          context.beginPath()
          context.moveTo(primitive.x + 20, primitive.y + 14)
          context.lineTo(primitive.x + 46, primitive.y + 24)
          context.lineTo(primitive.x + 20, primitive.y + 34)
          context.moveTo(primitive.x + 60, primitive.y + 16)
          context.lineTo(primitive.x + 60, primitive.y + 34)
          context.moveTo(primitive.x + 74, primitive.y + 18)
          context.lineTo(primitive.x + 100, primitive.y + 8)
          context.moveTo(primitive.x + 74, primitive.y + 30)
          context.lineTo(primitive.x + 100, primitive.y + 20)
          context.stroke()
          break
        case "link":
          context.strokeRect(primitive.x, primitive.y, 122, 44)
          context.beginPath()
          for (let index = 0; index < 6; index += 1) {
            const x = primitive.x + 14 + index * 18
            const y = primitive.y + (index % 2 === 0 ? 16 : 30)
            if (index === 0) {
              context.moveTo(x, y)
            } else {
              context.lineTo(x, y)
            }
          }
          context.stroke()
          break
        case "probe":
          context.strokeRect(primitive.x, primitive.y, 122, 44)
          context.beginPath()
          context.moveTo(primitive.x + 24, primitive.y + 22)
          context.lineTo(primitive.x + 98, primitive.y + 22)
          context.moveTo(primitive.x + 62, primitive.y + 10)
          context.lineTo(primitive.x + 62, primitive.y + 34)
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
          primitive.kind === "label" ? 580 : 164,
        )
      }
    })
  }
}
