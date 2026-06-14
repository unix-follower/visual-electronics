# Visual Electronics

Visual Electronics is a multi-runtime workspace for interactive electronics visualization. The delivered scope now includes the completed Angular Phase 1 analog workbench, the completed Angular Phase 3 digital electronics workbench, the completed Angular Phase 5 mixed-signal electronics workbench, the completed Angular Phase 7 RF and microwave workbench, the completed Angular Phase 9 power electronics workbench, the completed Angular Phase 11 battery management workbench, the completed Angular Phase 13 control-systems workbench, the completed Angular Phase 15 semiconductor microelectronics workbench, the completed Angular Phase 17 optoelectronics and photonics workbench, the completed Angular Phase 19 PCB design workbench, the completed Vulkan Phase 2 parity runtime, the completed Vulkan Phase 4 interaction layer, the completed Vulkan Phase 6 mixed-signal runtime, the completed Vulkan Phase 8 RF and microwave runtime, the completed Vulkan Phase 10 power electronics runtime, the completed Vulkan Phase 12 battery management runtime, the completed Vulkan Phase 14 control-systems runtime, the completed Vulkan Phase 16 semiconductor runtime, the completed Vulkan Phase 18 optoelectronics runtime, and the completed Vulkan Phase 20 PCB design runtime.

## Current status

- Phase 1: complete
- Phase 2: complete
- Phase 3: complete
- Phase 4: complete
- Phase 5: complete
- Phase 6: complete
- Phase 7: complete
- Phase 8: complete
- Phase 9: complete
- Phase 10: complete
- Phase 11: complete
- Phase 12: complete
- Phase 13: complete
- Phase 14: complete
- Phase 15: complete
- Phase 16: complete
- Phase 17: complete
- Phase 18: complete
- Phase 19: complete
- Phase 20: complete
- In scope: `visual-electronics-angular-ui`, `visual-electronics-vulkan`
- Out of scope: `visual-electronics-nextjs-ui`, `visual-electronics-opengl`

## Delivered slices

