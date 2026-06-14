#include "visual_electronics_vulkan/rf_microwave_parity.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <numbers>
#include <sstream>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <utility>

#include <nlohmann/json.hpp>

namespace visual_electronics_vulkan {

namespace {

using nlohmann::json;

constexpr double kSpeedOfLightCmPerNs = 29.9792458;

struct RgbaColor {
  float red;
  float green;
  float blue;
  float alpha;
};

constexpr RgbaColor kStrokeColor{0.35686275F, 0.75686276F, 0.84705883F, 1.0F};
constexpr RgbaColor kFillColor{0.83137256F, 0.94509804F, 0.9764706F, 1.0F};
constexpr RgbaColor kLabelColor{0.47058824F, 0.5529412F, 0.6156863F, 1.0F};
constexpr RgbaColor kAccentColor{0.9490196F, 0.6745098F, 0.24705882F, 1.0F};

struct GeometryBuilder {
  double width;
  double height;
  SceneGeometry geometry;

  [[nodiscard]] std::pair<float, float> to_clip_space(const double x, const double y) const {
    const auto clipX = static_cast<float>((x / width) * 2.0 - 1.0);
    const auto clipY = static_cast<float>(1.0 - (y / height) * 2.0);
    return {clipX, clipY};
  }

  void push_line_vertex(const double x, const double y, const RgbaColor& color) {
    const auto [clipX, clipY] = to_clip_space(x, y);
    geometry.lineVertices.insert(
      geometry.lineVertices.end(),
      {clipX, clipY, color.red, color.green, color.blue, color.alpha}
    );
  }

  void push_triangle_vertex(const double x, const double y, const RgbaColor& color) {
    const auto [clipX, clipY] = to_clip_space(x, y);
    geometry.triangleVertices.insert(
      geometry.triangleVertices.end(),
      {clipX, clipY, color.red, color.green, color.blue, color.alpha}
    );
  }

  void add_line(const double x1, const double y1, const double x2, const double y2, const RgbaColor& color) {
    push_line_vertex(x1, y1, color);
    push_line_vertex(x2, y2, color);
  }

  void add_polyline(const std::vector<std::pair<double, double>>& points, const RgbaColor& color) {
    if (points.size() < 2) {
      return;
    }

    for (std::size_t index = 1; index < points.size(); ++index) {
      add_line(points[index - 1].first, points[index - 1].second, points[index].first, points[index].second, color);
    }
  }

  void add_filled_rect(const double x, const double y, const double widthValue, const double heightValue, const RgbaColor& color) {
    push_triangle_vertex(x, y, color);
    push_triangle_vertex(x + widthValue, y, color);
    push_triangle_vertex(x + widthValue, y + heightValue, color);
    push_triangle_vertex(x, y, color);
    push_triangle_vertex(x + widthValue, y + heightValue, color);
    push_triangle_vertex(x, y + heightValue, color);
  }

