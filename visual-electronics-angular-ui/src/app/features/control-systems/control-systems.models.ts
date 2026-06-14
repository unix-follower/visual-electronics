export type UsageFrequency = "daily" | "weekly"

export type RendererKind = "webgpu" | "canvas2d"

export interface RendererStatus {
  readonly preferred: RendererKind
  readonly active: RendererKind
  readonly available: readonly RendererKind[]
  readonly summary: string
}

export type ControlAnalysisFocus = "tracking" | "disturbance-rejection" | "practical-limits"

export type ControlPrimitiveKind = "plant" | "controller" | "signal" | "sum" | "actuator" | "label"

export interface ControlScenePrimitive {
  readonly id: string
  readonly kind: ControlPrimitiveKind
  readonly x: number
  readonly y: number
  readonly label?: string
  readonly componentId?: string
}

export type ControlComponentKind = "gain" | "time-constant" | "ratio" | "limit" | "amplitude"

export type ControlUnit = "gain" | "s" | "%" | "unit" | "limit"

export interface ControlComponentSpec {
  readonly id: string
  readonly label: string
  readonly kind: ControlComponentKind
  readonly value: number
  readonly unit: ControlUnit
}

export interface ControlMetric {
  readonly label: string
  readonly value: number
  readonly unit: string
}

export interface ControlWaveformProfile {
  readonly type: "pi-tracking" | "pid-servo" | "disturbance-rejection" | "saturation-limit"
  readonly signalOrder: readonly string[]
  readonly sampleRateHz: number
}

export interface ControlSystemsPreset {
  readonly id: string
  readonly title: string
  readonly summary: string
  readonly usageFrequency: UsageFrequency
  readonly analysisFocus: ControlAnalysisFocus
  readonly components: readonly ControlComponentSpec[]
  readonly scene: readonly ControlScenePrimitive[]
  readonly learningGoals: readonly string[]
  readonly waveform: ControlWaveformProfile
}

export interface ControlWaveformSample {
  readonly timeMs: number
  readonly signals: Readonly<Record<string, number>>
}

const DEFAULT_WAVEFORM_DURATION_MS = 6_000

const roundTo = (value: number, digits = 3): number => Number(value.toFixed(digits))

const clamp = (value: number, min: number, max: number): number =>
  Math.min(max, Math.max(min, value))

const formatComponentValue = (component: ControlComponentSpec): string => {
  const suffix = component.unit === "gain" ? "" : ` ${component.unit}`
  return `${component.label} ${component.value.toFixed(2)}${suffix}`.trim()
}

const findComponentValue = (preset: ControlSystemsPreset, componentId: string): number =>
  preset.components.find((component) => component.id === componentId)?.value ?? 0

const computeShapeParameters = (preset: ControlSystemsPreset) => {
  const kp = findComponentValue(preset, "kp")
  const ki = findComponentValue(preset, "ki")
  const kd = findComponentValue(preset, "kd")
  const plantGain = findComponentValue(preset, "plantGain")
  const plantTau = Math.max(0.2, findComponentValue(preset, "plantTau"))
  const setpoint = findComponentValue(preset, "setpoint")
  const disturbance = findComponentValue(preset, "disturbance")
  const limit = Math.max(0.5, findComponentValue(preset, "limit"))
  const controllerStrength = Math.max(0.2, kp + 0.45 * ki + 0.25 * kd)
  const damping = clamp(0.48 + 0.09 * kd + 0.02 * kp, 0.32, 0.95)
  const speed = clamp((controllerStrength * plantGain) / plantTau, 0.25, 5)
  const target = Math.max(0.1, setpoint * plantGain)
  const disturbanceRatio = disturbance / Math.max(0.1, target)
  const overshootRatio = clamp((0.62 - damping) * 0.58 + 0.12 * disturbanceRatio, 0, 0.4)
  const steadyStateError = clamp(
    target * (1 / (1 + ki + kp * 0.2)) + disturbance * 0.08,
    0,
    target * 0.8,
  )
  const riseTimeMs = clamp(1_250 / speed, 260, DEFAULT_WAVEFORM_DURATION_MS * 0.72)
  const settlingTimeMs = clamp(
    riseTimeMs * (1.45 + (1 - damping)),
    riseTimeMs + 120,
    DEFAULT_WAVEFORM_DURATION_MS * 0.92,
  )
  const overshoot = target * overshootRatio
  const saturated = target + overshoot > limit

  return {
    kp,
    ki,
    kd,
    plantGain,
    plantTau,
    setpoint,
    disturbance,
    limit,
    target,
    riseTimeMs,
    settlingTimeMs,
    overshoot,
    steadyStateError,
    saturated,
    speed,
    damping,
  }
}

