# Visual Electronics Angular UI

This project contains the completed Phase 1 Analog Electronics workbench, the completed Phase 3 Digital Electronics workbench, the completed Phase 5 Mixed-Signal Electronics workbench, the completed Phase 7 RF and Microwave workbench, the completed Phase 9 Power Electronics workbench, the completed Phase 11 Battery Management workbench, the completed Phase 13 Control Systems workbench, the completed Phase 15 Semiconductor Microelectronics workbench, the completed Phase 17 Optoelectronics and Photonics workbench, and the completed Phase 19 PCB Design workbench for the Visual Electronics workspace.

## Delivered scope

- Shared analog circuit model with starter presets for RC low-pass, RL step response, and op-amp stage analysis
- Interactive workspace for component editing, derived metrics, and waveform visualization
- Native WebGPU preview path with Canvas 2D fallback
- Parity-pack export and import verification for downstream Vulkan parity work
- Shared digital circuit model with starter presets for combinational and simple sequential logic
- Interactive digital workspace for signal editing, derived metrics, multi-signal timing visualization, and sequential state step/reset controls
- WebGPU-first digital schematic preview with Canvas 2D fallback
- Parity-pack export and import verification for downstream digital handoff
- Shared mixed-signal circuit model with starter presets for comparators, hysteresis, conversion, oscillation, and PLL lock behavior
- Interactive mixed-signal workspace for component editing, guided scenario controls, fixture checkpoint comparison, derived metrics, and analog-plus-digital waveform visualization
- WebGPU-first mixed-signal schematic preview with Canvas 2D fallback
- Parity-pack export and import verification for downstream mixed-signal handoff
- Shared RF and microwave circuit model with starter presets for impedance matching, band-pass filtering, transmission-line mismatch, RF gain, mixer downconversion, AM modulation, and antenna matching
- Interactive RF workspace for component editing, guided scenario controls, instrument-style waveform and sweep inspection, pointer and keyboard marker control, and locked-reference comparison
- WebGPU-first RF schematic preview with Canvas 2D fallback
- Parity-pack export and import verification for downstream RF handoff
- Shared power-electronics circuit model with starter presets for buck, boost, buck-boost, inverter, motor-drive, PFC, and thermal design studies
- Interactive power-electronics workspace for component editing, guided scenario controls, fixture checkpoint comparison, waveform-lane inspection, and parity-pack export/import verification
- WebGPU-first power schematic geometry contract with Canvas 2D fallback preview
- Shared battery-management circuit model with starter presets for monitoring, balancing, pack protection, charge-state estimation, and thermal derating
- Interactive battery-management workspace for component editing, guided scenario controls, fixture checkpoint comparison, waveform inspection, and parity-pack export/import verification
- Shared control-systems model with deterministic PI, PID, disturbance-rejection, and saturation-limited presets for the Phase 13 workbench
- Interactive control-systems workspace with editable controller and plant parameters, waveform analysis settings, guided preset scenarios with reset, a multi-lane waveform scope, fixture checkpoint comparison, and parity-pack export/import verification
- Canvas 2D control-diagram preview behind the Phase 13 renderer seam
- Shared semiconductor microelectronics model with deterministic diode, BJT, MOSFET, and small-signal amplifier presets for the Phase 15 workbench
- Interactive semiconductor microelectronics workspace with editable device parameters, waveform analysis settings, guided preset scenarios with reset, fixture checkpoint comparison, and parity-pack export/import verification
- Canvas 2D semiconductor diagram preview behind the Phase 15 renderer seam
- Shared optoelectronics and photonics model with deterministic LED, photodiode, laser-driver, and optical-link presets for the Phase 17 workbench
- Interactive optoelectronics and photonics workspace with editable optical parameters, waveform analysis settings, guided preset scenarios with reset, fixture checkpoint comparison, and parity-pack export/import verification
- Canvas 2D optical-diagram preview behind the Phase 17 renderer seam with WebGPU-first status reporting
- Shared PCB design model with deterministic differential-pair, decoupling, thermal-via, and EMI-guarding presets for the Phase 19 workbench
- Interactive PCB design workspace with editable board parameters, waveform analysis settings, guided preset scenarios with reset, fixture checkpoint comparison, and parity-pack export/import verification
- Canvas 2D board-layout preview behind the Phase 19 renderer seam with WebGPU-first status reporting

## Routes

- `/analog-electronics`: completed Phase 1 analog workbench
- `/digital-electronics`: completed Phase 3 digital workbench
- `/mixed-signal-electronics`: completed Phase 5 mixed-signal workbench
- `/rf-microwave`: completed Phase 7 RF and microwave workbench
- `/power-electronics`: completed Phase 9 power electronics workbench
- `/battery-management`: completed Phase 11 battery management workbench
- `/control-systems`: completed Phase 13 control-systems workbench
- `/semiconductor-microelectronics`: completed Phase 15 semiconductor microelectronics workbench
- `/optoelectronics-photonics`: completed Phase 17 optoelectronics and photonics workbench
- `/pcb-design`: completed Phase 19 PCB design workbench

## Development

Start the Angular development server with:

```bash
npm start
```

Open `http://localhost:4200/` after the server starts.

## Validation

The generated CLI shims are not reliable in this repo. Use the direct Node entrypoints below.

Run the focused Angular tests:

```bash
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
```

Run the production build:

```bash
node ./node_modules/@angular/cli/bin/ng.js build
```

The production output is written to `dist/visual-electronics-angular-ui`.
