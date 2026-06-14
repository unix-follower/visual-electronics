# Visual Electronics Vulkan

The current delivered scope is the completed Phase 20 desktop Vulkan PCB design runtime for the parity pack exported from the Angular Phase 19 workbench.

## Scope

- Load the checked-in Phase 19 PCB parity pack directly from disk
- Reproduce deterministic PCB metrics, waveform checkpoints, waveform samples, and board-layout scene geometry in C++
- Build typed scene mesh, draw-plan, pipeline-plan, shader-program, and upload-plan contracts for PCB board geometry plus the in-window waveform overlay panel
- Bootstrap Vulkan through instance, surface, device, swapchain, render pass, framebuffers, command buffers, synchronization, shader modules, graphics pipelines, and scene vertex buffers
- Present the PCB board-layout scene in a live SDL2 desktop window and recreate swapchain-dependent resources when the surface becomes out of date
- Support the current Phase 20 PCB interaction layer for preset selection, component edits, millisecond waveform settings, runtime status output, and export-pack regeneration

## Prerequisites

- Install the [Vulkan SDK](https://vulkan.lunarg.com/sdk/home)
- Ensure `glslc` is available on `PATH`
- On macOS, install the MoltenVK-capable runtime pieces required by your Vulkan SDK and SDL2 setup
- On some macOS SDL setups, Vulkan window creation can still fail under the active `cocoa` video driver even when builds and tests succeed

## Build and test

```bash
cmake --build --preset=vcpkg
ctest --preset=vcpkg
```

## Run

```bash
./build/visual_electronics_vulkan
```

By default the app loads `test/data/phase-19-pcb-design-parity-pack.json`. You can optionally pass an alternate PCB parity-pack path as the first argument. Desktop exports are written next to the source pack with a `.phase-20-export.json` suffix.

## Interaction controls

- `Left` / `Right`: switch preset
- `Up` / `Down`: switch selected component
- `-` / `+`: decrease or increase the selected component value
- `[` / `]`: decrease or increase waveform duration in ms
- `,` / `.`: decrease or increase waveform sample count
- `S`: save the current working preset to the adjacent `.phase-20-export` parity-pack target
- `L`: load the saved export pack back into the running app
- `R`: reload the original source parity pack passed at startup

## Notes

- The automated runtime bootstrap test skips when the local machine cannot create an SDL Vulkan window.
- The current renderer recreates swapchain-dependent resources when the surface becomes out of date during desktop rendering.
- The app prints live Phase 20 runtime status summaries to stdout whenever the scene is rebuilt.
- The current Phase 20 renderer draws both PCB board-layout geometry and a waveform overlay panel through the existing scene line and triangle passes.
- On this macOS workspace environment, launching the Vulkan window can still fail because SDL reports Vulkan is unavailable for the active `cocoa` video driver even when build and test validation succeeds.
