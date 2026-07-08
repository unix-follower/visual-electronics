import {
  ChangeDetectionStrategy,
  Component,
  ElementRef,
  Injector,
  PLATFORM_ID,
  computed,
  effect,
  inject,
  signal,
  viewChild,
} from "@angular/core"
import { isPlatformBrowser } from "@angular/common"
import { toSignal } from "@angular/core/rxjs-interop"
import { FormControl, FormGroup, FormRecord, ReactiveFormsModule, Validators } from "@angular/forms"
import { startWith } from "rxjs"

import {
  createPowerElectronicsParityPack,
  type PowerParityFixture,
  indexPowerElectronicsParityPack,
  parsePowerElectronicsParityPack,
  serializePowerElectronicsParityPack,
} from "./power-electronics.fixtures"
import {
  POWER_ELECTRONICS_PRESETS,
  buildWorkingCircuit,
  calculateMetrics,
  generateWaveformSamples,
  type PowerCircuitPreset,
  type PowerMetric,
  type PowerScenePrimitive,
  type PowerWaveformSample,
  type RendererStatus,
} from "./power-electronics.models"
import { PowerRendererService } from "./power-renderer.service"

interface AnalysisFormModel {
  readonly durationUs: FormControl<number>
  readonly sampleCount: FormControl<number>
}

interface ParityImportStatus {
  readonly tone: "neutral" | "success" | "warning" | "error"
  readonly summary: string
  readonly detail: string
  readonly importedFormatVersion: string | null
  readonly importedPresetCount: number | null
  readonly importedFixtureCount: number | null
  readonly importedGeneratedAt: string | null
  readonly missingPresetIds: readonly string[]
  readonly extraPresetIds: readonly string[]
  readonly missingFixtureIds: readonly string[]
  readonly extraFixtureIds: readonly string[]
}

interface PowerPresetAction {
  readonly id: string
  readonly label: string
  readonly detail: string
  readonly overrides: Readonly<Record<string, number>>
}

interface PowerWaveformLane {
  readonly signalId: string
  readonly path: string
  readonly rowTop: number
  readonly rowBottom: number
  readonly labelY: number
  readonly maxLabel: string
  readonly minLabel: string
  readonly maxY: number
  readonly minY: number
  readonly currentLabel: string
}

interface PowerCheckpointSignalRow {
  readonly id: string
  readonly signalId: string
  readonly expectedLabel: string
  readonly actualLabel: string
  readonly matchesFixture: boolean
}

interface PowerCheckpointCard {
  readonly id: string
  readonly sampleIndex: number
  readonly timeUs: number
  readonly mismatchedSignalCount: number
  readonly signalRows: readonly PowerCheckpointSignalRow[]
}

const WAVEFORM_WIDTH = 620
const WAVEFORM_LANE_HEIGHT = 58
const WAVEFORM_PADDING = 18
const PHASE9_PARITY_PACK = indexPowerElectronicsParityPack(createPowerElectronicsParityPack())
const POWER_PRESET_ACTIONS: Readonly<Record<string, readonly PowerPresetAction[]>> = {
  "buck-converter-basics": [
    {
      id: "efficiency-mode",
      label: "Raise switching frequency",
      detail: "Reduce ripple by increasing switching frequency to 260 kHz.",
      overrides: { fsw: 260 },
    },
    {
      id: "heavy-load",
      label: "Increase load demand",
      detail: "Lower the load resistance to 4.5 Ohm and inspect current growth.",
      overrides: { load: 4.5 },
    },
  ],
  "boost-converter-basics": [
    {
      id: "higher-bus",
      label: "Push the duty cycle",
      detail: "Increase duty cycle to 62% and observe the higher boosted output.",
      overrides: { duty: 62 },
    },
    {
      id: "smaller-inductor",
      label: "Reduce inductance",
      detail: "Drop the inductor to 22 uH to expose higher ripple.",
      overrides: { inductor: 22 },
    },
  ],
  "buck-boost-converter": [
    {
      id: "deeper-inversion",
      label: "Increase negative output magnitude",
      detail: "Raise duty cycle to 48% for a larger negative output.",
      overrides: { duty: 48 },
    },
    {
      id: "lighter-load",
      label: "Lighten the load",
      detail: "Increase load resistance to 18 Ohm and inspect current reduction.",
      overrides: { load: 18 },
    },
  ],
  "single-phase-inverter": [
    {
      id: "higher-modulation",
      label: "Increase modulation index",
      detail: "Push modulation to 92% for a stronger AC fundamental.",
      overrides: { modulation: 92 },
    },
    {
      id: "lighter-ac-load",
      label: "Lighten the AC load",
      detail: "Raise the load resistance to 12 Ohm.",
      overrides: { load: 12 },
    },
  ],
  "motor-drive-pwm": [
    {
      id: "torque-step",
      label: "Apply a torque step",
      detail: "Reduce back-EMF to 14 V to mimic a heavier mechanical load.",
      overrides: { bemf: 14 },
    },
    {
      id: "speed-command",
      label: "Increase duty cycle",
      detail: "Increase duty cycle to 78% for a higher average armature voltage.",
      overrides: { duty: 78 },
    },
  ],
  "pfc-boost-stage": [
    {
      id: "higher-load-power",
      label: "Increase output power",
      detail: "Raise the load power to 420 W.",
      overrides: { loadPower: 420 },
    },
    {
      id: "lower-line",
      label: "Drop the input line",
      detail: "Reduce the line RMS input to 100 V.",
      overrides: { vinRms: 100 },
    },
  ],
  "thermal-design-power-stage": [
    {
      id: "forced-air",
      label: "Enable stronger airflow",
      detail: "Increase airflow to 55% and observe the lower junction temperature.",
      overrides: { airflow: 55 },
    },
    {
      id: "hot-ambient",
      label: "Raise ambient temperature",
      detail: "Increase ambient to 50 degC to inspect thermal margin collapse.",
      overrides: { ambient: 50 },
    },
  ],
}

