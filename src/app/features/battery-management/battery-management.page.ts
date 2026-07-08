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
  untracked,
  viewChild,
} from "@angular/core"
import { isPlatformBrowser } from "@angular/common"
import { toSignal } from "@angular/core/rxjs-interop"
import { FormControl, FormGroup, FormRecord, ReactiveFormsModule, Validators } from "@angular/forms"
import { startWith } from "rxjs"

import {
  type BatteryParityFixture,
  createBatteryManagementParityPack,
  indexBatteryManagementParityPack,
  parseBatteryManagementParityPack,
  serializeBatteryManagementParityPack,
} from "./battery-management.fixtures"
import {
  BATTERY_MANAGEMENT_PRESETS,
  buildWorkingCircuit,
  calculateMetrics,
  generateWaveformSamples,
  type BatteryManagementPreset,
  type BatteryMetric,
  type BatteryWaveformSample,
  type RendererStatus,
} from "./battery-management.models"
import { BatteryRendererService } from "./battery-renderer.service"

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
  readonly extraFixtureIds: readonly string[]
}

interface BatteryWaveformLane {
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

interface BatteryPresetAction {
  readonly id: string
  readonly label: string
  readonly detail: string
  readonly overrides: Readonly<Record<string, number>>
}

interface BatteryCheckpointSignalRow {
  readonly id: string
  readonly signalId: string
  readonly expectedLabel: string
  readonly actualLabel: string
  readonly matchesFixture: boolean
}

interface BatteryCheckpointCard {
  readonly id: string
  readonly sampleIndex: number
  readonly timeMs: number
  readonly mismatchedSignalCount: number
  readonly signalRows: readonly BatteryCheckpointSignalRow[]
}

const WAVEFORM_WIDTH = 620
const WAVEFORM_LANE_HEIGHT = 58
const WAVEFORM_PADDING = 18
const PHASE11_PARITY_PACK = indexBatteryManagementParityPack(createBatteryManagementParityPack())
const BATTERY_PRESET_ACTIONS: Readonly<Record<string, readonly BatteryPresetAction[]>> = {
  "cell-monitoring-baseline": [
    {
      id: "load-step",
      label: "Apply a load step",
      detail: "Raise pack current to 26 A and inspect shunt drop plus power growth.",
      overrides: { packCurrent: 26 },
    },
    {
      id: "cell-spread-alert",
      label: "Widen cell spread",
      detail: "Drop Cell 3 to 3.81 V to simulate a balancing alert condition.",
      overrides: { cell3: 3.81 },
    },
  ],
  "passive-balancing-pack": [
    {
      id: "bleed-escalation",
      label: "Increase bleed current",
      detail: "Raise bleed current to 0.35 A to study balancing power and heat.",
      overrides: { bleedCurrent: 0.35 },
    },
    {
      id: "top-of-charge",
      label: "Push top-of-charge spread",
      detail: "Lift the high cell to 4.21 V while the low cell stays near 4.02 V.",
      overrides: { cellHigh: 4.21, cellLow: 4.02 },
    },
  ],
  "active-balancing-transfer": [
    {
      id: "faster-transfer",
      label: "Increase transfer current",
      detail: "Raise transfer current to 1.6 A to inspect equalization speed.",
      overrides: { transferCurrent: 1.6 },
    },
    {
      id: "efficiency-dip",
      label: "Reduce transfer efficiency",
      detail: "Drop efficiency to 91% and inspect how much power is lost in the transfer path.",
      overrides: { transferEfficiency: 91 },
    },
  ],
  "pack-protection-trip": [
    {
      id: "fault-surge",
      label: "Deepen the fault surge",
      detail: "Push fault current to 165 A to inspect margin collapse and switch loss.",
      overrides: { packCurrent: 165 },
    },
    {
      id: "hot-switch-stack",
      label: "Heat the switch stack",
      detail: "Raise MOSFET temperature to 93 degC to shrink thermal headroom.",
      overrides: { mosfetTemp: 93 },
    },
  ],
  "soc-estimation-drive-cycle": [
    {
      id: "hill-climb",
      label: "Apply a hill-climb load",
      detail: "Raise drive current to 58 A and inspect the runtime reduction.",
      overrides: { driveCurrent: 58 },
    },
    {
      id: "low-soc-window",
      label: "Drop into a low-SOC window",
      detail: "Reduce estimated SOC to 42% to inspect remaining charge and energy.",
      overrides: { soc: 42 },
    },
  ],
  "thermal-derating-charge": [
    {
      id: "airflow-boost",
      label: "Boost cooling airflow",
      detail: "Increase airflow assist to 58% to recover thermal margin and current limit.",
      overrides: { airflow: 58 },
    },
    {
      id: "hot-pack-charge",
      label: "Charge a hotter pack",
      detail: "Raise pack temperature to 51 degC to inspect stronger derating.",
      overrides: { packTemp: 51 },
    },
  ],
}

@Component({
  selector: "app-battery-management-page",
  changeDetection: ChangeDetectionStrategy.OnPush,
  imports: [ReactiveFormsModule],
  templateUrl: "./battery-management.page.html",
  styleUrl: "./battery-management.page.css",
})
export class BatteryManagementPage {
  private readonly injector = inject(Injector)
  private readonly platformId = inject(PLATFORM_ID)
  private readonly renderer = inject(BatteryRendererService)
  private readonly isBrowser = isPlatformBrowser(this.platformId)