- Phase 1 Angular workbench: shared analog preset and circuit model for RC, RL, and op-amp scenarios; interactive editing; recalculated metrics; waveform previews; WebGPU schematic preview with Canvas 2D fallback; parity-pack export/import verification; focused unit coverage.
- Phase 2 Vulkan desktop parity: direct loading of the checked-in Phase 1 parity pack; deterministic metric, waveform, and scene-geometry parity; typed scene mesh, draw plan, pipeline plan, shader program, and upload plan contracts; Vulkan bootstrap through device, swapchain, render pass, framebuffers, command buffers, pipelines, scene buffers, and a live desktop render loop with swapchain recreation when the surface becomes out of date.
- Phase 3 Angular digital workbench: shared digital preset and circuit model for logic gates, adders, multiplexers, flip-flops, and counters; interactive signal editing; derived metrics; multi-signal timing diagram; sequential state stepping and reset; parity-pack export/import verification; WebGPU-first schematic preview with Canvas 2D fallback; focused unit coverage for model, renderer, shell, and page slices.
- Phase 5 Angular mixed-signal workbench: shared mixed-signal preset and circuit model for comparator, Schmitt trigger, ADC, DAC, 555 timer, and PLL demos; interactive component editing; guided threshold, conversion, and timing scenarios; derived metrics; analog-plus-digital waveform lanes; parity-fixture checkpoint comparison; parity-pack export/import verification; WebGPU-first schematic preview with Canvas 2D fallback; focused unit coverage for model, renderer, and page slices.
- Phase 7 Angular RF and microwave workbench: deterministic RF preset and parity-pack model for impedance matching, band-pass filtering, transmission-line mismatch, RF gain, mixer downconversion, AM modulation, and antenna matching; WebGPU-first schematic preview with Canvas 2D fallback; interactive component editing; guided preset scenarios with reset; instrument-style waveform and sweep inspection with keyboard, pointer, and locked-reference comparison; and focused unit coverage for the model, shell, and RF page interactions.
- Phase 9 Angular power electronics workbench: deterministic power-electronics preset and parity-pack model for buck, boost, buck-boost, inverter, motor-drive, PFC, and thermal-design studies; guided preset scenarios with reset; fixture-checkpoint comparison; waveform-lane inspection; WebGPU-first schematic geometry contract with Canvas 2D fallback preview; parity-pack export/import verification; and focused unit coverage for the model, renderer, shell, and power page interactions.
- Phase 4 Vulkan interaction: keyboard-driven preset and component selection, component-value and waveform-setting edits, runtime status output, alternate startup parity-pack support, and direct parity-pack save/reload workflow from the desktop runtime.
- Phase 6 Vulkan mixed-signal runtime: checked-in mixed-signal parity-pack loading; deterministic mixed-signal metric and waveform parity for comparator, Schmitt trigger, ADC, DAC, 555 timer, and PLL presets; mixed-signal interaction state and export-pack regeneration; block-style mixed-signal scene rendering; integrated waveform overlay geometry in the existing line and triangle passes; and a Vulkan desktop entry point that defaults to the Phase 6 mixed-signal runtime path.
- Phase 8 Vulkan RF and microwave runtime: checked-in RF parity-pack loading; deterministic RF metric, waveform, sweep, and scene-geometry parity for impedance matching, band-pass filtering, transmission-line mismatch, RF gain, mixer downconversion, AM modulation, and antenna matching; RF interaction state and export-pack regeneration with nanosecond timing plus separate waveform and sweep sample controls; RF scene rendering through the existing line and triangle passes; and a Vulkan desktop entry point that defaults to the Phase 8 RF runtime path.
- Phase 10 Vulkan power electronics runtime: checked-in Phase 9 power parity-pack loading; deterministic power-electronics metric, waveform, and scene-geometry parity for buck, boost, buck-boost, inverter, motor-drive, PFC, and thermal-design presets; power interaction state and export-pack regeneration with microsecond waveform settings; desktop save/load/reload flow for adjacent `.phase-10-export` parity packs; power scene rendering plus an in-window waveform overlay through the existing line and triangle passes; focused parity, interaction-state, interaction-control, and scene-mesh tests; and a Vulkan desktop entry point that now defaults to the Phase 10 power runtime path.
- Phase 11 Angular battery management workbench: deterministic battery-management presets and parity fixtures for cell monitoring, passive balancing, active balancing, pack protection, state-of-charge estimation, and thermal derating; Canvas 2D schematic preview behind the renderer service seam; guided preset scenarios plus resettable component overrides; portable parity-pack download and imported-pack verification; a richer multi-lane waveform scope plus fixture-checkpoint inspection; route and shell navigation wiring; and focused model, renderer, page, and app-shell unit coverage.
- Phase 13 Angular control-systems workbench: deterministic control presets and parity fixtures for PI tracking, PID servo tuning, disturbance rejection, and saturation-limited operation; Canvas 2D preview behind the Phase 13 renderer seam; editable control and plant parameters plus waveform analysis settings; guided preset scenarios with reset; a multi-lane time-domain waveform scope; authored fixture-checkpoint comparison; portable parity-pack download plus imported-pack verification; route and shell navigation wiring; and focused model, renderer, page, and app-shell validation with a green Angular build.
- Phase 15 Angular semiconductor microelectronics workbench: deterministic device presets and parity fixtures for diode forward bias, BJT bias networks, MOSFET gate drive, and common-emitter amplification; Canvas 2D schematic preview behind the Phase 15 renderer seam; editable device parameters plus waveform analysis settings; guided preset scenarios with reset; a multi-lane waveform scope; authored fixture-checkpoint comparison; portable parity-pack download plus imported-pack verification; route and shell navigation wiring; and focused model, renderer, page, and app-shell validation with a green Angular build.
- Phase 12 Vulkan battery management runtime: checked-in Phase 11 battery parity-pack loading; deterministic battery metric, waveform, and scene-geometry parity for cell monitoring, passive balancing, active balancing, pack protection, state-of-charge estimation, and thermal derating; battery interaction state and export-pack regeneration with millisecond waveform settings; battery scene rendering plus in-window waveform overlay support through the existing line and triangle passes; desktop save/load/reload flow for adjacent `.phase-12-export` parity packs; focused battery parity, interaction-state, interaction-control, scene-mesh, and bootstrap-helper coverage; and a Vulkan desktop entry point that now defaults to the Phase 12 battery runtime path.
- Phase 14 Vulkan control-systems runtime: checked-in Phase 13 control parity-pack loading; deterministic control metric, waveform, and scene-geometry parity for PI tracking, PID servo tuning, disturbance rejection, and saturation-limited operation; typed control interaction state and export-pack regeneration with millisecond waveform settings; control scene rendering plus in-window waveform overlay support through the existing line and triangle passes; desktop save/load/reload flow for adjacent `.phase-14-export` parity packs; focused control parity, interaction-state, interaction-control, control-scene-mesh, and bootstrap-helper coverage; and a Vulkan desktop entry point that now defaults to the Phase 14 control runtime path.
- Phase 16 Vulkan semiconductor runtime: checked-in Phase 15 semiconductor parity-pack loading; deterministic semiconductor metric, waveform, and scene-geometry parity for diode forward bias, BJT bias networks, MOSFET gate drive, and common-emitter amplification; typed semiconductor interaction state and export-pack regeneration with millisecond waveform settings; semiconductor scene rendering plus in-window waveform overlay support through the existing line and triangle passes; desktop save/load/reload flow for adjacent `.phase-16-export` parity packs; focused semiconductor parity, interaction-state, interaction-control, scene-mesh, and bootstrap-helper coverage; and a Vulkan desktop entry point that now defaults to the Phase 16 semiconductor runtime path.
- Phase 17 Angular optoelectronics and photonics workbench: deterministic optoelectronic presets and parity fixtures for LED forward efficiency, photodiode TIA sensing, laser-diode driver margin, and optical-link attenuation; Canvas 2D preview behind the Phase 17 renderer seam with WebGPU preference reporting; editable optical parameters plus waveform analysis settings; guided preset scenarios with reset; a multi-lane optical waveform scope; authored fixture-checkpoint comparison; portable parity-pack download plus imported-pack verification; route and shell navigation wiring; and focused model, renderer, page, and app-shell validation with a green Angular build.
- Phase 18 Vulkan optoelectronics runtime: checked-in Phase 17 optoelectronics parity-pack loading; deterministic optical metric, waveform, and scene-geometry parity for LED forward efficiency, photodiode TIA sensing, laser-diode driver margin, and optical-link attenuation; typed optoelectronics interaction state and export-pack regeneration with millisecond waveform settings; optoelectronics scene rendering plus in-window waveform overlay support through the existing line and triangle passes; desktop save/load/reload flow for adjacent `.phase-18-export` parity packs; focused optoelectronics parity, interaction-state, interaction-control, scene-mesh, and bootstrap-helper coverage; and a Vulkan desktop entry point that now defaults to the Phase 18 optoelectronics runtime path.
- Phase 19 Angular PCB design workbench: deterministic PCB presets and parity fixtures for differential-pair impedance, decoupling return path, thermal-via spreading, and EMI crosstalk guarding; Canvas 2D board-layout preview behind the Phase 19 renderer seam with WebGPU preference reporting; editable board parameters plus waveform analysis settings; guided preset scenarios with reset; a multi-lane waveform and checkpoint viewer; portable parity-pack download plus imported-pack verification; route and shell navigation wiring; and focused model, renderer, page, and app-shell validation with a green Angular build.
- Phase 20 Vulkan PCB design runtime: checked-in Phase 19 PCB parity-pack loading; deterministic PCB metric, waveform, and board-layout scene parity for differential-pair impedance, decoupling return path, thermal-via spreading, and EMI crosstalk guarding; typed PCB interaction state and export-pack regeneration with millisecond waveform settings and Phase 19-aligned sample bounds; PCB board-layout scene rendering plus in-window waveform overlay support through the existing line and triangle passes; desktop save/load/reload flow for adjacent `.phase-20-export` parity packs; focused PCB parity, interaction-state, interaction-control, scene-mesh, bootstrap-helper, and default-runtime coverage; and a Vulkan desktop entry point that now defaults to the Phase 20 PCB runtime path.

