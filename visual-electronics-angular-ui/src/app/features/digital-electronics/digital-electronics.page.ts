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
import { FormControl, FormGroup, FormRecord, ReactiveFormsModule, Validators } from "@angular/forms"
import { toSignal } from "@angular/core/rxjs-interop"
import { startWith } from "rxjs"

import {
  createDigitalParityPack,
  indexDigitalParityPack,
  parseDigitalParityPack,
  serializeDigitalParityPack,
} from "./digital-electronics.fixtures"
import {
  DIGITAL_PRESETS,
  type DigitalCircuitPreset,
  buildWorkingCircuit,
  type DigitalMetric,
  type DigitalScenePrimitive,
  type DigitalWaveformSample,
  calculateMetrics,
  generateWaveformSamples,
  type RendererStatus,
} from "./digital-electronics.models"
import { DigitalRendererService } from "./digital-renderer.service"

interface AnalysisFormModel {
  readonly durationNs: FormControl<number>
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
}

interface SequentialStateSummary {
  readonly title: string
  readonly currentLabel: string
  readonly nextLabel: string
  readonly detail: string
}

interface DigitalWaveformLane {
  readonly signalId: string
  readonly path: string
  readonly currentValue: number
  readonly rowTop: number
  readonly rowBottom: number
  readonly highY: number
  readonly lowY: number
  readonly labelY: number
}

const WAVEFORM_WIDTH = 620
const WAVEFORM_LANE_HEIGHT = 52
const WAVEFORM_PADDING = 18

@Component({
  selector: "app-digital-electronics-page",
  changeDetection: ChangeDetectionStrategy.OnPush,
  imports: [ReactiveFormsModule],
  templateUrl: "./digital-electronics.page.html",
  styleUrl: "./digital-electronics.page.css",
})
export class DigitalElectronicsPage {
  private readonly injector = inject(Injector)
  private readonly platformId = inject(PLATFORM_ID)
  private readonly renderer = inject(DigitalRendererService)
  private readonly isBrowser = isPlatformBrowser(this.platformId)

  protected readonly previewCanvas = viewChild<ElementRef<HTMLCanvasElement>>("previewCanvas")
  protected readonly presets = DIGITAL_PRESETS
  protected readonly activePresetId = signal(DIGITAL_PRESETS[0].id)
  protected readonly phaseProgress = 100
  protected readonly analysisForm = new FormGroup<AnalysisFormModel>({
    durationNs: new FormControl(80, {
      nonNullable: true,
      validators: [Validators.min(20), Validators.max(200)],
    }),
    sampleCount: new FormControl(48, {
      nonNullable: true,
      validators: [Validators.min(16), Validators.max(240)],
    }),
  })
  protected readonly componentForm = new FormRecord<FormControl<number>>({})
  private readonly componentValues = signal<Record<string, number>>({})

  protected readonly analysisSettings = toSignal(
    this.analysisForm.valueChanges.pipe(startWith(this.analysisForm.getRawValue())),
    {
      initialValue: this.analysisForm.getRawValue(),
    },
  )

  protected readonly selectedPreset = computed(() => {
    return this.presets.find((preset) => preset.id === this.activePresetId()) ?? this.presets[0]
  })

  protected readonly activeCircuit = computed(() => {
    return buildWorkingCircuit(this.selectedPreset(), this.componentValues())
  })

  protected readonly metrics = computed<readonly DigitalMetric[]>(() => {
    return calculateMetrics(this.activeCircuit())
  })

  protected readonly isSequentialPreset = computed(() => {
    return this.activeCircuit().analysisFocus === "sequential"
  })

