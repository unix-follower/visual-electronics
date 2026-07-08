import { describe, expect, it } from "vitest"

import { ControlSystemsRendererService } from "./control-systems-renderer.service"

describe("ControlSystemsRendererService", () => {
  it("reports a stable renderer status contract", () => {
    const service = new ControlSystemsRendererService()
    const status = service.getRendererStatus()

    expect(status.preferred).toBe("webgpu")
    expect(status.available.length).toBeGreaterThan(0)
    expect(status.active).toBe(status.available[0])
    expect(status.summary.length).toBeGreaterThan(0)
  })
})