## Workspace structure

- `visual-electronics-angular-ui`: completed Phase 1 analog workbench, completed Phase 3 digital workbench, completed Phase 5 mixed-signal workbench, completed Phase 7 RF and microwave workbench, completed Phase 9 power electronics workbench, the completed Phase 11 battery management workbench, the completed Phase 13 control-systems workbench, the completed Phase 15 semiconductor microelectronics workbench, the completed Phase 17 optoelectronics and photonics workbench, and the completed Phase 19 PCB design workbench
- `visual-electronics-vulkan`: completed Phase 2 parity runtime, completed Phase 4 interaction layer, completed Phase 6 mixed-signal runtime, completed Phase 8 RF and microwave runtime, completed Phase 10 power electronics runtime, the completed Phase 12 battery management runtime, the completed Phase 14 control-systems runtime, the completed Phase 16 semiconductor runtime, the completed Phase 18 optoelectronics runtime, and the completed Phase 20 PCB design runtime
- `visual-electronics-nextjs-ui`: out of scope
- `visual-electronics-opengl`: out of scope

## Validation commands

Angular:

```bash
cd visual-electronics-angular-ui
node ./node_modules/vitest/dist/cli.js run src/app/features/analog-electronics/analog-electronics.models.spec.ts src/app/features/analog-electronics/analog-renderer.service.spec.ts src/app/features/analog-electronics/analog-electronics.page.spec.ts
node ./node_modules/vitest/dist/cli.js run src/app/app.spec.ts
node ./node_modules/vitest/dist/cli.js run src/app/features/digital-electronics/digital-electronics.models.spec.ts src/app/features/digital-electronics/digital-renderer.service.spec.ts src/app/features/digital-electronics/digital-electronics.page.spec.ts
node ./node_modules/vitest/dist/cli.js run src/app/features/mixed-signal-electronics/mixed-signal-electronics.models.spec.ts src/app/features/mixed-signal-electronics/mixed-signal-renderer.service.spec.ts src/app/features/mixed-signal-electronics/mixed-signal-electronics.page.spec.ts
node ./node_modules/vitest/dist/cli.js run src/app/features/rf-microwave/rf-microwave.models.spec.ts src/app/features/rf-microwave/rf-microwave.page.spec.ts src/app/app.spec.ts
node ./node_modules/vitest/dist/cli.js run src/app/features/power-electronics/power-electronics.models.spec.ts src/app/features/power-electronics/power-renderer.service.spec.ts src/app/features/power-electronics/power-electronics.page.spec.ts src/app/app.spec.ts
node ./node_modules/vitest/dist/cli.js run src/app/features/battery-management/battery-management.models.spec.ts src/app/features/battery-management/battery-renderer.service.spec.ts src/app/features/battery-management/battery-management.page.spec.ts src/app/app.spec.ts
node ./node_modules/vitest/dist/cli.js run src/app/features/control-systems/control-systems.models.spec.ts src/app/features/control-systems/control-systems-renderer.service.spec.ts src/app/features/control-systems/control-systems.page.spec.ts src/app/app.spec.ts
node ./node_modules/vitest/dist/cli.js run src/app/features/semiconductor-microelectronics/semiconductor-microelectronics.models.spec.ts src/app/features/semiconductor-microelectronics/semiconductor-microelectronics.page.spec.ts src/app/app.spec.ts
node ./node_modules/vitest/dist/cli.js run src/app/features/optoelectronics-photonics/optoelectronics-photonics.models.spec.ts src/app/features/optoelectronics-photonics/optoelectronics-photonics-renderer.service.spec.ts src/app/features/optoelectronics-photonics/optoelectronics-photonics.page.spec.ts src/app/app.spec.ts
node ./node_modules/vitest/dist/cli.js run src/app/features/pcb-design/pcb-design.models.spec.ts src/app/features/pcb-design/pcb-design-renderer.service.spec.ts src/app/features/pcb-design/pcb-design.page.spec.ts src/app/app.spec.ts
node ./node_modules/@angular/cli/bin/ng.js build
```

Vulkan:

```bash
cd visual-electronics-vulkan
cmake --build --preset=vcpkg
ctest --preset=vcpkg --output-on-failure
./build/visual_electronics_vulkan
```

The Vulkan executable now defaults to `test/data/phase-19-pcb-design-parity-pack.json`.

On the current macOS workspace environment, the Vulkan window launch can fail because SDL reports Vulkan is unavailable for the active `cocoa` video driver. Build and test validation still passes in this workspace.
