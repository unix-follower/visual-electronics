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
  createMixedSignalParityPack,
  type MixedSignalParityFixture,
  indexMixedSignalParityPack,
  parseMixedSignalParityPack,
  serializeMixedSignalParityPack,
} from "./mixed-signal-electronics.fixtures"
import {
  MIXED_SIGNAL_PRESETS,
  buildWorkingCircuit,
  calculateMetrics,
  generateWaveformSamples,
  type MixedSignalCircuitPreset,
  type MixedSignalMetric,
  type MixedSignalScenePrimitive,
  type MixedSignalWaveformSample,
  type RendererStatus,
} from "./mixed-signal-electronics.models"
import { MixedSignalRendererService } from "./mixed-signal-renderer.service"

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
}

interface MixedSignalWaveformLane {
  readonly signalId: string
  readonly path: string
  readonly currentLabel: string
  readonly rowTop: number
  readonly rowBottom: number
  readonly highY: number
  readonly lowY: number
  readonly labelY: number
  readonly highLabel: string
  readonly lowLabel: string
}

interface MixedSignalCheckpointSignalRow {
  readonly id: string
  readonly signalId: string
  readonly expectedLabel: string
  readonly actualLabel: string
  readonly matchesFixture: boolean
}

interface MixedSignalCheckpointCard {
  readonly id: string
  readonly sampleIndex: number
  readonly timeUs: number
  readonly signalRows: readonly MixedSignalCheckpointSignalRow[]
  readonly mismatchedSignalCount: number
}

interface MixedSignalPresetAction {
  readonly id: string
  readonly label: string
  readonly detail: string
}

const WAVEFORM_WIDTH = 620
const WAVEFORM_LANE_HEIGHT = 52
const WAVEFORM_PADDING = 18
const PHASE5_PARITY_PACK = indexMixedSignalParityPack(createMixedSignalParityPack())

@Component({
  selector: "app-mixed-signal-electronics-page",
  changeDetection: ChangeDetectionStrategy.OnPush,
  imports: [ReactiveFormsModule],
  templateUrl: "./mixed-signal-electronics.page.html",
  styleUrl: "./mixed-signal-electronics.page.css",
})
export class MixedSignalElectronicsPage {
  private readonly injector = inject(Injector)
  private readonly platformId = inject(PLATFORM_ID)
  private readonly renderer = inject(MixedSignalRendererService)
  private readonly isBrowser = isPlatformBrowser(this.platformId)

  protected readonly previewCanvas = viewChild<ElementRef<HTMLCanvasElement>>("previewCanvas")
  protected readonly presets = MIXED_SIGNAL_PRESETS
  protected readonly activePresetId = signal(MIXED_SIGNAL_PRESETS[0].id)
  protected readonly phaseProgress = 100
  protected readonly analysisForm = new FormGroup<AnalysisFormModel>({
    durationUs: new FormControl(80, {
      nonNullable: true,
      validators: [Validators.min(10), Validators.max(8000)],
    }),
    sampleCount: new FormControl(48, {
      nonNullable: true,
      validators: [Validators.min(12), Validators.max(320)],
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

  protected readonly metrics = computed<readonly MixedSignalMetric[]>(() => {
    return calculateMetrics(this.activeCircuit())
  })

  protected readonly waveformSamples = computed<readonly MixedSignalWaveformSample[]>(() => {
    const settings = this.analysisSettings()

    return generateWaveformSamples(
      this.activeCircuit(),
      settings.durationUs ?? 80,
      settings.sampleCount ?? 48,
    )
  })

  protected readonly waveformLanes = computed<readonly MixedSignalWaveformLane[]>(() => {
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
      .map(
        (signalId) =>
          `${signalId.toUpperCase()}=${formatValue(lastSample?.signals[signalId] ?? 0)}`,
      )
      .join(", ")

    return `${signalOrder.length} tracked signals across ${settings.durationUs ?? 80} us. Final state: ${settledSignals}.`
  })

  protected readonly focusSummary = computed(() => {
    const circuit = this.activeCircuit()

    switch (circuit.analysisFocus) {
      case "threshold":
        return "Threshold comparison and hysteresis behavior are active for this preset."
      case "conversion":
        return "Conversion analysis is active with quantized code or reconstructed output voltage."
      case "timing":
        return "Timing analysis is active with mixed analog and digital lane tracking."
    }
  })

  protected readonly presetActions = computed<readonly MixedSignalPresetAction[]>(() => {
    return getPresetActions(this.activeCircuit())
  })

  protected readonly parityPackMetadata = computed(() => {
    const parityPack = PHASE5_PARITY_PACK.parityPack

    return {
      presetCount: parityPack.presets.length,
      fixtureCount: parityPack.fixtures.length,
      formatVersion: parityPack.formatVersion,
    }
  })

  protected readonly activeParityFixture = computed<MixedSignalParityFixture | null>(() => {
    return PHASE5_PARITY_PACK.fixturesByPresetId.get(this.activeCircuit().id) ?? null
  })

  protected readonly parityCheckpointCards = computed<readonly MixedSignalCheckpointCard[]>(() => {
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
          const expectedLabel = formatValue(expectedValue)
          const actualLabel = formatValue(actualValue)

          return {
            id: `${checkpoint.sampleIndex}-${signalId}`,
            signalId,
            expectedLabel,
            actualLabel,
            matchesFixture: areMixedSignalValuesEqual(expectedValue, actualValue),
          }
        },
      )

      return {
        id: `checkpoint-${checkpoint.sampleIndex}`,
        sampleIndex: checkpoint.sampleIndex,
        timeUs: sample?.timeUs ?? 0,
        signalRows,
        mismatchedSignalCount: signalRows.filter((row) => !row.matchesFixture).length,
      }
    })
  })