@Component({
  selector: "app-power-electronics-page",
  changeDetection: ChangeDetectionStrategy.OnPush,
  imports: [ReactiveFormsModule],
  templateUrl: "./power-electronics.page.html",
  styleUrl: "./power-electronics.page.css",
})
export class PowerElectronicsPage {
  private readonly injector = inject(Injector)
  private readonly platformId = inject(PLATFORM_ID)
  private readonly renderer = inject(PowerRendererService)
  private readonly isBrowser = isPlatformBrowser(this.platformId)

  protected readonly previewCanvas = viewChild<ElementRef<HTMLCanvasElement>>("previewCanvas")
  protected readonly presets = POWER_ELECTRONICS_PRESETS
  protected readonly activePresetId = signal(POWER_ELECTRONICS_PRESETS[0].id)
  protected readonly phaseProgress = 100
  protected readonly analysisForm = new FormGroup<AnalysisFormModel>({
    durationUs: new FormControl(25, {
      nonNullable: true,
      validators: [Validators.min(4), Validators.max(20000)],
    }),
    sampleCount: new FormControl(21, {
      nonNullable: true,
      validators: [Validators.min(8), Validators.max(320)],
    }),
  })
  protected readonly componentForm = new FormRecord<FormControl<number>>({})
  private readonly componentValues = signal<Record<string, number>>({})

  protected readonly analysisSettings = toSignal(
    this.analysisForm.valueChanges.pipe(startWith(this.analysisForm.getRawValue())),
    { initialValue: this.analysisForm.getRawValue() },
  )

  protected readonly selectedPreset = computed(() => {
    return this.presets.find((preset) => preset.id === this.activePresetId()) ?? this.presets[0]
  })

  protected readonly activeCircuit = computed(() => {
    return buildWorkingCircuit(this.selectedPreset(), this.componentValues())
  })

  protected readonly metrics = computed<readonly PowerMetric[]>(() => {
    return calculateMetrics(this.activeCircuit())
  })

  protected readonly waveformSamples = computed<readonly PowerWaveformSample[]>(() => {
    const settings = this.analysisSettings()

    return generateWaveformSamples(
      this.activeCircuit(),
      settings.durationUs ?? 25,
      settings.sampleCount ?? 21,
    )
  })

  protected readonly waveformLanes = computed<readonly PowerWaveformLane[]>(() => {
    return buildWaveformLanes(
      this.waveformSamples(),
      this.activeCircuit().waveform.signalOrder,
      WAVEFORM_WIDTH,
    )
  })

  protected readonly waveformHeight = computed(() => {
    return Math.max(this.waveformLanes().length * WAVEFORM_LANE_HEIGHT + WAVEFORM_PADDING * 2, 240)
  })

  protected readonly waveformGridLines = computed(() => {
    return this.waveformLanes().map((lane) => ({
      id: lane.signalId,
      y: lane.rowTop,
      midY: lane.rowTop + (lane.rowBottom - lane.rowTop) / 2,
    }))
  })