  protected readonly previewCanvas = viewChild<ElementRef<HTMLCanvasElement>>("previewCanvas")
  protected readonly presets = BATTERY_MANAGEMENT_PRESETS
  protected readonly phaseProgress = 100
  protected readonly activePresetId = signal(BATTERY_MANAGEMENT_PRESETS[0].id)
  protected readonly analysisForm = new FormGroup<AnalysisFormModel>({
    durationMs: new FormControl(40, {
      nonNullable: true,
      validators: [Validators.min(10), Validators.max(120000)],
    }),
    sampleCount: new FormControl(9, {
      nonNullable: true,
      validators: [Validators.min(5), Validators.max(65)],
    }),
  })
  protected readonly componentForm = new FormRecord<FormControl<number>>({})
  private readonly componentValues = signal<Record<string, number>>({})
  protected readonly parityPack = createBatteryManagementParityPack()
  protected readonly parityImportStatus = signal<ParityImportStatus>({
    tone: "neutral",
    summary: "Import a battery-management parity pack to verify current Phase 11 coverage.",
    detail:
      "The checker compares imported preset and fixture ids against the current battery-management preset library.",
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
    summary: "Canvas fallback active while the Battery Management workbench is loading.",
  })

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

  protected readonly metrics = computed<readonly BatteryMetric[]>(() => {
    return calculateMetrics(this.activeCircuit())
  })

  protected readonly waveformSamples = computed<readonly BatteryWaveformSample[]>(() => {
    const settings = this.analysisSettings()
    return generateWaveformSamples(
      this.activeCircuit(),
      settings.durationMs ?? 40,
      settings.sampleCount ?? 9,
    )
  })

  protected readonly waveformLanes = computed<readonly BatteryWaveformLane[]>(() => {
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
    const finalSample = this.waveformSamples().at(-1)
    const signalSummary = this.activeCircuit()
      .waveform.signalOrder.map(
        (signalId) => `${signalId}=${formatValue(finalSample?.signals[signalId] ?? 0)}`,
      )
      .join(", ")

    return `${this.waveformSamples().length} samples across ${formatValue(this.analysisSettings().durationMs ?? 40)} ms. Final snapshot: ${signalSummary}.`
  })

  protected readonly presetActions = computed<readonly BatteryPresetAction[]>(() => {
    return BATTERY_PRESET_ACTIONS[this.activeCircuit().id] ?? []
  })

  protected readonly activeParityFixture = computed<BatteryParityFixture | null>(() => {
    return PHASE11_PARITY_PACK.fixturesByPresetId.get(this.activeCircuit().id) ?? null
  })