  protected readonly sequentialStateSummary = computed<SequentialStateSummary | null>(() => {
    const circuit = this.activeCircuit()

    switch (circuit.id) {
      case "d-flip-flop": {
        const currentQ = getComponentValue(circuit, "q")
        const nextQ = getComponentValue(circuit, "d")

        return {
          title: "Edge-triggered capture",
          currentLabel: `Q=${currentQ}`,
          nextLabel: `Q(next)=${nextQ}`,
          detail: "The next rising edge captures D into Q after the modeled capture delay.",
        }
      }
      case "two-bit-counter": {
        const q0 = getComponentValue(circuit, "q0")
        const q1 = getComponentValue(circuit, "q1")
        const enable = getComponentValue(circuit, "enable")
        const currentCount = q1 * 2 + q0
        const nextCount = enable === 1 ? (currentCount + 1) % 4 : currentCount

        return {
          title: "Clocked state advance",
          currentLabel: `Count=${currentCount}`,
          nextLabel: `Count(next)=${nextCount}`,
          detail:
            enable === 1
              ? "Clock stepping advances the two-bit state by one enabled count."
              : "Enable is low, so stepping the clock holds the current two-bit state.",
        }
      }
      default:
        return null
    }
  })

  protected readonly waveformSamples = computed<readonly DigitalWaveformSample[]>(() => {
    const settings = this.analysisSettings()

    return generateWaveformSamples(
      this.activeCircuit(),
      settings.durationNs ?? 80,
      settings.sampleCount ?? 48,
    )
  })

  protected readonly waveformLanes = computed<readonly DigitalWaveformLane[]>(() => {
    return buildWaveformLanes(
      this.waveformSamples(),
      this.activeCircuit().waveform.signalOrder,
      WAVEFORM_WIDTH,
    )
  })

  protected readonly waveformHeight = computed(() => {
    return Math.max(this.waveformLanes().length * WAVEFORM_LANE_HEIGHT + WAVEFORM_PADDING * 2, 220)
  })

  protected readonly waveformGridLines = computed(() => {
    const laneHeight = this.waveformHeight() - WAVEFORM_PADDING * 2
    const sliceHeight =
      this.waveformLanes().length > 0
        ? laneHeight / this.waveformLanes().length
        : WAVEFORM_LANE_HEIGHT

    return this.waveformLanes().map((lane, index) => ({
      id: lane.signalId,
      y: WAVEFORM_PADDING + index * sliceHeight,
      midY: lane.rowTop + (lane.rowBottom - lane.rowTop) / 2,
    }))
  })

  protected readonly waveformSummary = computed(() => {
    const settings = this.analysisSettings()
    const signalOrder = this.activeCircuit().waveform.signalOrder
    const lastSample = this.waveformSamples().at(-1)
    const settledSignals = signalOrder
      .map((signalId) => `${signalId.toUpperCase()}=${lastSample?.signals[signalId] ?? 0}`)
      .join(", ")

    return `${signalOrder.length} tracked signals across ${settings.durationNs ?? 80} ns. Final state: ${settledSignals}.`
  })

  protected readonly parityPackMetadata = computed(() => {
    const parityPack = createDigitalParityPack()

    return {
      presetCount: parityPack.presets.length,
      fixtureCount: parityPack.fixtures.length,
      formatVersion: parityPack.formatVersion,
    }
  })

  protected readonly parityImportStatus = signal<ParityImportStatus>({
    tone: "neutral",
    summary: "Import a digital parity pack to verify current Phase 3 coverage.",
    detail:
      "The checker compares imported preset and fixture ids against the current digital preset library.",
    importedFormatVersion: null,
    importedPresetCount: null,
    importedFixtureCount: null,
    importedGeneratedAt: null,
    missingPresetIds: [],
    extraPresetIds: [],
    missingFixtureIds: [],
  })

