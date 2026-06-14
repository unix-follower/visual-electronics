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
import { CommonModule, isPlatformBrowser } from "@angular/common"
import { toSignal } from "@angular/core/rxjs-interop"
import { FormControl, FormGroup, ReactiveFormsModule, Validators } from "@angular/forms"
import { startWith } from "rxjs"

import {
  createSemiconductorMicroelectronicsParityPack,
  indexSemiconductorMicroelectronicsParityPack,
  parseSemiconductorMicroelectronicsParityPack,
  serializeSemiconductorMicroelectronicsParityPack,
} from "./semiconductor-microelectronics.fixtures"
import {
  SEMICONDUCTOR_MICROELECTRONICS_PRESETS,
  buildWorkingCircuit,
  calculateMetrics,
  generateWaveformSamples,
  type RendererStatus,
  type SemiconductorMetric,
} from "./semiconductor-microelectronics.models"
import { SemiconductorMicroelectronicsRendererService } from "./semiconductor-microelectronics-renderer.service"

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

interface AnalysisFormModel {
  readonly durationMs: FormControl<number>
  readonly sampleCount: FormControl<number>
}

interface SemiconductorCheckpointSignalRow {
  readonly id: string
  readonly signalId: string
  readonly expectedLabel: string
  readonly actualLabel: string
  readonly matchesFixture: boolean
}

interface SemiconductorCheckpointCard {
  readonly id: string
  readonly sampleIndex: number
  readonly timeMs: number
  readonly mismatchedSignalCount: number
  readonly signalRows: readonly SemiconductorCheckpointSignalRow[]
}

interface SemiconductorPresetAction {
  readonly id: string
  readonly label: string
  readonly detail: string
  readonly overrides: Readonly<Record<string, number>>
}

interface SemiconductorWaveformLane {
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

const WAVEFORM_WIDTH = 620
const WAVEFORM_LANE_HEIGHT = 58
const WAVEFORM_PADDING = 18
const PHASE15_PARITY_PACK = indexSemiconductorMicroelectronicsParityPack(
  createSemiconductorMicroelectronicsParityPack(),
)
const SEMICONDUCTOR_PRESET_ACTIONS: Readonly<Record<string, readonly SemiconductorPresetAction[]>> =
  {
    "silicon-diode-forward-bias": [
      {
        id: "higher-drive",
        label: "Raise source drive",
        detail: "Increase source headroom to move farther into forward conduction.",
        overrides: { sourceVoltage: 1.05 },
      },
      {
        id: "hotter-junction",
        label: "Heat the junction",
        detail: "Increase thermal slope to inspect dynamic-resistance sensitivity.",
        overrides: { thermalSlope: 31 },
      },
    ],
    "bjt-bias-network": [
      {
        id: "raise-base-bias",
        label: "Raise base bias",
        detail: "Push the emitter operating point upward and watch collector headroom tighten.",
        overrides: { baseBias: 2.35 },
      },
      {
        id: "more-degeneration",
        label: "Increase emitter degeneration",
        detail: "Increase emitter resistance to trade gain for stability.",
        overrides: { emitterResistance: 1.1 },
      },
    ],
    "mosfet-gate-drive-cell": [
      {
        id: "stronger-gate-drive",
        label: "Strengthen gate drive",
        detail: "Increase gate overdrive to reduce conduction loss and improve utilization.",
        overrides: { gateDrive: 10.5 },
      },
      {
        id: "heavier-load",
        label: "Apply a heavier load",
        detail: "Raise load current to inspect drain drop and loss growth.",
        overrides: { loadCurrent: 5.1 },
      },
    ],
    "common-emitter-amplifier": [
      {
        id: "increase-gm",
        label: "Increase transconductance",
        detail: "Raise gm to increase gain magnitude and output swing.",
        overrides: { transconductance: 42 },
      },
      {
        id: "more-bias-current",
        label: "Increase quiescent current",
        detail: "Trade collector headroom for a stronger linear operating point.",
        overrides: { quiescentCurrent: 1.9 },
      },
    ],
  }

@Component({
  selector: "app-semiconductor-microelectronics-page",
  changeDetection: ChangeDetectionStrategy.OnPush,
  imports: [CommonModule, ReactiveFormsModule],
  templateUrl: "./semiconductor-microelectronics.page.html",
  styleUrl: "./semiconductor-microelectronics.page.css",
})
export class SemiconductorMicroelectronicsPage {
  private readonly injector = inject(Injector)
  private readonly platformId = inject(PLATFORM_ID)
  private readonly renderer = inject(SemiconductorMicroelectronicsRendererService)
  private readonly isBrowser = isPlatformBrowser(this.platformId)

