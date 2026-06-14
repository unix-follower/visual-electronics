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
  createAnalogParityPack,
  indexAnalogParityPack,
  parseAnalogParityPack,
  serializeAnalogParityPack,
} from "./analog-electronics.fixtures"
import {
  ANALOG_PRESETS,
  type AnalogCircuitPreset,
  buildWorkingCircuit,
  type AnalogMetric,
  type AnalogScenePrimitive,
  calculateMetrics,
  generateWaveformSamples,
  type RendererStatus,
  type WaveformSample,
} from "./analog-electronics.models"
import { AnalogRendererService } from "./analog-renderer.service"

interface AnalysisFormModel {
  readonly durationMs: FormControl<number>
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

@Component({
  selector: "app-analog-electronics-page",
  changeDetection: ChangeDetectionStrategy.OnPush,
  imports: [ReactiveFormsModule],
  templateUrl: "./analog-electronics.page.html",
  styleUrl: "./analog-electronics.page.css",
})
export class AnalogElectronicsPage {
  private readonly injector = inject(Injector)
  private readonly platformId = inject(PLATFORM_ID)
  private readonly renderer = inject(AnalogRendererService)
  private readonly isBrowser = isPlatformBrowser(this.platformId)

  protected readonly previewCanvas = viewChild<ElementRef<HTMLCanvasElement>>("previewCanvas")
  protected readonly presets = ANALOG_PRESETS
  protected readonly activePresetId = signal(ANALOG_PRESETS[0].id)
  protected readonly phaseProgress = 100
  protected readonly analysisForm = new FormGroup<AnalysisFormModel>({
    durationMs: new FormControl(18, {
      nonNullable: true,
      validators: [Validators.min(4), Validators.max(200)],
    }),
    sampleCount: new FormControl(160, {
      nonNullable: true,
      validators: [Validators.min(64), Validators.max(400)],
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

  protected readonly metrics = computed<readonly AnalogMetric[]>(() => {
    return calculateMetrics(this.activeCircuit())
  })

  protected readonly waveformSamples = computed<readonly WaveformSample[]>(() => {
    const settings = this.analysisSettings()

    return generateWaveformSamples(
      this.activeCircuit(),
      settings.durationMs ?? 18,
      settings.sampleCount ?? 160,
    )
  })

  protected readonly waveformPath = computed(() => {
    return buildWaveformPath(this.waveformSamples(), 620, 220)
  })

  protected readonly waveformSummary = computed(() => {
    const samples = this.waveformSamples()
    const min = Math.min(...samples.map((sample) => sample.value))
    const max = Math.max(...samples.map((sample) => sample.value))
    const last = samples.at(-1)?.value ?? 0

    return `Range ${this.formatValue(min)} to ${this.formatValue(max)}, settles near ${this.formatValue(last)}.`
  })
  protected readonly parityPackMetadata = computed(() => {
    const parityPack = createAnalogParityPack()

    return {
      presetCount: parityPack.presets.length,
      fixtureCount: parityPack.fixtures.length,
      formatVersion: parityPack.formatVersion,
    }
  })
  protected readonly parityImportStatus = signal<ParityImportStatus>({
    tone: "neutral",
    summary: "Import a parity pack to verify current Phase 1 coverage.",
    detail:
      "The checker compares imported preset and fixture ids against the current analog preset library.",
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
    summary: "Canvas seed renderer active while the WebGPU pipeline is being introduced.",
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

  protected selectPreset(presetId: AnalogCircuitPreset["id"]): void {
    this.activePresetId.set(presetId)
  }

  protected trackByPreset(index: number, preset: AnalogCircuitPreset): string {
    return `${index}-${preset.id}`
  }

  protected trackByMetric(index: number, metric: AnalogMetric): string {
    return `${index}-${metric.label}`
  }

  protected trackByPrimitive(index: number, primitive: AnalogScenePrimitive): string {
    return `${index}-${primitive.id}`
  }

  protected trackByComponentId(index: number, component: { id: string }): string {
    return `${index}-${component.id}`
  }

  protected formatValue(value: number): string {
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

  protected downloadParityPack(): void {
    if (!this.isBrowser) {
      return
    }

    const parityPackJson = serializeAnalogParityPack(createAnalogParityPack())
    const blob = new Blob([parityPackJson], { type: "application/json" })
    const url = URL.createObjectURL(blob)
    const anchor = document.createElement("a")

    anchor.href = url
    anchor.download = "phase-1-analog-parity-pack.json"
    anchor.click()
    URL.revokeObjectURL(url)
  }

  protected async importParityPack(event: Event): Promise<void> {
    const input = event.target as HTMLInputElement | null
    const file = input?.files?.item(0) ?? null

    if (!file) {
      this.parityImportStatus.set({
        tone: "neutral",
        summary: "Select a parity pack to verify coverage.",
        detail: "Choose a JSON export from the Phase 1 workbench or a downstream handoff artifact.",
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
      const importedParityPack = parseAnalogParityPack(await file.text())
      const indexedParityPack = indexAnalogParityPack(importedParityPack)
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
          summary: "Imported parity pack matches the current Phase 1 preset library.",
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
            "Imported parity pack parsed, but its coverage differs from the current Phase 1 preset library.",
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
        summary: "Imported parity pack is invalid for Phase 1 consumption.",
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

  private syncComponentForm(preset: AnalogCircuitPreset): void {
    for (const controlName of Object.keys(this.componentForm.controls)) {
      this.componentForm.removeControl(controlName, { emitEvent: false })
    }

    for (const component of preset.components) {
      this.componentForm.addControl(
        component.id,
        new FormControl(component.value, {
          nonNullable: true,
          validators: [Validators.min(component.kind === "op-amp" ? 0 : 0.000001)],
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

function extractComponentValues(preset: AnalogCircuitPreset): Record<string, number> {
  return preset.components.reduce<Record<string, number>>((values, component) => {
    values[component.id] = component.value
    return values
  }, {})
}

function buildWaveformPath(
  samples: readonly WaveformSample[],
  width: number,
  height: number,
): string {
  if (samples.length === 0) {
    return ""
  }

  const values = samples.map((sample) => sample.value)
  const min = Math.min(...values)
  const max = Math.max(...values)
  const span = Math.max(max - min, 0.0001)
  const lastTime = samples.at(-1)?.timeMs ?? 1

  return samples
    .map((sample, index) => {
      const x = (sample.timeMs / lastTime) * width
      const normalizedY = (sample.value - min) / span
      const y = height - normalizedY * height
      const command = index === 0 ? "M" : "L"

      return `${command}${x.toFixed(2)} ${y.toFixed(2)}`
    })
    .join(" ")
}