  protected readonly waveformSummary = computed(() => {
    const samples = this.waveformSamples()
    const signalIds = this.activeCircuit().waveform.signalOrder
    const finalSample = samples.at(-1)
    const finalSnapshot = signalIds
      .map((signalId) => `${signalId}=${formatValue(finalSample?.signals[signalId] ?? 0)}`)
      .join(", ")

    return `${signalIds.length} tracked signals across ${formatValue(this.analysisSettings().durationUs ?? 25)} us. Final snapshot: ${finalSnapshot}.`
  })

  protected readonly focusSummary = computed(() => {
    switch (this.activeCircuit().analysisFocus) {
      case "conversion":
        return "Conversion analysis is active across duty cycle, ripple, and average energy transfer."
      case "inversion":
        return "Inversion analysis is active across modulation index, AC output level, and load current."
      case "motor-control":
        return "Motor-control analysis is active across average armature voltage, current, and copper loss."
      case "power-quality":
        return "Power-quality analysis is active across line-current shaping, bus regulation, and efficiency."
      case "thermal":
        return "Thermal analysis is active across power loss, airflow, thermal resistance, and temperature margin."
    }
  })

  protected readonly presetActions = computed<readonly PowerPresetAction[]>(() => {
    return POWER_PRESET_ACTIONS[this.activeCircuit().id] ?? []
  })

  protected readonly parityPackMetadata = computed(() => {
    const parityPack = PHASE9_PARITY_PACK.parityPack

    return {
      presetCount: parityPack.presets.length,
      fixtureCount: parityPack.fixtures.length,
      formatVersion: parityPack.formatVersion,
    }
  })

  protected readonly activeParityFixture = computed<PowerParityFixture | null>(() => {
    return PHASE9_PARITY_PACK.fixturesByPresetId.get(this.activeCircuit().id) ?? null
  })

  protected readonly parityCheckpointCards = computed<readonly PowerCheckpointCard[]>(() => {
    const fixture = this.activeParityFixture()

    if (!fixture) {
      return []
    }

    const samples = generateWaveformSamples(
      this.activeCircuit(),
      fixture.waveformDurationUs,
      fixture.waveformSampleCount,
    )

    return fixture.waveformCheckpoints.map((checkpoint) => {
      const sample = samples[checkpoint.sampleIndex]
      const signalRows = Object.entries(checkpoint.expectedSignals).map(
        ([signalId, expectedValue]) => {
          const actualValue = sample?.signals[signalId] ?? 0

          return {
            id: `${checkpoint.sampleIndex}-${signalId}`,
            signalId,
            expectedLabel: formatValue(expectedValue),
            actualLabel: formatValue(actualValue),
            matchesFixture: arePowerValuesEqual(expectedValue, actualValue),
          }
        },
      )

      return {
        id: `checkpoint-${checkpoint.sampleIndex}`,
        sampleIndex: checkpoint.sampleIndex,
        timeUs: sample?.timeUs ?? 0,
        mismatchedSignalCount: signalRows.filter((row) => !row.matchesFixture).length,
        signalRows,
      }
    })
  })

  protected readonly checkpointSummary = computed(() => {
    const cards = this.parityCheckpointCards()
    const mismatchCount = cards.reduce((total, card) => total + card.mismatchedSignalCount, 0)

    if (cards.length === 0) {
      return "No authored Phase 9 fixture is currently available for this preset."
    }

    if (mismatchCount === 0) {
      return `${cards.length} reference checkpoints currently match the authored Phase 9 fixture.`
    }

    return `${cards.length} reference checkpoints are available; ${mismatchCount} signal comparisons currently diverge.`
  })

  protected readonly parityImportStatus = signal<ParityImportStatus>({
    tone: "neutral",
    summary: "Import a power parity pack to verify current Phase 9 coverage.",
    detail:
      "The checker compares imported preset and fixture ids against the current power-electronics preset library.",
    importedFormatVersion: null,
    importedPresetCount: null,
    importedFixtureCount: null,
    importedGeneratedAt: null,
    missingPresetIds: [],
    extraPresetIds: [],
    missingFixtureIds: [],
    extraFixtureIds: [],
  })

  protected readonly rendererStatus = signal<RendererStatus>({
    preferred: "webgpu",
    active: "canvas2d",
    available: ["canvas2d"],
    summary: "Canvas seed renderer active while the Power Electronics workbench is loading.",
  })