  protected readonly checkpointSummary = computed(() => {
    const cards = this.parityCheckpointCards()
    const mismatchCount = cards.reduce((total, card) => total + card.mismatchedSignalCount, 0)

    if (cards.length === 0) {
      return "No parity fixture is available for this preset yet."
    }

    if (mismatchCount === 0) {
      return `${cards.length} reference checkpoints currently match the authored Phase 5 fixture.`
    }

    return `${cards.length} reference checkpoints are available; ${mismatchCount} signal comparisons currently diverge from the authored fixture.`
  })

  protected readonly parityImportStatus = signal<ParityImportStatus>({
    tone: "neutral",
    summary: "Import a mixed-signal parity pack to verify current Phase 5 coverage.",
    detail:
      "The checker compares imported preset and fixture ids against the current mixed-signal preset library.",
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
    summary: "Canvas fallback is active while the Phase 5 mixed-signal WebGPU path loads.",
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

  protected selectPreset(presetId: MixedSignalCircuitPreset["id"]): void {
    this.activePresetId.set(presetId)
  }

  protected trackByPreset(index: number, preset: MixedSignalCircuitPreset): string {
    return `${index}-${preset.id}`
  }

  protected trackByMetric(index: number, metric: MixedSignalMetric): string {
    return `${index}-${metric.label}`
  }

  protected trackByPrimitive(index: number, primitive: MixedSignalScenePrimitive): string {
    return `${index}-${primitive.id}`
  }

  protected trackByComponentId(index: number, component: { id: string }): string {
    return `${index}-${component.id}`
  }

  protected trackByWaveformLane(index: number, lane: MixedSignalWaveformLane): string {
    return `${index}-${lane.signalId}`
  }

  protected formatValue(value: number): string {
    return formatValue(value)
  }

  protected applyPresetAction(actionId: string): void {
    const updates = getPresetActionUpdates(this.activeCircuit(), actionId)

    this.applyComponentUpdates(updates)
  }

  protected resetPresetValues(): void {
    const preset = this.selectedPreset()

    this.applyComponentUpdates(
      preset.components.reduce<Record<string, number>>((values, component) => {
        values[component.id] = component.value
        return values
      }, {}),
    )
  }

  protected downloadParityPack(): void {
    if (!this.isBrowser) {
      return
    }

    const parityPackJson = serializeMixedSignalParityPack(createMixedSignalParityPack())
    const blob = new Blob([parityPackJson], { type: "application/json" })
    const url = URL.createObjectURL(blob)
    const anchor = document.createElement("a")

    anchor.href = url
    anchor.download = "phase-5-mixed-signal-parity-pack.json"
    anchor.click()
    URL.revokeObjectURL(url)
  }

  protected async importParityPack(event: Event): Promise<void> {
    const input = event.target as HTMLInputElement | null
    const file = input?.files?.item(0) ?? null

    if (!file) {
      this.parityImportStatus.set({
        tone: "neutral",
        summary: "Select a parity pack to verify mixed-signal coverage.",
        detail: "Choose a JSON export from the Phase 5 workbench or a downstream handoff artifact.",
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
      const importedParityPack = parseMixedSignalParityPack(await file.text())
      const indexedParityPack = indexMixedSignalParityPack(importedParityPack)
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
          summary: "Imported parity pack matches the current Phase 5 mixed-signal preset library.",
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
            "Imported parity pack parsed, but its coverage differs from the current Phase 5 mixed-signal preset library.",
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
        summary: "Imported parity pack is invalid for Phase 5 mixed-signal consumption.",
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

  private syncComponentForm(preset: MixedSignalCircuitPreset): void {
    for (const controlName of Object.keys(this.componentForm.controls)) {
      this.componentForm.removeControl(controlName, { emitEvent: false })
    }

    for (const component of preset.components) {
      this.componentForm.addControl(
        component.id,
        new FormControl(component.value, {
          nonNullable: true,
          validators: getValidatorsForComponent(component),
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

  private applyComponentUpdates(componentUpdates: Partial<Record<string, number>>): void {
    for (const [componentId, value] of Object.entries(componentUpdates)) {
      if (value !== undefined) {
        this.componentForm.controls[componentId]?.setValue(value)
      }
    }
  }
}

function extractComponentValues(preset: MixedSignalCircuitPreset): Record<string, number> {
  return preset.components.reduce<Record<string, number>>((values, component) => {
    values[component.id] = component.value
    return values
  }, {})
}

function getValidatorsForComponent(component: MixedSignalCircuitPreset["components"][number]) {
  switch (component.unit) {
    case "bit":
    case "state":
      return [Validators.min(0), Validators.max(1)]
    case "V":
      return [Validators.min(0), Validators.max(5)]
    default:
      return [Validators.min(0)]
  }
}

function getPresetActions(preset: MixedSignalCircuitPreset): readonly MixedSignalPresetAction[] {
  switch (preset.id) {
    case "comparator-threshold":
      return [
        {
          id: "raise-threshold-margin",
          label: "Raise threshold margin",
          detail: "Increase Vin above the reference to create stronger comparator overdrive.",
        },
        {
          id: "force-threshold-fall",
          label: "Force below threshold",
          detail: "Move Vin below Vref to flip the digital output low.",
        },
      ]
    case "schmitt-trigger":
      return [
        {
          id: "trip-high-window",
          label: "Trip upper window",
          detail: "Push Vin above the upper threshold to assert the hysteretic output.",
        },
        {
          id: "hold-inside-window",
          label: "Hold in hysteresis band",
          detail: "Place Vin between thresholds so the output keeps its current state.",
        },
      ]
    case "adc-sampling":
      return [
        {
          id: "sample-high-code",
          label: "Sample high code",
          detail: "Drive the input near full-scale to quantize to a higher output code.",
        },
        {
          id: "sample-low-code",
          label: "Sample low code",
          detail: "Drop the input near ground to quantize to a lower output code.",
        },
      ]
    case "dac-reconstruction":
      return [
        {
          id: "reconstruct-midscale",
          label: "Reconstruct midscale",
          detail: "Apply a centered code word to synthesize a midscale analog output.",
        },
        {
          id: "reconstruct-fullscale",
          label: "Reconstruct full-scale",
          detail: "Drive all DAC bits high to synthesize the largest output voltage.",
        },
      ]
    case "555-astable":
      return [
        {
          id: "faster-oscillator",
          label: "Faster oscillator",
          detail: "Reduce the RC time constant to raise oscillation frequency.",
        },
        {
          id: "wider-duty-cycle",
          label: "Wider duty cycle",
          detail: "Increase Ra to stretch the high interval relative to the low interval.",
        },
      ]
    case "simple-pll":
      return [
        {
          id: "pull-toward-lock",
          label: "Pull toward lock",
          detail: "Move the free-running VCO close to the reference and assert lock.",
        },
        {
          id: "increase-frequency-error",
          label: "Increase frequency error",
          detail: "Push the free-running VCO away from the reference to reopen loop error.",
        },
      ]
    default:
      return []
  }
}

function getPresetActionUpdates(
  preset: MixedSignalCircuitPreset,
  actionId: string,
): Partial<Record<string, number>> {
  switch (preset.id) {
    case "comparator-threshold":
      switch (actionId) {
        case "raise-threshold-margin":
          return {
            vin: 4.2,
            vref: 2.4,
          }
        case "force-threshold-fall":
          return {
            vin: 1.1,
            vref: 2.8,
          }
        default:
          return {}
      }
    case "schmitt-trigger":
      switch (actionId) {
        case "trip-high-window":
          return {
            vin: 2.4,
            vlow: 1.2,
            vhigh: 2,
            q: 1,
          }
        case "hold-inside-window":
          return {
            vin: 1.6,
            vlow: 1.2,
            vhigh: 2,
            q: 1,
          }
        default:
          return {}
      }
    case "adc-sampling":
      switch (actionId) {
        case "sample-high-code":
          return {
            vin: 4.4,
            vref: 5,
            fs: 2.5,
          }
        case "sample-low-code":
          return {
            vin: 0.6,
            vref: 5,
            fs: 1.5,
          }
        default:
          return {}
      }
    case "dac-reconstruction":
      switch (actionId) {
        case "reconstruct-midscale":
          return {
            b2: 1,
            b1: 0,
            b0: 0,
            vref: 5,
          }
        case "reconstruct-fullscale":
          return {
            b2: 1,
            b1: 1,
            b0: 1,
            vref: 5,
          }
        default:
          return {}
      }
    case "555-astable":
      switch (actionId) {
        case "faster-oscillator":
          return {
            ra: 680,
            rb: 1200,
            c1: 0.68,
          }
        case "wider-duty-cycle":
          return {
            ra: 1800,
            rb: 2200,
            c1: 1,
          }
        default:
          return {}
      }
    case "simple-pll":
      switch (actionId) {
        case "pull-toward-lock":
          return {
            fin: 100,
            fvco: 99.5,
            lock: 1,
          }
        case "increase-frequency-error":
          return {
            fin: 100,
            fvco: 84,
            lock: 0,
          }
        default:
          return {}
      }
    default:
      return {}
  }
}

function buildWaveformLanes(
  samples: readonly MixedSignalWaveformSample[],
  signalOrder: readonly string[],
  width: number,
): readonly MixedSignalWaveformLane[] {
  if (samples.length === 0 || signalOrder.length === 0) {
    return []
  }

  const lastTime = samples.at(-1)?.timeUs ?? 1

  return signalOrder.map((signalId, laneIndex) => {
    const rowTop = WAVEFORM_PADDING + laneIndex * WAVEFORM_LANE_HEIGHT
    const rowBottom = rowTop + WAVEFORM_LANE_HEIGHT
    const highY = rowTop + 12
    const lowY = rowBottom - 12
    const labelY = rowTop + 16
    const values = samples.map((sample) => sample.signals[signalId] ?? 0)
    const minValue = Math.min(...values)
    const maxValue = Math.max(...values)
    const span = Math.max(maxValue - minValue, 0.0001)
    let path = ""

    samples.forEach((sample, index) => {
      const x = (sample.timeUs / lastTime) * width
      const value = sample.signals[signalId] ?? 0
      const normalized = (value - minValue) / span
      const y = lowY - normalized * (lowY - highY)

      path += index === 0 ? `M${x.toFixed(2)} ${y.toFixed(2)}` : ` L${x.toFixed(2)} ${y.toFixed(2)}`
    })

    return {
      signalId,
      path,
      currentLabel: formatValue(samples.at(-1)?.signals[signalId] ?? 0),
      rowTop,
      rowBottom,
      highY,
      lowY,
      labelY,
      highLabel: formatValue(maxValue),
      lowLabel: formatValue(minValue),
    }
  })
}

function formatValue(value: number): string {
  if (Number.isInteger(value)) {
    return value.toFixed(0)
  }

  if (Math.abs(value) >= 100) {
    return value.toFixed(1)
  }

  return value.toFixed(2)
}

function areMixedSignalValuesEqual(expectedValue: number, actualValue: number): boolean {
  return Math.abs(expectedValue - actualValue) < 0.001
}