  protected readonly previewCanvas = viewChild<ElementRef<HTMLCanvasElement>>("previewCanvas")
  protected readonly presets = SEMICONDUCTOR_MICROELECTRONICS_PRESETS
  protected readonly phaseProgress = 28
  protected readonly rendererStatus: RendererStatus = this.renderer.getRendererStatus()
  protected readonly activePresetId = signal(SEMICONDUCTOR_MICROELECTRONICS_PRESETS[0].id)
  protected readonly analysisForm = new FormGroup<AnalysisFormModel>({
    durationMs: new FormControl(6000, {
      nonNullable: true,
      validators: [Validators.min(500), Validators.max(20000)],
    }),
    sampleCount: new FormControl(9, {
      nonNullable: true,
      validators: [Validators.min(5), Validators.max(65)],
    }),
  })
  private readonly componentValues = signal<Record<string, number>>({})
  protected readonly parityPack = createSemiconductorMicroelectronicsParityPack()
  protected readonly parityPackJson = serializeSemiconductorMicroelectronicsParityPack(
    this.parityPack,
  )
  protected readonly parityImportStatus = signal<ParityImportStatus>({
    tone: "neutral",
    summary: "Import a semiconductor parity pack to verify current Phase 15 coverage.",
    detail:
      "The checker compares imported preset and fixture ids against the current semiconductor preset library.",
    importedFormatVersion: null,
    importedPresetCount: null,
    importedFixtureCount: null,
    importedGeneratedAt: null,
    missingPresetIds: [],
    extraPresetIds: [],
    missingFixtureIds: [],
    extraFixtureIds: [],
  })
  protected readonly analysisSettings = toSignal(
    this.analysisForm.valueChanges.pipe(startWith(this.analysisForm.getRawValue())),
    {
      initialValue: this.analysisForm.getRawValue(),
    },
  )

  protected readonly activePreset = computed(() => {
    const presetId = this.activePresetId()
    return this.presets.find((preset) => preset.id === presetId) ?? this.presets[0]
  })
  protected readonly workingPreset = computed(() =>
    buildWorkingCircuit(this.activePreset(), this.componentValues()),
  )
  protected readonly metrics = computed<readonly SemiconductorMetric[]>(() =>
    calculateMetrics(this.workingPreset()),
  )
  protected readonly waveformSamples = computed(() => {
    const settings = this.analysisSettings()
    return generateWaveformSamples(
      this.workingPreset(),
      settings.durationMs ?? 6000,
      settings.sampleCount ?? 9,
    )
  })
  protected readonly waveformLanes = computed<readonly SemiconductorWaveformLane[]>(() =>
    buildWaveformLanes(
      this.waveformSamples(),
      this.workingPreset().waveform.signalOrder,
      WAVEFORM_WIDTH,
    ),
  )
  protected readonly waveformHeight = computed(() =>
    Math.max(this.waveformLanes().length * WAVEFORM_LANE_HEIGHT + WAVEFORM_PADDING * 2, 240),
  )
  protected readonly waveformGridLines = computed(() =>
    this.waveformLanes().map((lane) => ({
      id: lane.signalId,
      y: lane.rowTop,
      midY: lane.rowTop + (lane.rowBottom - lane.rowTop) / 2,
    })),
  )
  protected readonly waveformSummary = computed(() => {
    const finalSample = this.waveformSamples().at(-1)
    const signalSummary = this.workingPreset()
      .waveform.signalOrder.map(
        (signalId) => `${signalId}=${formatValue(finalSample?.signals[signalId] ?? 0)}`,
      )
      .join(", ")

    return `${this.waveformSamples().length} samples across ${formatValue(this.analysisSettings().durationMs ?? 6000)} ms. Final snapshot: ${signalSummary}.`
  })
  protected readonly finalSignalSummary = computed(() => {
    const signalId =
      this.workingPreset().waveform.signalOrder[1] ??
      this.workingPreset().waveform.signalOrder[0] ??
      "signal"
    return `${formatValue(this.finalSignalValue(signalId))} ${signalId}`
  })
  protected readonly presetActions = computed<readonly SemiconductorPresetAction[]>(
    () => SEMICONDUCTOR_PRESET_ACTIONS[this.activePreset().id] ?? [],
  )
  protected readonly activeParityFixture = computed(
    () => PHASE15_PARITY_PACK.fixturesByPresetId.get(this.workingPreset().id) ?? null,
  )
  protected readonly parityCheckpointCards = computed<readonly SemiconductorCheckpointCard[]>(
    () => {
      const fixture = this.activeParityFixture()

      if (!fixture) {
        return []
      }

      const samples = generateWaveformSamples(
        this.workingPreset(),
        fixture.waveformDurationMs,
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
              matchesFixture: areValuesEqual(expectedValue, actualValue),
            }
          },
        )

