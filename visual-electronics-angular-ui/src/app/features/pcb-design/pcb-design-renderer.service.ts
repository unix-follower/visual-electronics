import { Injectable } from "@angular/core"

import { type PcbDesignPreset, type RendererStatus } from "./pcb-design.models"

@Injectable({ providedIn: "root" })
export class PcbDesignRendererService {
  getRendererStatus(): RendererStatus {
    const webgpuAvailable = typeof navigator !== "undefined" && "gpu" in navigator
    const active = webgpuAvailable ? "webgpu" : "canvas2d"

    return {
      preferred: "webgpu",
      active,
      available: webgpuAvailable ? ["webgpu", "canvas2d"] : ["canvas2d"],
      summary: webgpuAvailable
        ? "WebGPU preview path available with Canvas 2D fallback for PCB board-layout diagrams."
        : "Canvas 2D fallback active because WebGPU is unavailable in this environment.",
    }
  }

  renderBoardLayout(canvas: HTMLCanvasElement, preset: PcbDesignPreset): void {
    const context = canvas.getContext("2d")
    if (!context) {
      return
    }

    context.clearRect(0, 0, canvas.width, canvas.height)
    context.fillStyle = "#0d1912"
    context.fillRect(0, 0, canvas.width, canvas.height)
    context.fillStyle = "#173726"
    context.fillRect(24, 34, canvas.width - 48, canvas.height - 68)
    context.strokeStyle = "#85f0b5"
    context.fillStyle = "#f3fff7"
    context.lineWidth = 2
    context.font = "14px Avenir Next"

    preset.scene.forEach((primitive) => {
      switch (primitive.kind) {
        case "board":
          context.strokeRect(primitive.x, primitive.y, 566, 92)
          break
        case "trace":
          context.beginPath()
          context.moveTo(primitive.x - 44, primitive.y + 18)
          context.lineTo(primitive.x + 44, primitive.y + 18)
          context.lineTo(primitive.x + 58, primitive.y + 30)
          context.stroke()
          break
        case "via":
          context.beginPath()
          context.arc(primitive.x + 18, primitive.y + 18, 10, 0, Math.PI * 2)
          context.stroke()
          context.beginPath()
          context.arc(primitive.x + 18, primitive.y + 18, 4, 0, Math.PI * 2)
          context.fill()
          break
        case "component":
          context.strokeRect(primitive.x, primitive.y, 128, 42)
          context.beginPath()
          context.moveTo(primitive.x + 18, primitive.y + 22)
          context.lineTo(primitive.x + 42, primitive.y + 22)
          context.moveTo(primitive.x + 54, primitive.y + 12)
          context.lineTo(primitive.x + 54, primitive.y + 32)
          context.moveTo(primitive.x + 68, primitive.y + 10)
          context.lineTo(primitive.x + 68, primitive.y + 34)
          context.moveTo(primitive.x + 80, primitive.y + 22)
          context.lineTo(primitive.x + 108, primitive.y + 22)
          context.stroke()
          break
        case "zone":
          context.strokeRect(primitive.x, primitive.y, 136, 48)
          context.beginPath()
          context.moveTo(primitive.x + 16, primitive.y + 34)
          context.lineTo(primitive.x + 42, primitive.y + 14)
          context.lineTo(primitive.x + 70, primitive.y + 30)
          context.lineTo(primitive.x + 96, primitive.y + 12)
          context.lineTo(primitive.x + 120, primitive.y + 28)
          context.stroke()
          break
        case "probe":
          context.strokeRect(primitive.x, primitive.y, 128, 42)
          context.beginPath()
          context.moveTo(primitive.x + 22, primitive.y + 22)
          context.lineTo(primitive.x + 104, primitive.y + 22)
          context.moveTo(primitive.x + 64, primitive.y + 10)
          context.lineTo(primitive.x + 64, primitive.y + 34)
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
          primitive.kind === "label" ? 580 : 170,
        )
      }
    })
  }
}