  protected readonly parityCheckpointCards = computed<readonly BatteryCheckpointCard[]>(() => {
    const fixture = this.activeParityFixture()

    if (!fixture) {
      return []
    }

    const samples = generateWaveformSamples(
      this.activeCircuit(),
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
            matchesFixture: areBatteryValuesEqual(expectedValue, actualValue),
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
  })

  protected readonly checkpointSummary = computed(() => {
    const cards = this.parityCheckpointCards()
    const mismatchCount = cards.reduce((total, card) => total + card.mismatchedSignalCount, 0)

    if (cards.length === 0) {
      return "No authored Phase 11 fixture is currently available for this preset."
    }

    if (mismatchCount === 0) {
      return `${cards.length} reference checkpoints currently match the authored Phase 11 fixture.`
    }

    return `${cards.length} reference checkpoints are available; ${mismatchCount} signal comparisons currently diverge.`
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

  protected selectPreset(presetId: BatteryManagementPreset["id"]): void {
    this.activePresetId.set(presetId)
  }

  protected resetPresetValues(): void {
    const preset = this.selectedPreset()
    this.componentValues.set(extractComponentValues(preset))
    this.syncComponentForm(preset)
  }

  protected updateComponentValue(componentId: string, rawValue: string): void {
    const nextValue = Number(rawValue)
    if (!Number.isFinite(nextValue)) {
      return
    }

    this.componentValues.set({
      ...this.componentValues(),
      [componentId]: nextValue,
    })
  }

  protected applyPresetAction(actionId: string): void {
    const action = this.presetActions().find((candidate) => candidate.id === actionId)

    if (!action) {
      return
    }

    this.componentValues.set({
      ...this.componentValues(),
      ...action.overrides,
    })
    this.syncComponentForm(this.selectedPreset())
  }

  protected downloadParityPack(): void {
    if (!this.isBrowser) {
      return
    }

    const parityPackJson = serializeBatteryManagementParityPack(createBatteryManagementParityPack())
    const blob = new Blob([parityPackJson], { type: "application/json" })
    const url = URL.createObjectURL(blob)
    const anchor = document.createElement("a")

    anchor.href = url
    anchor.download = "phase-11-battery-management-parity-pack.json"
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
      const importedParityPack = parseBatteryManagementParityPack(await file.text())
      const importedIndex = indexBatteryManagementParityPack(importedParityPack)
      const localPresetIds = collectIds(PHASE11_PARITY_PACK.presetsById.keys())
      const localFixtureIds = collectIds(PHASE11_PARITY_PACK.fixturesByPresetId.keys())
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
          ? "Imported parity pack parsed, but its coverage differs from the current Phase 11 preset library."
          : "Imported parity pack matches the current Phase 11 preset library.",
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

  protected trackByPreset(_index: number, preset: BatteryManagementPreset): string {
    return preset.id
  }

  protected trackByMetric(index: number, metric: BatteryMetric): string {
    return `${index}-${metric.label}`
  }

  protected trackByIndex(index: number): number {
    return index
  }

  protected trackByComponent(
    index: number,
    component: BatteryManagementPreset["components"][number],
  ): string {
    return `${index}-${component.id}`
  }

  protected trackByWaveformLane(index: number): number {
    return index
  }

  private syncComponentForm(preset: BatteryManagementPreset): void {
    const activeIds = new Set(preset.components.map((component) => component.id))

    Object.keys(this.componentForm.controls).forEach((componentId) => {
      if (!activeIds.has(componentId)) {
        this.componentForm.removeControl(componentId)
      }
    })

    preset.components.forEach((component) => {
      const nextValue = untracked(() => this.componentValues()[component.id] ?? component.value)
      const control = this.componentForm.controls[component.id]

      if (control) {
        control.setValue(nextValue, { emitEvent: false })
        return
      }

      const nextControl = new FormControl(nextValue, { nonNullable: true })
      this.componentForm.addControl(component.id, nextControl)
    })
  }

  private async syncCanvasPreview(): Promise<void> {
    const canvasRef = this.previewCanvas()
    if (!canvasRef) {
      return
    }

    this.rendererStatus.set(
      await this.renderer.renderCircuit(canvasRef.nativeElement, this.activeCircuit()),
    )
  }
}

function collectIds(ids: Iterable<string>): string[] {
  return Array.from(ids).sort((left, right) => left.localeCompare(right))
}

function buildWaveformLanes(
  samples: readonly BatteryWaveformSample[],
  signalOrder: readonly string[],
  width: number,
): readonly BatteryWaveformLane[] {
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

function extractComponentValues(preset: BatteryManagementPreset): Record<string, number> {
  return Object.fromEntries(preset.components.map((component) => [component.id, component.value]))
}

function areBatteryValuesEqual(expected: number, actual: number): boolean {
  return Math.abs(expected - actual) < 0.0005
}

function formatValue(value: number): string {
  if (Number.isInteger(value)) {
    return value.toString()
  }

  const fractionDigits = Math.abs(value) >= 100 ? 1 : 3
  return value.toFixed(fractionDigits).replace(/\.0+$|(?<=\.\d*[1-9])0+$/g, "")
}