export const CONTROL_SYSTEMS_PRESETS: readonly ControlSystemsPreset[] = [
  {
    id: "pi-speed-tracking",
    title: "PI Speed Tracking",
    summary:
      "Baseline closed-loop speed control for a first-order plant with steady-state correction.",
    usageFrequency: "daily",
    analysisFocus: "tracking",
    components: [
      { id: "kp", label: "Kp", kind: "gain", value: 1.8, unit: "gain" },
      { id: "ki", label: "Ki", kind: "gain", value: 0.9, unit: "gain" },
      { id: "kd", label: "Kd", kind: "gain", value: 0, unit: "gain" },
      { id: "plantGain", label: "Plant gain", kind: "gain", value: 1.1, unit: "gain" },
      { id: "plantTau", label: "Plant tau", kind: "time-constant", value: 1.6, unit: "s" },
      { id: "setpoint", label: "Setpoint", kind: "amplitude", value: 1, unit: "unit" },
      { id: "disturbance", label: "Disturbance", kind: "amplitude", value: 0.08, unit: "unit" },
      { id: "limit", label: "Actuator limit", kind: "limit", value: 1.45, unit: "limit" },
    ],
    scene: [
      { id: "sum", kind: "sum", x: 42, y: 94, label: "Error summer" },
      { id: "controller", kind: "controller", x: 170, y: 94, label: "Kp 1.80", componentId: "kp" },
      {
        id: "plant",
        kind: "plant",
        x: 318,
        y: 94,
        label: "Plant tau 1.60 s",
        componentId: "plantTau",
      },
      {
        id: "actuator",
        kind: "actuator",
        x: 460,
        y: 94,
        label: "Actuator limit 1.45 limit",
        componentId: "limit",
      },
      {
        id: "label",
        kind: "label",
        x: 24,
        y: 28,
        label: "PI control removes bias while keeping a simple first-order plant responsive.",
      },
    ],
    learningGoals: [
      "See how proportional gain and integral gain trade speed against residual error.",
      "Inspect how plant time constant slows the closed-loop step response.",
      "Use the response metrics to judge whether the loop is tuned for fast tracking or robustness.",
    ],
    waveform: {
      type: "pi-tracking",
      signalOrder: ["setpoint", "output", "error", "control"],
      sampleRateHz: 24,
    },
  },
  {
    id: "pid-position-servo",
    title: "PID Position Servo",
    summary:
      "Derivative-assisted servo tuning for faster rise with bounded overshoot on a second-order-like plant.",
    usageFrequency: "daily",
    analysisFocus: "tracking",
    components: [
      { id: "kp", label: "Kp", kind: "gain", value: 2.4, unit: "gain" },
      { id: "ki", label: "Ki", kind: "gain", value: 1.2, unit: "gain" },
      { id: "kd", label: "Kd", kind: "gain", value: 0.7, unit: "gain" },
      { id: "plantGain", label: "Plant gain", kind: "gain", value: 1, unit: "gain" },
      { id: "plantTau", label: "Plant tau", kind: "time-constant", value: 1.1, unit: "s" },
      { id: "setpoint", label: "Setpoint", kind: "amplitude", value: 1.2, unit: "unit" },
      { id: "disturbance", label: "Disturbance", kind: "amplitude", value: 0.05, unit: "unit" },
      { id: "limit", label: "Actuator limit", kind: "limit", value: 1.9, unit: "limit" },
    ],
    scene: [
      { id: "sum", kind: "sum", x: 42, y: 94, label: "Error summer" },
      { id: "controller", kind: "controller", x: 170, y: 94, label: "Kd 0.70", componentId: "kd" },
      {
        id: "plant",
        kind: "plant",
        x: 318,
        y: 94,
        label: "Plant gain 1.00",
        componentId: "plantGain",
      },
      {
        id: "actuator",
        kind: "actuator",
        x: 460,
        y: 94,
        label: "Actuator limit 1.90 limit",
        componentId: "limit",
      },
      {
        id: "label",
        kind: "label",
        x: 24,
        y: 28,
        label: "PID shaping improves servo speed but must keep overshoot and effort bounded.",
      },
    ],
    learningGoals: [
      "Observe how derivative action improves damping in the sampled response.",
      "Compare servo rise time and overshoot against the PI baseline.",
      "Watch the control-effort lane while tuning for a faster position response.",
    ],
    waveform: {
      type: "pid-servo",
      signalOrder: ["setpoint", "output", "error", "control"],
      sampleRateHz: 30,
    },
  },
  {
    id: "load-disturbance-rejection",
    title: "Load Disturbance Rejection",
    summary:
      "Closed-loop rejection scenario that highlights recovery time after a persistent output disturbance.",
    usageFrequency: "weekly",
    analysisFocus: "disturbance-rejection",
    components: [
      { id: "kp", label: "Kp", kind: "gain", value: 2.1, unit: "gain" },
      { id: "ki", label: "Ki", kind: "gain", value: 1.6, unit: "gain" },
      { id: "kd", label: "Kd", kind: "gain", value: 0.18, unit: "gain" },
      { id: "plantGain", label: "Plant gain", kind: "gain", value: 0.92, unit: "gain" },
      { id: "plantTau", label: "Plant tau", kind: "time-constant", value: 1.8, unit: "s" },
      { id: "setpoint", label: "Setpoint", kind: "amplitude", value: 1, unit: "unit" },
      { id: "disturbance", label: "Disturbance", kind: "amplitude", value: 0.24, unit: "unit" },
      { id: "limit", label: "Actuator limit", kind: "limit", value: 1.8, unit: "limit" },
    ],
    scene: [
      { id: "sum", kind: "sum", x: 42, y: 94, label: "Disturbance input" },
      { id: "controller", kind: "controller", x: 170, y: 94, label: "Ki 1.60", componentId: "ki" },
      {
        id: "plant",
        kind: "plant",
        x: 318,
        y: 94,
        label: "Plant tau 1.80 s",
        componentId: "plantTau",
      },
      {
        id: "signal",
        kind: "signal",
        x: 460,
        y: 94,
        label: "Disturbance 0.24 unit",
        componentId: "disturbance",
      },
      {
        id: "label",
        kind: "label",
        x: 24,
        y: 28,
        label:
          "Integral action should drive the output back to target after the load step arrives.",
      },
    ],
    learningGoals: [
      "Estimate recovery time after a step disturbance enters the plant.",
      "Compare disturbance amplitude against residual steady-state error.",
      "See when stronger integral action improves rejection but increases effort.",
    ],
    waveform: {
      type: "disturbance-rejection",
      signalOrder: ["setpoint", "output", "error", "control"],
      sampleRateHz: 24,
    },
  },
  {
    id: "saturation-limited-servo",
    title: "Saturation-Limited Servo",
    summary:
      "Practical-limits scenario where actuator saturation slows settling and clips control effort.",
    usageFrequency: "weekly",
    analysisFocus: "practical-limits",
    components: [
      { id: "kp", label: "Kp", kind: "gain", value: 2.8, unit: "gain" },
      { id: "ki", label: "Ki", kind: "gain", value: 1.45, unit: "gain" },
      { id: "kd", label: "Kd", kind: "gain", value: 0.35, unit: "gain" },
      { id: "plantGain", label: "Plant gain", kind: "gain", value: 1.05, unit: "gain" },
      { id: "plantTau", label: "Plant tau", kind: "time-constant", value: 1.3, unit: "s" },
      { id: "setpoint", label: "Setpoint", kind: "amplitude", value: 1.4, unit: "unit" },
      { id: "disturbance", label: "Disturbance", kind: "amplitude", value: 0.1, unit: "unit" },
      { id: "limit", label: "Actuator limit", kind: "limit", value: 1.1, unit: "limit" },
    ],
    scene: [
      { id: "sum", kind: "sum", x: 42, y: 94, label: "Error summer" },
      { id: "controller", kind: "controller", x: 170, y: 94, label: "Kp 2.80", componentId: "kp" },
      {
        id: "actuator",
        kind: "actuator",
        x: 318,
        y: 94,
        label: "Actuator limit 1.10 limit",
        componentId: "limit",
      },
      {
        id: "plant",
        kind: "plant",
        x: 460,
        y: 94,
        label: "Plant gain 1.05",
        componentId: "plantGain",
      },
      {
        id: "label",
        kind: "label",
        x: 24,
        y: 28,
        label:
          "Saturation can dominate the transient even when the unsaturated controller would settle quickly.",
      },
    ],
    learningGoals: [
      "Inspect how actuator clipping lengthens settling time.",
      "Compare the control-effort lane against the actuator limit.",
      "Use the quality flag to identify a practical tuning limit rather than a purely mathematical one.",
    ],
    waveform: {
      type: "saturation-limit",
      signalOrder: ["setpoint", "output", "error", "control"],
      sampleRateHz: 24,
    },
  },
]