  constructor() {
    effect(
      () => {
        const preset = this.selectedPreset()

        this.componentValues.set(extractComponentValues(preset))
        this.syncComponentForm(preset)
      },
      { injector: this.injector },
    )

    this.componentForm.valueChanges.subscribe(() => {
      this.componentValues.set(this.readComponentValues())
    })

    if (this.isBrowser) {
      this.rendererStatus.set(this.renderer.getRendererStatus())
      effect(
        () => {
          this.previewCanvas()
          this.activeCircuit()
          void this.syncCanvasPreview()
        },
        { injector: this.injector },
      )
    }
  }

  protected selectPreset(presetId: PowerCircuitPreset["id"]): void {
    this.activePresetId.set(presetId)
  }

  protected applyPresetAction(actionId: string): void {
    const action = this.presetActions().find((candidate) => candidate.id === actionId)

    if (!action) {
      return
    }

    Object.entries(action.overrides).forEach(([componentId, value]) => {
      this.componentForm.controls[componentId]?.setValue(value)
    })
  }

  protected resetPresetValues(): void {
    this.componentValues.set(extractComponentValues(this.selectedPreset()))
    this.syncComponentForm(this.selectedPreset())
  }

  protected trackByPreset(index: number, preset: PowerCircuitPreset): string {
    return `${index}-${preset.id}`
  }

  protected trackByMetric(index: number, metric: PowerMetric): string {
    return `${index}-${metric.label}`
  }

  protected trackByPrimitive(index: number, primitive: PowerScenePrimitive): string {
    return `${index}-${primitive.id}`
  }

  protected trackByComponentId(index: number, component: { id: string }): string {
    return `${index}-${component.id}`
  }

  protected trackByWaveformLane(index: number, lane: PowerWaveformLane): string {
    return `${index}-${lane.signalId}`
  }

  protected formatValue(value: number): string {
    return formatValue(value)
  }

  protected downloadParityPack(): void {
    if (!this.isBrowser) {
      return
    }

    const parityPackJson = serializePowerElectronicsParityPack(createPowerElectronicsParityPack())
    const blob = new Blob([parityPackJson], { type: "application/json" })
    const url = URL.createObjectURL(blob)
    const anchor = document.createElement("a")

    anchor.href = url
    anchor.download = "phase-9-power-electronics-parity-pack.json"
    anchor.click()
    URL.revokeObjectURL(url)
  }

  protected async importParityPack(event: Event): Promise<void> {
    const input = event.target as HTMLInputElement | null
    const file = input?.files?.item(0) ?? null

    if (!file) {
      return
    }

    try {
      const importedParityPack = parsePowerElectronicsParityPack(await file.text())
      const importedIndex = indexPowerElectronicsParityPack(importedParityPack)
      const localPresetIds = collectIds(PHASE9_PARITY_PACK.presetsById.keys())
      const localFixtureIds = collectIds(PHASE9_PARITY_PACK.fixturesByPresetId.keys())
      const importedPresetIds = collectIds(importedIndex.presetsById.keys())
      const importedFixtureIds = collectIds(importedIndex.fixturesByPresetId.keys())
      const missingPresetIds = localPresetIds.filter(
        (presetId) => !importedPresetIds.includes(presetId),
      )
      const extraPresetIds = importedPresetIds.filter(
        (presetId) => !localPresetIds.includes(presetId),
      )
      const missingFixtureIds = localFixtureIds.filter(
        (fixtureId) => !importedFixtureIds.includes(fixtureId),
      )
      const extraFixtureIds = importedFixtureIds.filter(
        (fixtureId) => !localFixtureIds.includes(fixtureId),
      )
      const hasCoverageDelta =
        missingPresetIds.length > 0 ||
        extraPresetIds.length > 0 ||
        missingFixtureIds.length > 0 ||
        extraFixtureIds.length > 0

      this.parityImportStatus.set({
        tone: hasCoverageDelta ? "warning" : "success",
        summary: hasCoverageDelta
          ? "Imported parity pack parsed, but its coverage differs from the current Phase 9 preset library."
          : "Imported parity pack matches the current Phase 9 preset library.",
        detail: hasCoverageDelta
          ? "Review the listed preset and fixture deltas before handing this artifact to downstream Vulkan tooling."
          : `${importedPresetIds.length} presets and ${importedFixtureIds.length} fixtures are aligned for downstream handoff.`,
        importedFormatVersion: importedParityPack.formatVersion,
        importedPresetCount: importedParityPack.presets.length,
        importedFixtureCount: importedParityPack.fixtures.length,
        importedGeneratedAt: importedParityPack.generatedAt,
        missingPresetIds,
        extraPresetIds,
        missingFixtureIds,
        extraFixtureIds,
      })
    } catch (error) {
      this.parityImportStatus.set({
        tone: "error",
        summary: "The imported parity pack could not be validated.",
        detail: error instanceof Error ? error.message : "Unknown parity import error.",
        importedFormatVersion: null,
        importedPresetCount: null,
        importedFixtureCount: null,
        importedGeneratedAt: null,
        missingPresetIds: [],
        extraPresetIds: [],
        missingFixtureIds: [],
        extraFixtureIds: [],
      })
    } finally {
      if (input) {
        input.value = ""
      }
    }
  }

