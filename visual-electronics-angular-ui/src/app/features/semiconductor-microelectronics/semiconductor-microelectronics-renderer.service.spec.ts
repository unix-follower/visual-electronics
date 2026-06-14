import { describe, expect, it } from "vitest"

import { SemiconductorMicroelectronicsRendererService } from "./semiconductor-microelectronics-renderer.service"

describe("SemiconductorMicroelectronicsRendererService", () => {
  it("reports a stable renderer status contract", () => {
    const service = new SemiconductorMicroelectronicsRendererService()
    const status = service.getRendererStatus()

    expect(status.preferred).toBe("webgpu")
    expect(status.available.length).toBeGreaterThan(0)
    expect(status.active).toBe(status.available[0])
    expect(status.summary.length).toBeGreaterThan(0)
  })
})