export const calculateMetrics = (preset: ControlSystemsPreset): readonly ControlMetric[] => {
  const shape = computeShapeParameters(preset)
  const overshootPercent = shape.target === 0 ? 0 : (shape.overshoot / shape.target) * 100
  const quality = shape.saturated
    ? 74 - overshootPercent * 0.25
    : 92 - overshootPercent * 0.18 - shape.steadyStateError * 9

  return [
    { label: "Rise Time", value: roundTo(shape.riseTimeMs), unit: "ms" },
    { label: "Settling Time", value: roundTo(shape.settlingTimeMs), unit: "ms" },
    { label: "Overshoot", value: roundTo(overshootPercent), unit: "%" },
    { label: "Steady-State Error", value: roundTo(shape.steadyStateError), unit: "unit" },
    { label: "Control Quality", value: roundTo(clamp(quality, 0, 100)), unit: "%" },
  ]
}

export const generateWaveformSamples = (
  preset: ControlSystemsPreset,
  durationMs = DEFAULT_WAVEFORM_DURATION_MS,
  sampleCount = 9,
): readonly ControlWaveformSample[] => {
  const boundedSampleCount = Math.max(2, sampleCount)
  const shape = computeShapeParameters(preset)

  return Array.from({ length: boundedSampleCount }, (_, index) => {
    const phase = boundedSampleCount === 1 ? 1 : index / (boundedSampleCount - 1)
    const timeMs = roundTo(durationMs * phase)
    const normalizedTime = timeMs / Math.max(1, shape.settlingTimeMs)
    const decay = Math.exp(-shape.damping * 3.6 * normalizedTime)
    const oscillation = Math.sin(Math.PI * Math.min(1, normalizedTime))
    const rawOutput = shape.target * (1 - decay) + shape.overshoot * decay * oscillation
    const disturbedOutput = rawOutput - shape.disturbance * Math.exp(-normalizedTime * 2.2)
    const output = roundTo(clamp(disturbedOutput, 0, shape.limit))
    const error = roundTo(
      shape.target - output + shape.steadyStateError * (1 - Math.min(1, normalizedTime)),
    )
    const control = roundTo(
      clamp(
        shape.kp * error + shape.ki * phase + shape.kd * (oscillation * 0.3),
        -shape.limit,
        shape.limit,
      ),
    )

    return {
      timeMs,
      signals: {
        setpoint: roundTo(shape.target),
        output,
        error,
        control,
      },
    }
  })
}

export const buildWorkingCircuit = (
  preset: ControlSystemsPreset,
  overrides: Readonly<Record<string, number>>,
): ControlSystemsPreset => {
  const components = preset.components.map((component) => ({
    ...component,
    value: overrides[component.id] ?? component.value,
  }))
  const componentById = new Map(components.map((component) => [component.id, component]))

  const scene = preset.scene.map((primitive) => {
    if (!primitive.componentId) {
      return primitive
    }

    const component = componentById.get(primitive.componentId)
    if (!component) {
      return primitive
    }

    return {
      ...primitive,
      label: formatComponentValue(component),
    }
  })

  return {
    ...preset,
    components,
    scene,
  }
}
