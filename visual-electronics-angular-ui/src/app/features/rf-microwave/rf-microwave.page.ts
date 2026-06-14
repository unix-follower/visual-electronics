import { isPlatformBrowser } from "@angular/common"
import {
  ChangeDetectionStrategy,
  Component,
  ElementRef,
  DestroyRef,
  Injector,
  PLATFORM_ID,
  computed,
  effect,
  inject,
  signal,
  viewChild,
} from "@angular/core"
import { FormControl, FormGroup, FormRecord, ReactiveFormsModule, Validators } from "@angular/forms"

import {
  RF_MICROWAVE_PRESETS,
  type RendererStatus,
  buildWorkingCircuit,
  calculateMetrics,
  generateSweepSamples,
  generateWaveformSamples,
  type RfComponentSpec,
  type RfCircuitPreset,
  type RfMetric,
  type RfSweepSample,
  type RfWaveformSample,
  type RfScenePrimitive,
} from "./rf-microwave.models"
import { RfRendererService } from "./rf-renderer.service"

interface AnalysisFormModel {
  readonly durationNs: FormControl<number>
  readonly waveformSamples: FormControl<number>
  readonly sweepSamples: FormControl<number>
}

interface RfPresetAction {
  readonly id: string
  readonly label: string
  readonly detail: string
}

interface PlotSeries {
  readonly key: string
  readonly color: string
  readonly points: string
  readonly latestValue: number
}

interface PlotMarker {
  readonly index: number
  readonly x: number
  readonly label: string
}

interface WaveformSelection {
  readonly sample: RfWaveformSample | null
  readonly markerX: number
  readonly label: string
}

interface SweepSelection {
  readonly sample: RfSweepSample | null
  readonly label: string
}

interface MarkerReference {
  readonly index: number
  readonly label: string
  readonly values: Readonly<Record<string, number>>
}

interface MarkerDeltaRow {
  readonly key: string
  readonly delta: number
}

interface SpectrumBar {
  readonly key: string
  readonly color: string
  readonly x: number
  readonly y: number
  readonly width: number
  readonly height: number
  readonly latestValue: number
}

@Component({
  selector: "app-rf-microwave-page",
  changeDetection: ChangeDetectionStrategy.OnPush,
  imports: [ReactiveFormsModule],
  templateUrl: "./rf-microwave.page.html",
  styleUrl: "./rf-microwave.page.css",
})
export class RfMicrowavePage {
  private readonly destroyRef = inject(DestroyRef)
  private readonly injector = inject(Injector)
  private readonly platformId = inject(PLATFORM_ID)
  private readonly renderer = inject(RfRendererService)
  private readonly isBrowser = isPlatformBrowser(this.platformId)

  protected readonly previewCanvas = viewChild<ElementRef<HTMLCanvasElement>>("previewCanvas")
  protected readonly presets = RF_MICROWAVE_PRESETS
  protected readonly activePresetId = signal(RF_MICROWAVE_PRESETS[0].id)
  protected readonly phaseProgress = 100
  protected readonly analysisForm = new FormGroup<AnalysisFormModel>({
    durationNs: new FormControl(12, {
      nonNullable: true,
      validators: [Validators.min(2), Validators.max(2000)],
    }),
    waveformSamples: new FormControl(7, {
      nonNullable: true,
      validators: [Validators.min(5), Validators.max(160)],
    }),
    sweepSamples: new FormControl(7, {
      nonNullable: true,
      validators: [Validators.min(5), Validators.max(160)],
    }),
  })
  protected readonly componentForm = new FormRecord<FormControl<number>>({})
  private readonly selectedWaveformIndex = signal(0)
  private readonly selectedSweepIndex = signal(0)
  private readonly waveformReference = signal<MarkerReference | null>(null)
  private readonly sweepReference = signal<MarkerReference | null>(null)
  private readonly analysisValues = signal(this.analysisForm.getRawValue())
  private readonly componentValues = signal<Record<string, number>>({})
  protected readonly rendererStatus = signal<RendererStatus>({
    preferred: "webgpu",
    active: "canvas2d",
    available: ["canvas2d"],
    summary: "Canvas fallback is active while the Phase 7 RF WebGPU preview loads.",
  })

  protected readonly activePreset = computed(() => {
    return this.presets.find((preset) => preset.id === this.activePresetId()) ?? this.presets[0]
  })

  protected readonly activeCircuit = computed(() => {
    return buildWorkingCircuit(this.activePreset(), this.componentValues())
  })