  private async syncCanvasPreview(): Promise<void> {
    const target = this.previewCanvas()?.nativeElement

    if (!target) {
      return
    }

    this.rendererStatus.set(await this.renderer.renderCircuit(target, this.activeCircuit()))
  }

  private syncComponentForm(preset: PowerCircuitPreset): void {
    const nextComponentIds = new Set(preset.components.map((component) => component.id))

    Object.keys(this.componentForm.controls).forEach((componentId) => {
      if (!nextComponentIds.has(componentId)) {
        this.componentForm.removeControl(componentId)
      }
    })

    preset.components.forEach((component) => {
      const existingControl = this.componentForm.controls[component.id]

      if (existingControl) {
        existingControl.setValue(component.value, { emitEvent: false })
        return
      }

      this.componentForm.addControl(
        component.id,
        new FormControl(component.value, { nonNullable: true }),
      )
    })
  }

  private readComponentValues(): Record<string, number> {
    return Object.fromEntries(
      Object.entries(this.componentForm.controls).map(([componentId, control]) => [
        componentId,
        Number(control.value),
      ]),
    )
  }
}

function extractComponentValues(preset: PowerCircuitPreset): Record<string, number> {
  return Object.fromEntries(preset.components.map((component) => [component.id, component.value]))
}

function buildWaveformLanes(
  samples: readonly PowerWaveformSample[],
  signalOrder: readonly string[],
  width: number,
): readonly PowerWaveformLane[] {
  if (samples.length === 0) {
    return []
  }

  return signalOrder.map((signalId, index) => {
    const signalValues = samples.map((sample) => sample.signals[signalId] ?? 0)
    const maxValue = Math.max(...signalValues)
    const minValue = Math.min(...signalValues)
    const rowTop = WAVEFORM_PADDING + index * WAVEFORM_LANE_HEIGHT
    const rowBottom = rowTop + WAVEFORM_LANE_HEIGHT - 10
    const drawableTop = rowTop + 8
    const drawableBottom = rowBottom - 12
    const path = samples
      .map((sample, sampleIndex) => {
        const x = 116 + ((width - 140) * sampleIndex) / Math.max(samples.length - 1, 1)
        const y = mapValue(
          sample.signals[signalId] ?? 0,
          minValue,
          maxValue,
          drawableBottom,
          drawableTop,
        )

        return `${sampleIndex === 0 ? "M" : "L"}${x.toFixed(2)} ${y.toFixed(2)}`
      })
      .join(" ")

    return {
      signalId,
      path,
      rowTop,
      rowBottom,
      labelY: rowTop + 22,
      maxLabel: formatValue(maxValue),
      minLabel: formatValue(minValue),
      maxY: drawableTop,
      minY: drawableBottom,
      currentLabel: formatValue(signalValues.at(-1) ?? 0),
    }
  })
}

function mapValue(value: number, min: number, max: number, lowY: number, highY: number): number {
  if (Math.abs(max - min) < 0.000001) {
    return (lowY + highY) / 2
  }

  const normalized = (value - min) / (max - min)
  return lowY - normalized * (lowY - highY)
}

function formatValue(value: number): string {
  const magnitude = Math.abs(value)

  if (magnitude >= 100) {
    return value.toFixed(1)
  }

  if (magnitude >= 10) {
    return value.toFixed(2)
  }

  if (magnitude >= 1) {
    return value.toFixed(3)
  }

  return value.toFixed(4)
}

function arePowerValuesEqual(expected: number, actual: number): boolean {
  return Math.abs(expected - actual) < 0.0005
}

function collectIds(ids: Iterable<string>): readonly string[] {
  return Array.from(ids).sort((left, right) => left.localeCompare(right))
}