        return {
          id: `checkpoint-${checkpoint.sampleIndex}`,
          sampleIndex: checkpoint.sampleIndex,
          timeMs: sample?.timeMs ?? 0,
          mismatchedSignalCount: signalRows.filter((row) => !row.matchesFixture).length,
          signalRows,
        }
      })
    },
  )
  protected readonly checkpointSummary = computed(() => {
    const cards = this.parityCheckpointCards()
    const mismatchCount = cards.reduce((total, card) => total + card.mismatchedSignalCount, 0)

    if (cards.length === 0) {
      return "No authored Phase 15 fixture is currently available for this preset."
    }

    if (mismatchCount === 0) {
      return `${cards.length} reference checkpoints currently match the authored Phase 15 fixture.`
    }

    return `${cards.length} reference checkpoints are available; ${mismatchCount} signal comparisons currently diverge.`
  })
  protected readonly activeComponentValues = computed(() => {
    const values = new Map(
      this.workingPreset().components.map((component) => [component.id, component.value]),
    )
    return values
  })

  constructor() {
    effect(
      () => {
        this.activePreset()
        this.componentValues.set({})
      },
      { injector: this.injector },
    )

    effect(
      () => {
        const canvasRef = this.previewCanvas()
        const preset = this.workingPreset()
        if (!this.isBrowser || !canvasRef) {
          return
        }

        this.renderer.renderSemiconductorDiagram(canvasRef.nativeElement, preset)
      },
      { injector: this.injector },
    )
  }

  protected selectPreset(presetId: string): void {
    this.activePresetId.set(presetId)
  }

  protected resetPresetValues(): void {
    this.componentValues.set({})
  }

  protected applyPresetAction(actionId: string): void {
    const action = this.presetActions().find((candidate) => candidate.id === actionId)

    if (!action) {
      return
    }

    this.componentValues.update((current) => ({
      ...current,
      ...action.overrides,
    }))
  }

  protected updateComponent(componentId: string, event: Event): void {
    const target = event.target as HTMLInputElement
    const value = Number(target.value)

    this.componentValues.update((current) => ({
      ...current,
      [componentId]: Number.isFinite(value) ? value : (current[componentId] ?? 0),
    }))
  }

  protected componentValue(componentId: string): number {
    return this.activeComponentValues().get(componentId) ?? 0
  }

  protected downloadParityPack(): void {
    if (!this.isBrowser) {
      return
    }

    const blob = new Blob([this.parityPackJson], { type: "application/json" })
    const url = URL.createObjectURL(blob)
    const anchor = document.createElement("a")

    anchor.href = url
    anchor.download = "phase-15-semiconductor-microelectronics-parity-pack.json"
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
      const importedParityPack = parseSemiconductorMicroelectronicsParityPack(await file.text())
      const importedIndex = indexSemiconductorMicroelectronicsParityPack(importedParityPack)
      const localPresetIds = collectIds(PHASE15_PARITY_PACK.presetsById.keys())
      const localFixtureIds = collectIds(PHASE15_PARITY_PACK.fixturesByPresetId.keys())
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
          ? "Imported parity pack parsed, but its coverage differs from the current Phase 15 preset library."
          : "Imported parity pack matches the current Phase 15 preset library.",
        detail: hasCoverageDelta
          ? "Review the listed preset and fixture deltas before using this artifact for downstream parity work."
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

  protected formatValue(value: number): string {
    return formatValue(value)
  }

  protected finalSignalValue(signalId: string): number {
    return this.waveformSamples()[this.waveformSamples().length - 1]?.signals[signalId] ?? 0
  }
}

const collectIds = (ids: Iterable<string>): string[] =>
  Array.from(ids).sort((left, right) => left.localeCompare(right))

const buildWaveformLanes = (
  samples: readonly {
    readonly timeMs: number
    readonly signals: Readonly<Record<string, number>>
  }[],
  signalOrder: readonly string[],
  width: number,
): readonly SemiconductorWaveformLane[] => {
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

const areValuesEqual = (left: number, right: number): boolean =>
  Number(left.toFixed(3)) === Number(right.toFixed(3))

const mapValue = (value: number, min: number, max: number, lowY: number, highY: number): number => {
  if (Math.abs(max - min) < 0.000001) {
    return (lowY + highY) / 2
  }

  const normalized = (value - min) / (max - min)
  return lowY - normalized * (lowY - highY)
}

const formatValue = (value: number): string =>
  value
    .toFixed(Math.abs(value) >= 10 ? 1 : 3)
    .replace(/\.0+$/, "")
    .replace(/(\.\d*[1-9])0+$/, "$1")