  void add_label_stub(const std::string& label, const double x, const double y, const RgbaColor& color) {
    if (label.empty()) {
      return;
    }

    const auto widthValue = std::max(18.0, static_cast<double>(label.size()) * 4.0);
    add_line(x, y, x + widthValue, y, color);
    add_filled_rect(x, y - 4.0, std::min(widthValue, 18.0), 4.0, color);
  }
};

template <typename NumericType>
NumericType require_number(const json& value, std::string_view fieldName) {
  if (!value.is_number()) {
    throw std::invalid_argument(std::string(fieldName) + " must be numeric.");
  }

  return value.get<NumericType>();
}

std::string require_string(const json& value, std::string_view fieldName) {
  if (!value.is_string()) {
    throw std::invalid_argument(std::string(fieldName) + " must be a string.");
  }

  return value.get<std::string>();
}

const json& require_field(const json& object, std::string_view fieldName) {
  if (!object.is_object() || !object.contains(fieldName)) {
    throw std::invalid_argument("Missing required field: " + std::string(fieldName));
  }

  return object.at(fieldName);
}

std::vector<std::string> parse_string_array(const json& values, std::string_view fieldName) {
  if (!values.is_array()) {
    throw std::invalid_argument(std::string(fieldName) + " must be an array.");
  }

  std::vector<std::string> result;
  result.reserve(values.size());

  for (const auto& value : values) {
    result.push_back(require_string(value, fieldName));
  }

  return result;
}

RfComponentSpec parse_component(const json& component) {
  return {
    require_string(require_field(component, "id"), "component.id"),
    require_string(require_field(component, "label"), "component.label"),
    require_string(require_field(component, "kind"), "component.kind"),
    require_number<double>(require_field(component, "value"), "component.value"),
    require_string(require_field(component, "unit"), "component.unit")
  };
}

RfScenePrimitive parse_primitive(const json& primitive) {
  RfScenePrimitive parsedPrimitive{
    require_string(require_field(primitive, "id"), "primitive.id"),
    require_string(require_field(primitive, "kind"), "primitive.kind"),
    require_number<double>(require_field(primitive, "x"), "primitive.x"),
    require_number<double>(require_field(primitive, "y"), "primitive.y"),
    0.0,
    0.0,
    {},
    {}
  };

  if (primitive.contains("x2") && !primitive.at("x2").is_null()) {
    parsedPrimitive.x2 = require_number<double>(primitive.at("x2"), "primitive.x2");
  }

  if (primitive.contains("y2") && !primitive.at("y2").is_null()) {
    parsedPrimitive.y2 = require_number<double>(primitive.at("y2"), "primitive.y2");
  }

  if (primitive.contains("label") && !primitive.at("label").is_null()) {
    parsedPrimitive.label = require_string(primitive.at("label"), "primitive.label");
  }

  if (primitive.contains("componentId") && !primitive.at("componentId").is_null()) {
    parsedPrimitive.componentId = require_string(primitive.at("componentId"), "primitive.componentId");
  }

  return parsedPrimitive;
}

RfWaveformProfile parse_waveform(const json& waveform) {
  return {
    require_string(require_field(waveform, "type"), "waveform.type"),
    parse_string_array(require_field(waveform, "signalOrder"), "waveform.signalOrder"),
    require_number<double>(require_field(waveform, "propagationDelayNs"), "waveform.propagationDelayNs")
  };
}

RfSweepProfile parse_sweep(const json& sweep) {
  return {
    require_string(require_field(sweep, "type"), "sweep.type"),
    require_number<double>(require_field(sweep, "startMHz"), "sweep.startMHz"),
    require_number<double>(require_field(sweep, "stopMHz"), "sweep.stopMHz"),
    require_number<int>(require_field(sweep, "sampleCount"), "sweep.sampleCount"),
    parse_string_array(require_field(sweep, "traceOrder"), "sweep.traceOrder")
  };
}

RfCircuitPreset parse_preset(const json& preset) {
  RfCircuitPreset parsedPreset{
    require_string(require_field(preset, "id"), "preset.id"),
    require_string(require_field(preset, "title"), "preset.title"),
    require_string(require_field(preset, "summary"), "preset.summary"),
    require_string(require_field(preset, "usageFrequency"), "preset.usageFrequency"),
    require_string(require_field(preset, "analysisFocus"), "preset.analysisFocus"),
    {},
    {},
    parse_string_array(require_field(preset, "learningGoals"), "preset.learningGoals"),
    parse_waveform(require_field(preset, "waveform")),
    parse_sweep(require_field(preset, "sweep"))
  };

  const auto& components = require_field(preset, "components");
  if (!components.is_array()) {
    throw std::invalid_argument("preset.components must be an array.");
  }

  parsedPreset.components.reserve(components.size());
  for (const auto& component : components) {
    parsedPreset.components.push_back(parse_component(component));
  }

  const auto& scene = require_field(preset, "scene");
  if (!scene.is_array()) {
    throw std::invalid_argument("preset.scene must be an array.");
  }

  parsedPreset.scene.reserve(scene.size());
  for (const auto& primitive : scene) {
    parsedPreset.scene.push_back(parse_primitive(primitive));
  }

  return parsedPreset;
}

RfMetricFixture parse_metric_fixture(const json& metric) {
  return {
    require_string(require_field(metric, "label"), "metric.label"),
    require_number<double>(require_field(metric, "value"), "metric.value"),
    require_string(require_field(metric, "unit"), "metric.unit")
  };
}

RfWaveformCheckpoint parse_waveform_checkpoint(const json& checkpoint) {
  RfWaveformCheckpoint parsedCheckpoint{
    require_number<int>(require_field(checkpoint, "sampleIndex"), "checkpoint.sampleIndex"),
    {}
  };

  const auto& expectedSignals = require_field(checkpoint, "expectedSignals");
  if (!expectedSignals.is_object()) {
    throw std::invalid_argument("checkpoint.expectedSignals must be an object.");
  }

  for (auto signalIterator = expectedSignals.begin(); signalIterator != expectedSignals.end(); ++signalIterator) {
    parsedCheckpoint.expectedSignals.emplace(
      signalIterator.key(),
      require_number<double>(signalIterator.value(), "checkpoint.expectedSignals[signal]")
    );
  }

  return parsedCheckpoint;
}

RfSweepCheckpoint parse_sweep_checkpoint(const json& checkpoint) {
  RfSweepCheckpoint parsedCheckpoint{
    require_number<int>(require_field(checkpoint, "sampleIndex"), "checkpoint.sampleIndex"),
    {}
  };

  const auto& expectedTraces = require_field(checkpoint, "expectedTraces");
  if (!expectedTraces.is_object()) {
    throw std::invalid_argument("checkpoint.expectedTraces must be an object.");
  }

  for (auto traceIterator = expectedTraces.begin(); traceIterator != expectedTraces.end(); ++traceIterator) {
    parsedCheckpoint.expectedTraces.emplace(
      traceIterator.key(),
      require_number<double>(traceIterator.value(), "checkpoint.expectedTraces[trace]")
    );
  }

  return parsedCheckpoint;
}

RfParityFixture parse_fixture(const json& fixture) {
  RfParityFixture parsedFixture{
    require_string(require_field(fixture, "presetId"), "fixture.presetId"),
    {},
    require_number<int>(require_field(fixture, "waveformSampleCount"), "fixture.waveformSampleCount"),
    require_number<double>(require_field(fixture, "waveformDurationNs"), "fixture.waveformDurationNs"),
    {},
    require_number<int>(require_field(fixture, "sweepSampleCount"), "fixture.sweepSampleCount"),
    {}
  };

  const auto& metrics = require_field(fixture, "expectedMetrics");
  if (!metrics.is_array()) {
    throw std::invalid_argument("fixture.expectedMetrics must be an array.");
  }

  parsedFixture.expectedMetrics.reserve(metrics.size());
  for (const auto& metric : metrics) {
    parsedFixture.expectedMetrics.push_back(parse_metric_fixture(metric));
  }

  const auto& waveformCheckpoints = require_field(fixture, "waveformCheckpoints");
  if (!waveformCheckpoints.is_array()) {
    throw std::invalid_argument("fixture.waveformCheckpoints must be an array.");
  }

  parsedFixture.waveformCheckpoints.reserve(waveformCheckpoints.size());
  for (const auto& checkpoint : waveformCheckpoints) {
    parsedFixture.waveformCheckpoints.push_back(parse_waveform_checkpoint(checkpoint));
  }

  const auto& sweepCheckpoints = require_field(fixture, "sweepCheckpoints");
  if (!sweepCheckpoints.is_array()) {
    throw std::invalid_argument("fixture.sweepCheckpoints must be an array.");
  }

  parsedFixture.sweepCheckpoints.reserve(sweepCheckpoints.size());
  for (const auto& checkpoint : sweepCheckpoints) {
    parsedFixture.sweepCheckpoints.push_back(parse_sweep_checkpoint(checkpoint));
  }

  return parsedFixture;
}

RfParityPack parse_parity_pack_json(const json& parsedJson) {
  RfParityPack parityPack{
    require_string(require_field(parsedJson, "formatVersion"), "formatVersion"),
    require_string(require_field(parsedJson, "domain"), "domain"),
    require_string(require_field(parsedJson, "generatedAt"), "generatedAt"),
    {},
    {}
  };

  const auto& presets = require_field(parsedJson, "presets");
  if (!presets.is_array()) {
    throw std::invalid_argument("presets must be an array.");
  }

  parityPack.presets.reserve(presets.size());
  for (const auto& preset : presets) {
    parityPack.presets.push_back(parse_preset(preset));
  }

  const auto& fixtures = require_field(parsedJson, "fixtures");
  if (!fixtures.is_array()) {
    throw std::invalid_argument("fixtures must be an array.");
  }

  parityPack.fixtures.reserve(fixtures.size());
  for (const auto& fixture : fixtures) {
    parityPack.fixtures.push_back(parse_fixture(fixture));
  }

  return parityPack;
}

json serialize_component(const RfComponentSpec& component) {
  return json{{"id", component.id}, {"label", component.label}, {"kind", component.kind}, {"value", component.value}, {"unit", component.unit}};
}

json serialize_primitive(const RfScenePrimitive& primitive) {
  auto serialized = json{{"id", primitive.id}, {"kind", primitive.kind}, {"x", primitive.x}, {"y", primitive.y}, {"x2", primitive.x2}, {"y2", primitive.y2}, {"label", primitive.label.empty() ? json(nullptr) : json(primitive.label)}, {"componentId", primitive.componentId.empty() ? json(nullptr) : json(primitive.componentId)}};

  if (primitive.x2 == 0.0) {
    serialized["x2"] = nullptr;
  }

  if (primitive.y2 == 0.0) {
    serialized["y2"] = nullptr;
  }

  return serialized;
}

json serialize_waveform(const RfWaveformProfile& waveform) {
  return json{{"type", waveform.type}, {"signalOrder", waveform.signalOrder}, {"propagationDelayNs", waveform.propagationDelayNs}};
}

json serialize_sweep(const RfSweepProfile& sweep) {
  return json{{"type", sweep.type}, {"startMHz", sweep.startMHz}, {"stopMHz", sweep.stopMHz}, {"sampleCount", sweep.sampleCount}, {"traceOrder", sweep.traceOrder}};
}

json serialize_preset(const RfCircuitPreset& preset) {
  json components = json::array();
  for (const auto& component : preset.components) {
    components.push_back(serialize_component(component));
  }

  json scene = json::array();
  for (const auto& primitive : preset.scene) {
    scene.push_back(serialize_primitive(primitive));
  }

  return json{{"id", preset.id}, {"title", preset.title}, {"summary", preset.summary}, {"usageFrequency", preset.usageFrequency}, {"analysisFocus", preset.analysisFocus}, {"components", components}, {"scene", scene}, {"learningGoals", preset.learningGoals}, {"waveform", serialize_waveform(preset.waveform)}, {"sweep", serialize_sweep(preset.sweep)}};
}

json serialize_metric_fixture(const RfMetricFixture& metric) {
  return json{{"label", metric.label}, {"value", metric.value}, {"unit", metric.unit}};
}

json serialize_waveform_checkpoint(const RfWaveformCheckpoint& checkpoint) {
  return json{{"sampleIndex", checkpoint.sampleIndex}, {"expectedSignals", checkpoint.expectedSignals}};
}

json serialize_sweep_checkpoint(const RfSweepCheckpoint& checkpoint) {
  return json{{"sampleIndex", checkpoint.sampleIndex}, {"expectedTraces", checkpoint.expectedTraces}};
}

json serialize_fixture(const RfParityFixture& fixture) {
  json metrics = json::array();
  for (const auto& metric : fixture.expectedMetrics) {
    metrics.push_back(serialize_metric_fixture(metric));
  }

  json waveformCheckpoints = json::array();
  for (const auto& checkpoint : fixture.waveformCheckpoints) {
    waveformCheckpoints.push_back(serialize_waveform_checkpoint(checkpoint));
  }

  json sweepCheckpoints = json::array();
  for (const auto& checkpoint : fixture.sweepCheckpoints) {
    sweepCheckpoints.push_back(serialize_sweep_checkpoint(checkpoint));
  }

  return json{{"presetId", fixture.presetId}, {"expectedMetrics", metrics}, {"waveformSampleCount", fixture.waveformSampleCount}, {"waveformDurationNs", fixture.waveformDurationNs}, {"waveformCheckpoints", waveformCheckpoints}, {"sweepSampleCount", fixture.sweepSampleCount}, {"sweepCheckpoints", sweepCheckpoints}};
}

json serialize_parity_pack_json(const RfParityPack& parityPack) {
  json presets = json::array();
  for (const auto& preset : parityPack.presets) {
    presets.push_back(serialize_preset(preset));
  }

  json fixtures = json::array();
  for (const auto& fixture : parityPack.fixtures) {
    fixtures.push_back(serialize_fixture(fixture));
  }

  return json{{"formatVersion", parityPack.formatVersion}, {"domain", parityPack.domain}, {"generatedAt", parityPack.generatedAt}, {"presets", presets}, {"fixtures", fixtures}};
}

double round_value(const double value, const int digits = 3) {
  const auto multiplier = std::pow(10.0, static_cast<double>(digits));
  return std::round(value * multiplier) / multiplier;
}

double clamp_value(const double value, const double minValue, const double maxValue) {
  return std::min(std::max(value, minValue), maxValue);
}

double get_component_value(const RfCircuitPreset& preset, std::string_view componentId) {
  for (const auto& component : preset.components) {
    if (component.id == componentId) {
      return component.value;
    }
  }

  return 0.0;
}

double sanitize_component_value(const std::string& kind, const std::string& unit, const double value) {
  if (kind == "impedance" || kind == "capacitance" || kind == "inductance" || kind == "frequency" || kind == "bandwidth" || kind == "length") {
    return round_value(std::max(value, 0.001));
  }

  if (kind == "velocity-factor" || kind == "modulation-index" || kind == "efficiency") {
    if (unit == "ratio") {
      return round_value(std::max(value, 1.0));
    }

    return round_value(clamp_value(value, 0.0, 100.0));
  }

  return round_value(value);
}

std::string format_component_value(const double value, const std::string& unit) {
  std::ostringstream stream;
  stream.setf(std::ios::fixed);
  stream.precision(2);

  if (unit == "ratio") {
    stream << round_value(value, 2);
    return stream.str();
  }

  stream << round_value(value, 2);

  if (unit == "%") {
    stream << " %";
  } else {
    stream << ' ' << unit;
  }

  return stream.str();
}

std::string describe_component(const RfComponentSpec& component) {
  return component.label + " " + format_component_value(component.value, component.unit);
}

std::map<std::string, double> sample_impedance_matching_signals(const RfCircuitPreset& preset, const double timeNs) {
  double returnLoss = 20.0;
  for (const auto& metric : calculateMetrics(preset)) {
    if (metric.label == "Return Loss") {
      returnLoss = metric.value;
      break;
    }
  }

  const auto reflection = round_value(std::pow(10.0, -returnLoss / 20.0));
  const auto delivered = round_value(1.0 - reflection);
  return {
    {"incident", 1.0},
    {"reflected", timeNs >= preset.waveform.propagationDelayNs ? reflection : 0.0},
    {"delivered", timeNs >= preset.waveform.propagationDelayNs ? delivered : 0.0}
  };
}

std::map<std::string, double> sample_band_pass_signals(const RfCircuitPreset& preset, const double timeNs) {
  const auto centerFrequencyMHz = get_component_value(preset, "fc");
  const auto insertionLoss = get_component_value(preset, "il");
  const auto amplitudeScale = std::pow(10.0, -insertionLoss / 20.0);
  const auto radians = ((2.0 * std::numbers::pi_v<double> * centerFrequencyMHz) / 1000.0) * timeNs;
  const auto input = round_value(std::sin(radians), 4);

  return {
    {"vin", input},
    {"vout", timeNs >= preset.waveform.propagationDelayNs ? round_value(input * amplitudeScale, 4) : 0.0}
  };
}

std::map<std::string, double> sample_transmission_line_signals(const RfCircuitPreset& preset, const double timeNs) {
  double delayNs = 1.0;
  double reflection = 0.333;
  for (const auto& metric : calculateMetrics(preset)) {
    if (metric.label == "Delay") {
      delayNs = metric.value;
    }
    if (metric.label == "Reflection Magnitude") {
      reflection = metric.value;
    }
  }

  return {
    {"vin", 1.0},
    {"vload", timeNs >= delayNs ? round_value(1.0 + reflection, 3) : 0.0},
    {"vrefl", timeNs >= delayNs * 2.0 ? reflection : 0.0}
  };
}

std::map<std::string, double> sample_amplifier_signals(const RfCircuitPreset& preset, const double timeNs) {
  const auto frequencyMHz = get_component_value(preset, "fin");
  const auto gainLinear = std::pow(10.0, get_component_value(preset, "gain") / 20.0);
  const auto radians = ((2.0 * std::numbers::pi_v<double> * frequencyMHz) / 1000.0) * timeNs;
  const auto input = round_value(0.2 * std::sin(radians), 4);

  return {
    {"vin", input},
    {"vout", timeNs >= preset.waveform.propagationDelayNs ? round_value(input * gainLinear, 4) : 0.0}
  };
}

std::map<std::string, double> sample_mixer_signals(const RfCircuitPreset& preset, const double timeNs) {
  const auto rfFrequency = get_component_value(preset, "rf");
  const auto loFrequency = get_component_value(preset, "lo");
  const auto ifFrequency = std::abs(rfFrequency - loFrequency);
  const auto rf = round_value(std::sin(((2.0 * std::numbers::pi_v<double> * rfFrequency) / 1000.0) * timeNs), 4);
  const auto lo = round_value(std::sin(((2.0 * std::numbers::pi_v<double> * loFrequency) / 1000.0) * timeNs), 4);
  const auto ifAmplitude = std::pow(10.0, -get_component_value(preset, "loss") / 20.0);

  return {
    {"rf", rf},
    {"lo", lo},
    {"if", timeNs >= preset.waveform.propagationDelayNs ? round_value(ifAmplitude * std::cos(((2.0 * std::numbers::pi_v<double> * ifFrequency) / 1000.0) * timeNs), 4) : 0.0}
  };
}

std::map<std::string, double> sample_modulation_signals(const RfCircuitPreset& preset, const double timeNs) {
  const auto carrierFrequency = get_component_value(preset, "carrier");
  const auto toneFrequency = get_component_value(preset, "tone");
  const auto modulationDepth = get_component_value(preset, "depth") / 100.0;
  const auto envelope = round_value(1.0 + modulationDepth * std::cos(((2.0 * std::numbers::pi_v<double> * toneFrequency) / 1000.0) * timeNs), 4);

  return {
    {"envelope", envelope},
    {"rf", round_value(envelope * std::cos(((2.0 * std::numbers::pi_v<double> * carrierFrequency) / 1000.0) * timeNs), 4)}
  };
}

std::map<std::string, double> sample_antenna_signals(const RfCircuitPreset& preset, const double timeNs) {
  const auto efficiency = get_component_value(preset, "eff") / 100.0;
  const auto swr = get_component_value(preset, "swr");
  const auto reflection = round_value((swr - 1.0) / (swr + 1.0));

  return {
    {"feed", 1.0},
    {"reflected", timeNs >= preset.waveform.propagationDelayNs ? reflection : 0.0},
    {"field", timeNs >= preset.waveform.propagationDelayNs ? round_value((1.0 - reflection) * efficiency) : 0.0}
  };
}

std::map<std::string, double> sample_signals_at_time(const RfCircuitPreset& preset, const double timeNs) {
  if (preset.waveform.type == "impedance-matching") {
    return sample_impedance_matching_signals(preset, timeNs);
  }

  if (preset.waveform.type == "band-pass-filter") {
    return sample_band_pass_signals(preset, timeNs);
  }

  if (preset.waveform.type == "transmission-line") {
    return sample_transmission_line_signals(preset, timeNs);
  }

  if (preset.waveform.type == "rf-amplifier") {
    return sample_amplifier_signals(preset, timeNs);
  }

  if (preset.waveform.type == "rf-mixer") {
    return sample_mixer_signals(preset, timeNs);
  }

  if (preset.waveform.type == "am-modulation") {
    return sample_modulation_signals(preset, timeNs);
  }

  return sample_antenna_signals(preset, timeNs);
}

std::map<std::string, double> sample_sweep_at_frequency(const RfCircuitPreset& preset, const double frequencyMHz) {
  if (preset.sweep.type == "return-loss-sweep") {
    const auto centerFrequency = get_component_value(preset, "f0");
    double targetReturnLoss = 20.0;
    for (const auto& metric : calculateMetrics(preset)) {
      if (metric.label == "Return Loss") {
        targetReturnLoss = metric.value;
        break;
      }
    }
    const auto normalizedOffset = (frequencyMHz - centerFrequency) / 180.0;
    return {{"returnLossDb", round_value(8.0 + (targetReturnLoss - 8.0) * std::exp(-(normalizedOffset * normalizedOffset) / 2.0))}};
  }

  if (preset.sweep.type == "filter-response") {
    const auto centerFrequency = get_component_value(preset, "fc");
    const auto bandwidth = get_component_value(preset, "bw");
    const auto insertionLoss = get_component_value(preset, "il");
    const auto normalizedOffset = std::abs(frequencyMHz - centerFrequency) / std::max(bandwidth, 1.0);
    return {{"gainDb", round_value(insertionLoss * -1.0 - 12.0 * std::min(normalizedOffset, 1.5))}};
  }

  if (preset.sweep.type == "phase-delay") {
    double delayNs = 1.0;
    double reflection = 0.333;
    for (const auto& metric : calculateMetrics(preset)) {
      if (metric.label == "Delay") {
        delayNs = metric.value;
      }
      if (metric.label == "Reflection Magnitude") {
        reflection = metric.value;
      }
    }

    return {
      {"phaseDeg", round_value(-360.0 * frequencyMHz * delayNs / 1000.0, 3)},
      {"returnLossDb", round_value(-20.0 * std::log10(std::max(reflection, 0.0001)), 3)}
    };
  }

  if (preset.sweep.type == "gain-response") {
    const auto centerFrequency = get_component_value(preset, "fin");
    const auto gain = get_component_value(preset, "gain");
    const auto normalizedOffset = std::abs(frequencyMHz - centerFrequency) / 400.0;
    return {{"gainDb", round_value(gain - 3.0 * normalizedOffset)}};
  }

  if (preset.sweep.type == "conversion-response") {
    const auto rfFrequency = get_component_value(preset, "rf");
    const auto loss = get_component_value(preset, "loss");
    const auto normalizedOffset = (frequencyMHz - rfFrequency) / 50.0;
    return {{"conversionGainDb", round_value(-loss - std::abs(normalizedOffset) * 3.0)}};
  }

  if (preset.sweep.type == "spectrum-response") {
    const auto carrier = get_component_value(preset, "carrier");
    const auto tone = get_component_value(preset, "tone");
    const auto modulationDepth = get_component_value(preset, "depth") / 100.0;
    const auto sidebandLevelDb = round_value(20.0 * std::log10(std::max(modulationDepth / 2.0, 0.0001)), 3);

    if (std::abs(frequencyMHz - carrier) < 0.001) {
      return {{"levelDb", 0.0}};
    }

    if (std::abs(frequencyMHz - (carrier - tone)) < 0.001 || std::abs(frequencyMHz - (carrier + tone)) < 0.001) {
      return {{"levelDb", sidebandLevelDb}};
    }

    return {{"levelDb", -40.0}};
  }

  const auto centerFrequency = get_component_value(preset, "freq");
  const auto peakGain = get_component_value(preset, "gain");
  double peakReturnLoss = 10.0;
  for (const auto& metric : calculateMetrics(preset)) {
    if (metric.label == "Return Loss") {
      peakReturnLoss = metric.value;
      break;
    }
  }
  const auto normalizedOffset = (frequencyMHz - centerFrequency) / 120.0;
  const auto shape = std::exp(-(normalizedOffset * normalizedOffset) / 2.0);

  return {
    {"gainDbi", round_value(1.4 + (peakGain - 1.4) * shape)},
    {"returnLossDb", round_value(7.0 + (peakReturnLoss - 7.0) * shape)}
  };
}

void append_port_geometry(GeometryBuilder& builder, const RfScenePrimitive& primitive) {
  builder.add_filled_rect(primitive.x, primitive.y, 84.0, 28.0, kFillColor);
  builder.add_polyline(
    {
      {primitive.x, primitive.y},
      {primitive.x + 84.0, primitive.y},
      {primitive.x + 84.0, primitive.y + 28.0},
      {primitive.x, primitive.y + 28.0},
      {primitive.x, primitive.y}
    },
    kStrokeColor
  );
  builder.add_line(primitive.x + 84.0, primitive.y + 14.0, primitive.x + 108.0, primitive.y + 14.0, kStrokeColor);

  if (!primitive.label.empty()) {
    builder.add_label_stub(primitive.label, primitive.x + 6.0, primitive.y - 10.0, kLabelColor);
  }
}

void append_block_geometry(GeometryBuilder& builder, const RfScenePrimitive& primitive, const double widthValue, const double heightValue) {
  builder.add_filled_rect(primitive.x, primitive.y, widthValue, heightValue, kAccentColor);
  builder.add_polyline(
    {
      {primitive.x, primitive.y},
      {primitive.x + widthValue, primitive.y},
      {primitive.x + widthValue, primitive.y + heightValue},
      {primitive.x, primitive.y + heightValue},
      {primitive.x, primitive.y}
    },
    kStrokeColor
  );

  if (!primitive.label.empty()) {
    builder.add_label_stub(primitive.label, primitive.x + 8.0, primitive.y + heightValue / 2.0, kLabelColor);
  }
}

void append_transmission_line_geometry(GeometryBuilder& builder, const RfScenePrimitive& primitive) {
  const auto endX = primitive.x2 == 0.0 ? primitive.x + 160.0 : primitive.x2;
  const auto endY = primitive.y2 == 0.0 ? primitive.y : primitive.y2;
  const auto span = endX - primitive.x;

  builder.add_line(primitive.x, primitive.y - 8.0, endX, endY - 8.0, kStrokeColor);
  builder.add_line(primitive.x, primitive.y + 8.0, endX, endY + 8.0, kStrokeColor);
  builder.add_line(primitive.x, primitive.y - 8.0, primitive.x, primitive.y + 8.0, kStrokeColor);
  builder.add_line(endX, endY - 8.0, endX, endY + 8.0, kStrokeColor);

  for (int index = 1; index < 5; ++index) {
    const auto markerX = primitive.x + span * static_cast<double>(index) / 5.0;
    builder.add_line(markerX, primitive.y - 8.0, markerX, primitive.y + 8.0, kAccentColor);
  }

  if (!primitive.label.empty()) {
    builder.add_label_stub(primitive.label, primitive.x + 8.0, primitive.y - 24.0, kLabelColor);
  }
}

void append_antenna_geometry(GeometryBuilder& builder, const RfScenePrimitive& primitive) {
  builder.add_line(primitive.x, primitive.y + 38.0, primitive.x, primitive.y + 70.0, kStrokeColor);
  builder.add_line(primitive.x, primitive.y + 38.0, primitive.x - 18.0, primitive.y + 12.0, kStrokeColor);
  builder.add_line(primitive.x, primitive.y + 38.0, primitive.x + 18.0, primitive.y + 12.0, kStrokeColor);
  builder.push_triangle_vertex(primitive.x, primitive.y, kAccentColor);
  builder.push_triangle_vertex(primitive.x - 14.0, primitive.y + 24.0, kAccentColor);
  builder.push_triangle_vertex(primitive.x + 14.0, primitive.y + 24.0, kAccentColor);

  if (!primitive.label.empty()) {
    builder.add_label_stub(primitive.label, primitive.x + 12.0, primitive.y + 10.0, kLabelColor);
  }
}

void append_label_geometry(GeometryBuilder& builder, const RfScenePrimitive& primitive) {
  if (!primitive.label.empty()) {
    builder.add_label_stub(primitive.label, primitive.x, primitive.y, kLabelColor);
  }
}

}  // namespace

RfParityPack parseRfParityPack(const std::string& serializedParityPack) {
  RfParityPack parityPack = parse_parity_pack_json(json::parse(serializedParityPack));
  validateRfParityPack(parityPack);
  return parityPack;
}

RfParityPack loadRfParityPack(const std::filesystem::path& parityPackPath) {
  std::ifstream parityPackFile(parityPackPath);
  if (!parityPackFile) {
    throw std::runtime_error("Unable to open RF parity pack at " + parityPackPath.string());
  }

  std::stringstream buffer;
  buffer << parityPackFile.rdbuf();
  return parseRfParityPack(buffer.str());
}

std::string serializeRfParityPack(const RfParityPack& parityPack) {
  validateRfParityPack(parityPack);
  return serialize_parity_pack_json(parityPack).dump(2) + '\n';
}

void saveRfParityPack(const RfParityPack& parityPack, const std::filesystem::path& parityPackPath) {
  std::ofstream parityPackFile(parityPackPath);
  if (!parityPackFile) {
    throw std::runtime_error("Unable to write RF parity pack to " + parityPackPath.string());
  }

  parityPackFile << serializeRfParityPack(parityPack);
}

IndexedRfParityPack indexRfParityPack(RfParityPack parityPack) {
  validateRfParityPack(parityPack);

  IndexedRfParityPack indexedParityPack{std::move(parityPack), {}, {}};
  for (const auto& preset : indexedParityPack.parityPack.presets) {
    indexedParityPack.presetsById.emplace(preset.id, &preset);
  }

  for (const auto& fixture : indexedParityPack.parityPack.fixtures) {
    if (!indexedParityPack.presetsById.contains(fixture.presetId)) {
      throw std::invalid_argument("Parity fixture presetId " + fixture.presetId + " is missing from presets.");
    }

    indexedParityPack.fixturesByPresetId.emplace(fixture.presetId, &fixture);
  }

  return indexedParityPack;
}

void validateRfParityPack(const RfParityPack& parityPack) {
  if (parityPack.formatVersion != "phase-7-rf-microwave-v1") {
    throw std::invalid_argument("RF parity pack formatVersion must be phase-7-rf-microwave-v1.");
  }

  if (parityPack.domain != "rf-microwave") {
    throw std::invalid_argument("RF parity pack domain must be rf-microwave.");
  }

  if (parityPack.generatedAt.empty()) {
    throw std::invalid_argument("RF parity pack generatedAt must be present.");
  }

  if (parityPack.presets.empty()) {
    throw std::invalid_argument("RF parity pack must include at least one preset.");
  }

  if (parityPack.fixtures.empty()) {
    throw std::invalid_argument("RF parity pack must include at least one fixture.");
  }

  std::map<std::string, bool> presetIds;
  for (const auto& preset : parityPack.presets) {
    if (preset.id.empty()) {
      throw std::invalid_argument("RF preset id must not be empty.");
    }

    presetIds.emplace(preset.id, true);
  }

  for (const auto& fixture : parityPack.fixtures) {
    if (fixture.presetId.empty()) {
      throw std::invalid_argument("RF parity fixture presetId must not be empty.");
    }

    if (!presetIds.contains(fixture.presetId)) {
      throw std::invalid_argument("Parity fixture presetId " + fixture.presetId + " is missing from presets.");
    }

    if (fixture.waveformSampleCount <= 0) {
      throw std::invalid_argument("Each RF parity fixture must include a positive waveformSampleCount.");
    }

    if (fixture.waveformCheckpoints.empty()) {
      throw std::invalid_argument("Each RF parity fixture must include waveform checkpoints.");
    }

    if (fixture.sweepSampleCount <= 0) {
      throw std::invalid_argument("Each RF parity fixture must include a positive sweepSampleCount.");
    }

    if (fixture.sweepCheckpoints.empty()) {
      throw std::invalid_argument("Each RF parity fixture must include sweep checkpoints.");
    }
  }
}

SceneGeometry buildSceneGeometry(
  const double width,
  const double height,
  const std::vector<RfScenePrimitive>& primitives
) {
  GeometryBuilder builder{width, height, {}};

  for (const auto& primitive : primitives) {
    if (primitive.kind == "port") {
      append_port_geometry(builder, primitive);
      continue;
    }

    if (primitive.kind == "block") {
      append_block_geometry(builder, primitive, 96.0, 36.0);
      continue;
    }

    if (primitive.kind == "transmission-line") {
      append_transmission_line_geometry(builder, primitive);
      continue;
    }

    if (primitive.kind == "antenna") {
      append_antenna_geometry(builder, primitive);
      continue;
    }

    if (primitive.kind == "label") {
      append_label_geometry(builder, primitive);
    }
  }

  return builder.geometry;
}

std::vector<RfMetric> calculateMetrics(const RfCircuitPreset& preset) {
  if (preset.id == "impedance-matching-l-network") {
    const auto sourceImpedance = get_component_value(preset, "zs");
    const auto loadImpedance = get_component_value(preset, "zl");
    const auto centerFrequency = get_component_value(preset, "f0");
    const auto returnLoss = round_value(24.0 - std::abs(sourceImpedance - loadImpedance) * 0.1);
    const auto reflection = std::pow(10.0, -returnLoss / 20.0);
    const auto vswr = round_value((1.0 + reflection) / (1.0 - reflection));

    return {{"Source Impedance", sourceImpedance, "Ohm"}, {"Load Impedance", loadImpedance, "Ohm"}, {"Center Frequency", centerFrequency, "MHz"}, {"Return Loss", returnLoss, "dB"}, {"VSWR", vswr, "ratio"}};
  }

  if (preset.id == "rf-band-pass-filter") {
    const auto centerFrequency = get_component_value(preset, "fc");
    const auto bandwidth = get_component_value(preset, "bw");
    const auto insertionLoss = get_component_value(preset, "il");

    return {{"Center Frequency", centerFrequency, "MHz"}, {"Bandwidth", bandwidth, "MHz"}, {"Loaded Q", round_value(centerFrequency / bandwidth), "ratio"}, {"Insertion Loss", insertionLoss, "dB"}};
  }

  if (preset.id == "transmission-line-mismatch") {
    const auto lengthCm = get_component_value(preset, "length");
    const auto velocityFactor = get_component_value(preset, "vf") / 100.0;
    const auto characteristicImpedance = get_component_value(preset, "z0");
    const auto loadImpedance = get_component_value(preset, "zl");
    const auto delayNs = round_value(lengthCm / (std::max(velocityFactor, 0.01) * kSpeedOfLightCmPerNs));
    const auto reflection = round_value(std::abs((loadImpedance - characteristicImpedance) / (loadImpedance + characteristicImpedance)));
    const auto vswr = round_value((1.0 + reflection) / std::max(1.0 - reflection, 0.001));

    return {{"Delay", delayNs, "ns"}, {"Reflection Magnitude", reflection, "ratio"}, {"VSWR", vswr, "ratio"}, {"Characteristic Impedance", characteristicImpedance, "Ohm"}};
  }

  if (preset.id == "rf-gain-stage") {
    const auto inputPower = get_component_value(preset, "pin");
    const auto gain = get_component_value(preset, "gain");
    const auto noiseFigure = get_component_value(preset, "nf");
    const auto p1db = get_component_value(preset, "p1db");

    return {{"Input Power", inputPower, "dBm"}, {"Small-Signal Gain", gain, "dB"}, {"Output Power", std::min(inputPower + gain, p1db), "dBm"}, {"Noise Figure", noiseFigure, "dB"}};
  }

  if (preset.id == "mixer-downconversion") {
    const auto rfFrequency = get_component_value(preset, "rf");
    const auto loFrequency = get_component_value(preset, "lo");
    const auto conversionLoss = get_component_value(preset, "loss");

    return {{"RF Frequency", rfFrequency, "MHz"}, {"LO Frequency", loFrequency, "MHz"}, {"IF Frequency", std::abs(rfFrequency - loFrequency), "MHz"}, {"Conversion Loss", conversionLoss, "dB"}};
  }

  if (preset.id == "am-modulation-link") {
    const auto carrierFrequency = get_component_value(preset, "carrier");
    const auto toneFrequency = get_component_value(preset, "tone");
    const auto modulationDepth = get_component_value(preset, "depth");

    return {{"Carrier Frequency", carrierFrequency, "MHz"}, {"Tone Frequency", toneFrequency, "MHz"}, {"Modulation Depth", modulationDepth, "%"}, {"Sideband Spacing", toneFrequency, "MHz"}};
  }

  if (preset.id == "antenna-match-basics") {
    const auto frequency = get_component_value(preset, "freq");
    const auto gain = get_component_value(preset, "gain");
    const auto efficiency = get_component_value(preset, "eff");
    const auto swr = get_component_value(preset, "swr");
    const auto reflection = (swr - 1.0) / std::max(swr + 1.0, 0.001);

    return {{"Center Frequency", frequency, "MHz"}, {"Gain", gain, "dBi"}, {"Efficiency", efficiency, "%"}, {"Return Loss", round_value(-20.0 * std::log10(std::max(reflection, 0.0001))), "dB"}};
  }

  return {};
}

std::vector<RfWaveformSample> generateWaveformSamples(const RfCircuitPreset& preset, const double durationNs, const std::size_t sampleCount) {
  const auto safeDurationNs = std::max(durationNs, 1.0);
  const auto safeSampleCount = std::max<std::size_t>(sampleCount, 8U);
  const auto step = safeDurationNs / static_cast<double>(safeSampleCount - 1U);

  std::vector<RfWaveformSample> samples;
  samples.reserve(safeSampleCount);

  for (std::size_t index = 0; index < safeSampleCount; ++index) {
    const auto timeNs = static_cast<double>(index) * step;
    samples.push_back({timeNs, sample_signals_at_time(preset, timeNs)});
  }

  return samples;
}

std::vector<RfSweepSample> generateSweepSamples(const RfCircuitPreset& preset, const std::size_t sampleCount) {
  const auto requestedSampleCount = sampleCount == 0 ? static_cast<std::size_t>(preset.sweep.sampleCount) : sampleCount;
  const auto safeSampleCount = std::max<std::size_t>(requestedSampleCount, 3U);
  const auto step = (preset.sweep.stopMHz - preset.sweep.startMHz) / static_cast<double>(safeSampleCount - 1U);

  std::vector<RfSweepSample> samples;
  samples.reserve(safeSampleCount);

  for (std::size_t index = 0; index < safeSampleCount; ++index) {
    const auto frequencyMHz = preset.sweep.startMHz + step * static_cast<double>(index);
    samples.push_back({frequencyMHz, sample_sweep_at_frequency(preset, frequencyMHz)});
  }

  return samples;
}

RfCircuitPreset buildWorkingCircuit(const RfCircuitPreset& preset, const std::map<std::string, double>& componentValues) {
  RfCircuitPreset workingCircuit = preset;

  for (auto& component : workingCircuit.components) {
    const auto overrideIterator = componentValues.find(component.id);
    if (overrideIterator == componentValues.end()) {
      continue;
    }

    component.value = sanitize_component_value(component.kind, component.unit, overrideIterator->second);
  }

  std::map<std::string, const RfComponentSpec*> componentMap;
  for (const auto& component : workingCircuit.components) {
    componentMap.emplace(component.id, &component);
  }

  for (auto& primitive : workingCircuit.scene) {
    if (primitive.componentId.empty()) {
      continue;
    }

    const auto componentIterator = componentMap.find(primitive.componentId);
    if (componentIterator == componentMap.end()) {
      continue;
    }

    primitive.label = describe_component(*componentIterator->second);
  }

  return workingCircuit;
}

}  // namespace visual_electronics_vulkan