  protected readonly metrics = computed(() => {
    return calculateMetrics(this.activeCircuit())
  })

  protected readonly waveformPreview = computed(() => {
    const settings = this.analysisValues()
    return generateWaveformSamples(
      this.activeCircuit(),
      settings.durationNs,
      settings.waveformSamples,
    )
  })

  protected readonly sweepPreview = computed(() => {
    return generateSweepSamples(this.activeCircuit(), this.analysisValues().sweepSamples)
  })

  protected readonly presetActions = computed<readonly RfPresetAction[]>(() => {
    return getPresetActions(this.activeCircuit())
  })

  protected readonly waveformPlot = computed(() => {
    return buildWaveformPlot(this.waveformPreview())
  })

  protected readonly waveformMarkers = computed(() => {
    return buildWaveformMarkers(this.waveformPreview())
  })

  protected readonly waveformSelection = computed(() => {
    return buildWaveformSelection(this.waveformPreview(), this.selectedWaveformIndex())
  })

  protected readonly waveformReferenceLabel = computed(() => {
    return this.waveformReference()?.label ?? "No reference"
  })

  protected readonly hasWaveformReference = computed(() => {
    return this.waveformReference() !== null
  })

  protected readonly waveformReferenceMarkerX = computed(() => {
    return buildReferenceMarkerX(this.waveformReference(), this.waveformMarkers())
  })

  protected readonly waveformDelta = computed(() => {
    return buildMarkerDelta(
      this.waveformReference(),
      this.waveformSelection().sample?.signals ?? null,
    )
  })

  protected readonly sweepPlot = computed(() => {
    return buildSweepPlot(this.sweepPreview(), this.selectedSweepIndex(), this.sweepReference())
  })

  protected readonly sweepMarkers = computed(() => {
    return buildSweepMarkers(this.sweepPreview())
  })

  protected readonly sweepSelection = computed(() => {
    return buildSweepSelection(this.sweepPreview(), this.selectedSweepIndex())
  })

  protected readonly sweepReferenceLabel = computed(() => {
    return this.sweepReference()?.label ?? "No reference"
  })

  protected readonly sweepReferenceBars = computed(() => {
    return buildSweepReferenceBars(
      this.sweepReference(),
      this.sweepSelection().sample?.traces ?? null,
    )
  })

  protected readonly sweepDelta = computed(() => {
    return buildMarkerDelta(this.sweepReference(), this.sweepSelection().sample?.traces ?? null)
  })