  protected readonly rendererStatus = signal<RendererStatus>({
    preferred: "webgpu",
    active: "canvas2d",
    available: ["canvas2d"],
    summary: "Canvas seed renderer active while the digital WebGPU path is being introduced.",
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
          this.metrics()
          void this.syncCanvasPreview()
        },
        { injector: this.injector },
      )
    }
  }

  protected selectPreset(presetId: DigitalCircuitPreset["id"]): void {
    this.activePresetId.set(presetId)
  }

  protected trackByPreset(index: number, preset: DigitalCircuitPreset): string {
    return `${index}-${preset.id}`
  }

  protected trackByMetric(index: number, metric: DigitalMetric): string {
    return `${index}-${metric.label}`
  }

  protected trackByPrimitive(index: number, primitive: DigitalScenePrimitive): string {
    return `${index}-${primitive.id}`
  }

  protected trackByComponentId(index: number, component: { id: string }): string {
    return `${index}-${component.id}`
  }

  protected trackByWaveformLane(index: number, lane: DigitalWaveformLane): string {
    return `${index}-${lane.signalId}`
  }

  protected applyClockStep(): void {
    const sequentialUpdate = getSequentialStepValues(this.activeCircuit())

    if (!sequentialUpdate) {
      return
    }

    for (const [componentId, nextValue] of Object.entries(sequentialUpdate)) {
      if (nextValue !== undefined) {
        this.componentForm.controls[componentId]?.setValue(nextValue)
      }
    }
  }

  protected resetSequentialState(): void {
    if (!this.isSequentialPreset()) {
      return
    }

    for (const component of this.selectedPreset().components) {
      this.componentForm.controls[component.id]?.setValue(component.value)
    }
  }

  protected formatValue(value: number): string {
    if (Number.isInteger(value)) {
      return value.toFixed(0)
    }

    return value.toFixed(2)
  }

  protected downloadParityPack(): void {
    if (!this.isBrowser) {
      return
    }

    const parityPackJson = serializeDigitalParityPack(createDigitalParityPack())
    const blob = new Blob([parityPackJson], { type: "application/json" })
    const url = URL.createObjectURL(blob)
    const anchor = document.createElement("a")

    anchor.href = url
    anchor.download = "phase-3-digital-parity-pack.json"
    anchor.click()
    URL.revokeObjectURL(url)
  }

  protected async importParityPack(event: Event): Promise<void> {
    const input = event.target as HTMLInputElement | null
    const file = input?.files?.item(0) ?? null

    if (!file) {
      this.parityImportStatus.set({
        tone: "neutral",
        summary: "Select a parity pack to verify digital coverage.",
        detail: "Choose a JSON export from the Phase 3 workbench or a downstream handoff artifact.",
        importedFormatVersion: null,
        importedPresetCount: null,
        importedFixtureCount: null,
        importedGeneratedAt: null,
        missingPresetIds: [],
        extraPresetIds: [],
        missingFixtureIds: [],
      })
      return
    }

    try {
      const importedParityPack = parseDigitalParityPack(await file.text())
      const indexedParityPack = indexDigitalParityPack(importedParityPack)
      const currentPresetIds = this.presets.map((preset) => preset.id)
      const importedPresetIds = Array.from(indexedParityPack.presetsById.keys())
      const importedFixtureIds = Array.from(indexedParityPack.fixturesByPresetId.keys())
      const missingPresetIds = currentPresetIds.filter(
        (presetId) => !indexedParityPack.presetsById.has(presetId),
      )
      const extraPresetIds = importedPresetIds.filter(
        (presetId) => !currentPresetIds.includes(presetId),
      )
      const missingFixtureIds = currentPresetIds.filter(
        (presetId) => !indexedParityPack.fixturesByPresetId.has(presetId),
      )

      if (
        missingPresetIds.length === 0 &&
        extraPresetIds.length === 0 &&
        missingFixtureIds.length === 0
      ) {
        this.parityImportStatus.set({
          tone: "success",
          summary: "Imported parity pack matches the current Phase 3 digital preset library.",
          detail: `${importedPresetIds.length} presets and ${importedFixtureIds.length} fixtures are aligned for downstream handoff.`,
          importedFormatVersion: importedParityPack.formatVersion,
          importedPresetCount: importedParityPack.presets.length,
          importedFixtureCount: importedParityPack.fixtures.length,
          importedGeneratedAt: importedParityPack.generatedAt,
          missingPresetIds: [],
          extraPresetIds: [],
          missingFixtureIds: [],
        })
      } else {
        this.parityImportStatus.set({
          tone: "warning",
          summary:
            "Imported parity pack parsed, but its coverage differs from the current Phase 3 digital preset library.",
          detail:
            "Review the listed preset and fixture deltas before handing this artifact to downstream tooling.",
          importedFormatVersion: importedParityPack.formatVersion,
          importedPresetCount: importedParityPack.presets.length,
          importedFixtureCount: importedParityPack.fixtures.length,
          importedGeneratedAt: importedParityPack.generatedAt,
          missingPresetIds,
          extraPresetIds,
          missingFixtureIds,
        })
      }
    } catch (error) {
      this.parityImportStatus.set({
        tone: "error",
        summary: "Imported parity pack is invalid for Phase 3 digital consumption.",
        detail: error instanceof Error ? error.message : "Unknown parity-pack parsing failure.",
        importedFormatVersion: null,
        importedPresetCount: null,
        importedFixtureCount: null,
        importedGeneratedAt: null,
        missingPresetIds: [],
        extraPresetIds: [],
        missingFixtureIds: [],
      })
    } finally {
      if (input) {
        input.value = ""
      }
    }
  }

  private async syncCanvasPreview(): Promise<void> {
    if (!this.isBrowser) {
      return
    }

    const canvas = this.previewCanvas()?.nativeElement

    if (!canvas) {
      return
    }

    const status = await this.renderer.renderCircuit(canvas, this.activeCircuit())

    this.rendererStatus.set(status)
  }

  private syncComponentForm(preset: DigitalCircuitPreset): void {
    for (const controlName of Object.keys(this.componentForm.controls)) {
      this.componentForm.removeControl(controlName, { emitEvent: false })
    }

    for (const component of preset.components) {
      this.componentForm.addControl(
        component.id,
        new FormControl(component.value, {
          nonNullable: true,
          validators:
            component.unit === "MHz" ? [Validators.min(1)] : [Validators.min(0), Validators.max(1)],
        }),
        { emitEvent: false },
      )
    }
  }

  private readComponentValues(): Record<string, number> {
    const preset = this.selectedPreset()

    return preset.components.reduce<Record<string, number>>((values, component) => {
      values[component.id] =
        this.componentForm.controls[component.id]?.getRawValue() ?? component.value
      return values
    }, {})
  }
}