  constructor() {
    effect(
      () => {
        const preset = this.activePreset()

        this.componentValues.set(extractComponentValues(preset))
        this.syncComponentForm(preset)
      },
      { injector: this.injector },
    )

    const subscription = this.componentForm.valueChanges.subscribe(() => {
      this.componentValues.set(this.readComponentValues())
    })
    const analysisSubscription = this.analysisForm.valueChanges.subscribe(() => {
      this.analysisValues.set(this.readAnalysisValues())
    })
    this.destroyRef.onDestroy(() => subscription.unsubscribe())
    this.destroyRef.onDestroy(() => analysisSubscription.unsubscribe())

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

  protected selectPreset(presetId: string): void {
    this.activePresetId.set(presetId)
  }

  protected trackByPreset(index: number, preset: RfCircuitPreset): string {
    return `${index}-${preset.id}`
  }

  protected trackByMetric(index: number, metric: RfMetric): string {
    return `${index}-${metric.label}`
  }

  protected trackByPrimitive(index: number, primitive: RfScenePrimitive): string {
    return `${index}-${primitive.id}`
  }

  protected trackByComponent(index: number, component: RfComponentSpec): string {
    return `${index}-${component.id}`
  }

  protected trackByLearningGoal(index: number, goal: string): string {
    return `${index}-${goal}`
  }

  protected formatValue(value: number): string {
    return formatValue(value)
  }

  protected formatDelta(value: number): string {
    return formatDelta(value)
  }

  protected formatSignalRecord(values: Readonly<Record<string, number>>): string {
    return Object.entries(values)
      .map(([key, value]) => `${key}=${formatValue(value)}`)
      .join(" · ")
  }

  protected applyPresetAction(actionId: string): void {
    this.applyComponentUpdates(getPresetActionUpdates(this.activeCircuit(), actionId))
  }

  protected resetPresetValues(): void {
    this.selectedWaveformIndex.set(0)
    this.selectedSweepIndex.set(0)
    this.waveformReference.set(null)
    this.sweepReference.set(null)
    this.applyComponentUpdates(extractComponentValues(this.activePreset()))
  }

  protected selectWaveformMarker(index: number): void {
    this.selectedWaveformIndex.set(index)
  }

  protected selectSweepMarker(index: number): void {
    this.selectedSweepIndex.set(index)
  }

  protected isWaveformMarkerSelected(index: number): boolean {
    return this.selectedWaveformIndex() === index
  }

  protected isSweepMarkerSelected(index: number): boolean {
    return this.selectedSweepIndex() === index
  }

  protected handleWaveformMarkerKeydown(index: number, event: KeyboardEvent): void {
    this.handleMarkerKeydown(
      index,
      this.waveformMarkers().length,
      (nextIndex) => this.selectedWaveformIndex.set(nextIndex),
      event,
    )
  }

  protected handleSweepMarkerKeydown(index: number, event: KeyboardEvent): void {
    this.handleMarkerKeydown(
      index,
      this.sweepMarkers().length,
      (nextIndex) => this.selectedSweepIndex.set(nextIndex),
      event,
    )
  }

  protected trackWaveformPointer(event: MouseEvent): void {
    this.selectedWaveformIndex.set(resolvePointerIndex(event, this.waveformMarkers().length))
  }

  protected trackSweepPointer(event: MouseEvent): void {
    this.selectedSweepIndex.set(resolvePointerIndex(event, this.sweepMarkers().length))
  }

  protected captureWaveformReference(): void {
    const selection = this.waveformSelection()

    if (!selection.sample) {
      return
    }

    this.waveformReference.set({
      index: this.selectedWaveformIndex(),
      label: selection.label,
      values: { ...selection.sample.signals },
    })
  }

  protected clearWaveformReference(): void {
    this.waveformReference.set(null)
  }

  protected captureSweepReference(): void {
    const selection = this.sweepSelection()

    if (!selection.sample) {
      return
    }

    this.sweepReference.set({
      index: this.selectedSweepIndex(),
      label: selection.label,
      values: { ...selection.sample.traces },
    })
  }

  protected clearSweepReference(): void {
    this.sweepReference.set(null)
  }

  private async syncCanvasPreview(): Promise<void> {
    const canvas = this.previewCanvas()?.nativeElement

    if (!canvas) {
      return
    }

    const status = await this.renderer.renderCircuit(canvas, this.activeCircuit())
    this.rendererStatus.set(status)
  }

  private syncComponentForm(preset: RfCircuitPreset): void {
    const expectedIds = new Set(preset.components.map((component) => component.id))

    for (const [componentId] of Object.entries(this.componentForm.controls)) {
      if (!expectedIds.has(componentId)) {
        this.componentForm.removeControl(componentId)
      }
    }

    for (const component of preset.components) {
      const existingControl = this.componentForm.get(component.id)

      if (existingControl) {
        existingControl.setValue(component.value, { emitEvent: false })
        continue
      }

      this.componentForm.addControl(
        component.id,
        new FormControl(component.value, { nonNullable: true }),
        {
          emitEvent: false,
        },
      )
    }
  }

  private readComponentValues(): Record<string, number> {
    return Object.entries(this.componentForm.getRawValue()).reduce<Record<string, number>>(
      (values, [componentId, value]) => {
        values[componentId] = typeof value === "number" && !Number.isNaN(value) ? value : 0
        return values
      },
      {},
    )
  }

  private readAnalysisValues(): {
    durationNs: number
    waveformSamples: number
    sweepSamples: number
  } {
    const rawValue = this.analysisForm.getRawValue()

    return {
      durationNs:
        typeof rawValue.durationNs === "number" && !Number.isNaN(rawValue.durationNs)
          ? rawValue.durationNs
          : 12,
      waveformSamples:
        typeof rawValue.waveformSamples === "number" && !Number.isNaN(rawValue.waveformSamples)
          ? rawValue.waveformSamples
          : 7,
      sweepSamples:
        typeof rawValue.sweepSamples === "number" && !Number.isNaN(rawValue.sweepSamples)
          ? rawValue.sweepSamples
          : 7,
    }
  }

  private applyComponentUpdates(updates: Partial<Record<string, number>>): void {
    Object.entries(updates).forEach(([componentId, value]) => {
      const control = this.componentForm.get(componentId)

      if (!control || Number.isNaN(value)) {
        return
      }

      control.setValue(value)
    })
  }

  private handleMarkerKeydown(
    index: number,
    length: number,
    setIndex: (nextIndex: number) => void,
    event: KeyboardEvent,
  ): void {
    if (length === 0) {
      return
    }

    switch (event.key) {
      case "ArrowRight":
      case "ArrowDown":
        event.preventDefault()
        setIndex(clampIndex(index + 1, length))
        return
      case "ArrowLeft":
      case "ArrowUp":
        event.preventDefault()
        setIndex(clampIndex(index - 1, length))
        return
      case "Home":
        event.preventDefault()
        setIndex(0)
        return
      case "End":
        event.preventDefault()
        setIndex(length - 1)
        return
      default:
        return
    }
  }
}

function formatValue(value: number): string {
  return Number.isInteger(value)
    ? value.toString()
    : value
        .toFixed(3)
        .replace(/\.0+$/, "")
        .replace(/(\.\d*[1-9])0+$/, "$1")
}

function extractComponentValues(preset: RfCircuitPreset): Record<string, number> {
  return preset.components.reduce<Record<string, number>>((values, component) => {
    values[component.id] = component.value
    return values
  }, {})
}

function getPresetActions(preset: RfCircuitPreset): readonly RfPresetAction[] {
  switch (preset.id) {
    case "impedance-matching-l-network":
      return [
        {
          id: "tight-match",
          label: "Tighten the match",
          detail:
            "Bring source and load impedance closer together near the tuned center frequency.",
        },
        {
          id: "stress-mismatch",
          label: "Stress the mismatch",
          detail: "Separate source and load impedance to exaggerate reflection and VSWR.",
        },
      ]
    case "rf-band-pass-filter":
      return [
        {
          id: "narrow-passband",
          label: "Narrow the pass-band",
          detail: "Reduce bandwidth so the loaded Q rises and the sweep becomes more selective.",
        },
        {
          id: "increase-filter-loss",
          label: "Increase insertion loss",
          detail: "Raise loss to show weaker transmitted amplitude in both views.",
        },
      ]
    case "transmission-line-mismatch":
      return [
        {
          id: "lengthen-line",
          label: "Lengthen the line",
          detail: "Increase line length to make delay and reflected timing easier to see.",
        },
        {
          id: "worsen-load-mismatch",
          label: "Worsen the load mismatch",
          detail: "Push the load away from Z0 to increase reflected energy and VSWR.",
        },
      ]
    case "rf-gain-stage":
      return [
        {
          id: "boost-gain",
          label: "Boost gain",
          detail: "Raise stage gain while keeping the output inside the linear region.",
        },
        {
          id: "push-toward-compression",
          label: "Push toward compression",
          detail: "Increase input drive and lower P1dB to highlight output limiting risk.",
        },
      ]
    case "mixer-downconversion":
      return [
        {
          id: "tighten-if-spacing",
          label: "Tighten IF spacing",
          detail: "Move RF closer to LO so the intermediate frequency shifts downward.",
        },
        {
          id: "increase-conversion-loss",
          label: "Increase conversion loss",
          detail: "Raise conversion loss so the translated IF amplitude drops more sharply.",
        },
      ]
    case "am-modulation-link":
      return [
        {
          id: "deepen-modulation",
          label: "Deepen modulation",
          detail: "Increase modulation depth so the envelope and sidebands become more pronounced.",
        },
        {
          id: "spread-sidebands",
          label: "Spread sidebands",
          detail: "Increase tone frequency to move the sidebands farther from the carrier.",
        },
      ]
    case "antenna-match-basics":
      return [
        {
          id: "improve-feed-match",
          label: "Improve the feed match",
          detail: "Reduce SWR and raise efficiency to show stronger delivered field energy.",
        },
        {
          id: "detune-antenna",
          label: "Detune the antenna",
          detail: "Shift center frequency and worsen efficiency to show weaker radiation.",
        },
      ]
    default:
      return []
  }
}

function getPresetActionUpdates(
  preset: RfCircuitPreset,
  actionId: string,
): Partial<Record<string, number>> {
  switch (preset.id) {
    case "impedance-matching-l-network":
      switch (actionId) {
        case "tight-match":
          return { zs: 52, zl: 50, cmatch: 1, lmatch: 4.2 }
        case "stress-mismatch":
          return { zs: 90, zl: 38, cmatch: 1.8, lmatch: 6.2 }
        default:
          return {}
      }
    case "rf-band-pass-filter":
      switch (actionId) {
        case "narrow-passband":
          return { bw: 65, il: 1.4 }
        case "increase-filter-loss":
          return { bw: 120, il: 4.2 }
        default:
          return {}
      }
    case "transmission-line-mismatch":
      switch (actionId) {
        case "lengthen-line":
          return { length: 55, vf: 66, zl: 100 }
        case "worsen-load-mismatch":
          return { length: 30, vf: 66, zl: 135 }
        default:
          return {}
      }
    case "rf-gain-stage":
      switch (actionId) {
        case "boost-gain":
          return { gain: 18, pin: -12, p1db: 10 }
        case "push-toward-compression":
          return { gain: 16, pin: -4, p1db: 5 }
        default:
          return {}
      }
    case "mixer-downconversion":
      switch (actionId) {
        case "tighten-if-spacing":
          return { rf: 2420, lo: 2400, loss: 5 }
        case "increase-conversion-loss":
          return { rf: 2450, lo: 2400, loss: 9 }
        default:
          return {}
      }
    case "am-modulation-link":
      switch (actionId) {
        case "deepen-modulation":
          return { depth: 75, tone: 1 }
        case "spread-sidebands":
          return { depth: 40, tone: 2.2 }
        default:
          return {}
      }
    case "antenna-match-basics":
      switch (actionId) {
        case "improve-feed-match":
          return { swr: 1.25, eff: 84, gain: 2.8 }
        case "detune-antenna":
          return { freq: 2525, swr: 2.6, eff: 56 }
        default:
          return {}
      }
    default:
      return {}
  }
}

function buildWaveformPlot(samples: readonly RfWaveformSample[]): {
  readonly series: readonly PlotSeries[]
} {
  if (samples.length === 0) {
    return { series: [] }
  }

  const traceKeys = Array.from(new Set(samples.flatMap((sample) => Object.keys(sample.signals))))
  const minTime = Math.min(...samples.map((sample) => sample.timeNs))
  const maxTime = Math.max(...samples.map((sample) => sample.timeNs))
  const allValues = samples.flatMap((sample) => traceKeys.map((key) => sample.signals[key] ?? 0))
  const minValue = Math.min(...allValues)
  const maxValue = Math.max(...allValues)
  const colors = ["#6ef2ff", "#ffc14f", "#ff7c6a", "#86f7a7", "#cc9bff"]

  return {
    series: traceKeys.map((key, index) => {
      const points = samples
        .map((sample) => {
          const x = scale(sample.timeNs, minTime, maxTime, 4, 96)
          const y = scale(sample.signals[key] ?? 0, minValue, maxValue, 88, 12)
          return `${x.toFixed(2)},${y.toFixed(2)}`
        })
        .join(" ")

      return {
        key,
        color: colors[index % colors.length],
        points,
        latestValue: samples[samples.length - 1]?.signals[key] ?? 0,
      }
    }),
  }
}

function buildWaveformMarkers(samples: readonly RfWaveformSample[]): readonly PlotMarker[] {
  if (samples.length === 0) {
    return []
  }

  const minTime = Math.min(...samples.map((sample) => sample.timeNs))
  const maxTime = Math.max(...samples.map((sample) => sample.timeNs))

  return samples.map((sample, index) => ({
    index,
    x: scale(sample.timeNs, minTime, maxTime, 4, 96),
    label: `${formatValue(sample.timeNs)} ns`,
  }))
}

function buildWaveformSelection(
  samples: readonly RfWaveformSample[],
  requestedIndex: number,
): WaveformSelection {
  const index = clampIndex(requestedIndex, samples.length)
  const sample = samples[index] ?? null
  const marker = buildWaveformMarkers(samples)[index]

  return {
    sample,
    markerX: marker?.x ?? 50,
    label: marker?.label ?? "No marker",
  }
}

function buildReferenceMarkerX(
  reference: MarkerReference | null,
  markers: readonly PlotMarker[],
): number {
  if (!reference || markers.length === 0) {
    return 50
  }

  return markers[clampIndex(reference.index, markers.length)]?.x ?? 50
}

function buildSweepMarkers(samples: readonly RfSweepSample[]): readonly PlotMarker[] {
  return samples.map((sample, index) => ({
    index,
    x: 0,
    label: `${formatValue(sample.frequencyMHz)} MHz`,
  }))
}

function buildSweepSelection(
  samples: readonly RfSweepSample[],
  requestedIndex: number,
): SweepSelection {
  const index = clampIndex(requestedIndex, samples.length)
  const sample = samples[index] ?? null

  return {
    sample,
    label: sample ? `${formatValue(sample.frequencyMHz)} MHz marker` : "No marker",
  }
}

function buildSweepPlot(
  samples: readonly RfSweepSample[],
  requestedIndex: number,
  reference: MarkerReference | null,
): { readonly bars: readonly SpectrumBar[] } {
  if (samples.length === 0) {
    return { bars: [] }
  }

  const traceKeys = Array.from(new Set(samples.flatMap((sample) => Object.keys(sample.traces))))
  const selectedSample = samples[clampIndex(requestedIndex, samples.length)] ?? samples[0]
  const latestValues = traceKeys.map((key) => selectedSample?.traces[key] ?? 0)
  const referenceValues = traceKeys.map((key) => reference?.values[key] ?? 0)
  const minValue = Math.min(...latestValues, ...referenceValues)
  const maxValue = Math.max(...latestValues, ...referenceValues)
  const colors = ["#ffc14f", "#6ef2ff", "#ff8f7a", "#8cf2a9", "#ceabff"]
  const width = traceKeys.length > 0 ? 72 / traceKeys.length : 0

  return {
    bars: traceKeys.map((key, index) => {
      const latestValue = selectedSample?.traces[key] ?? 0
      const height = scale(latestValue, minValue, maxValue, 18, 74)
      return {
        key,
        color: colors[index % colors.length],
        x: 14 + index * width,
        y: 92 - height,
        width: Math.max(width - 4, 8),
        height,
        latestValue,
      }
    }),
  }
}

function buildSweepReferenceBars(
  reference: MarkerReference | null,
  currentValues: Readonly<Record<string, number>> | null,
): readonly SpectrumBar[] {
  if (!reference) {
    return []
  }

  const keys = Array.from(
    new Set([...Object.keys(reference.values), ...Object.keys(currentValues ?? {})]),
  )
  if (keys.length === 0) {
    return []
  }

  const referenceValues = keys.map((key) => reference.values[key] ?? 0)
  const liveValues = keys.map((key) => currentValues?.[key] ?? 0)
  const minValue = Math.min(...referenceValues, ...liveValues)
  const maxValue = Math.max(...referenceValues, ...liveValues)
  const width = 72 / keys.length

  return keys.map((key, index) => {
    const latestValue = reference.values[key] ?? 0
    const height = scale(latestValue, minValue, maxValue, 18, 74)
    return {
      key,
      color: "#f9e18b",
      x: 14 + index * width,
      y: 92 - height,
      width: Math.max(width - 4, 8),
      height,
      latestValue,
    }
  })
}

function clampIndex(index: number, length: number): number {
  if (length <= 0) {
    return 0
  }

  return Math.max(0, Math.min(index, length - 1))
}

function resolvePointerIndex(event: MouseEvent, length: number): number {
  if (length <= 0) {
    return 0
  }

  const currentTarget = event.currentTarget

  if (!(currentTarget instanceof SVGGraphicsElement)) {
    return 0
  }

  const bounds = currentTarget.getBoundingClientRect()
  const safeWidth = bounds.width || 1
  const relativeX = clamp(event.clientX - bounds.left, 0, safeWidth)
  const ratio = relativeX / safeWidth

  return clampIndex(Math.round(ratio * (length - 1)), length)
}

function clamp(value: number, minValue: number, maxValue: number): number {
  return Math.max(minValue, Math.min(value, maxValue))
}

function buildMarkerDelta(
  reference: MarkerReference | null,
  currentValues: Readonly<Record<string, number>> | null,
): readonly MarkerDeltaRow[] {
  if (!reference || !currentValues) {
    return []
  }

  const keys = Array.from(
    new Set([...Object.keys(reference.values), ...Object.keys(currentValues)]),
  )

  return keys.map((key) => ({
    key,
    delta: (currentValues[key] ?? 0) - (reference.values[key] ?? 0),
  }))
}

function formatDelta(value: number): string {
  const prefix = value >= 0 ? "+" : ""
  return `${prefix}${formatValue(value)}`
}

function scale(
  value: number,
  minValue: number,
  maxValue: number,
  minOutput: number,
  maxOutput: number,
): number {
  if (minValue === maxValue) {
    return (minOutput + maxOutput) / 2
  }

  const ratio = (value - minValue) / (maxValue - minValue)
  return minOutput + ratio * (maxOutput - minOutput)
}