function extractComponentValues(preset: DigitalCircuitPreset): Record<string, number> {
  return preset.components.reduce<Record<string, number>>((values, component) => {
    values[component.id] = component.value
    return values
  }, {})
}

function getSequentialStepValues(
  preset: DigitalCircuitPreset,
): Partial<Record<string, number>> | null {
  switch (preset.id) {
    case "d-flip-flop":
      return {
        q: getComponentValue(preset, "d"),
      }
    case "two-bit-counter": {
      const q0 = getComponentValue(preset, "q0")
      const q1 = getComponentValue(preset, "q1")
      const enable = getComponentValue(preset, "enable")
      const currentCount = q1 * 2 + q0
      const nextCount = enable === 1 ? (currentCount + 1) % 4 : currentCount

      return {
        q0: nextCount % 2,
        q1: Math.floor(nextCount / 2) % 2,
      }
    }
    default:
      return null
  }
}

function getComponentValue(preset: DigitalCircuitPreset, componentId: string): number {
  return preset.components.find((component) => component.id === componentId)?.value ?? 0
}

function buildWaveformLanes(
  samples: readonly DigitalWaveformSample[],
  signalOrder: readonly string[],
  width: number,
): readonly DigitalWaveformLane[] {
  if (samples.length === 0 || signalOrder.length === 0) {
    return []
  }

  const lastTime = samples.at(-1)?.timeNs ?? 1

  return signalOrder.map((signalId, laneIndex) => {
    const rowTop = WAVEFORM_PADDING + laneIndex * WAVEFORM_LANE_HEIGHT
    const rowBottom = rowTop + WAVEFORM_LANE_HEIGHT
    const highY = rowTop + 12
    const lowY = rowBottom - 12
    const labelY = rowTop + 16
    let path = ""
    let previousY = 0

    samples.forEach((sample, index) => {
      const x = (sample.timeNs / lastTime) * width
      const signalValue = sample.signals[signalId] ?? 0
      const y = signalValue === 1 ? highY : lowY

      if (index === 0) {
        path = `M${x.toFixed(2)} ${y.toFixed(2)}`
        previousY = y
        return
      }

      path += ` H${x.toFixed(2)}`
      if (y !== previousY) {
        path += ` V${y.toFixed(2)}`
      }
      previousY = y
    })

    return {
      signalId,
      path,
      currentValue: samples.at(-1)?.signals[signalId] ?? 0,
      rowTop,
      rowBottom,
      highY,
      lowY,
      labelY,
    }
  })
}
