#include "visual_electronics_vulkan/mixed_signal_parity.hpp"

#include <fstream>
#include <cmath>
#include <algorithm>
#include <limits>
#include <numbers>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <utility>

#include <nlohmann/json.hpp>

namespace visual_electronics_vulkan {

namespace {

using nlohmann::json;

constexpr double kDefaultSupplyVoltage = 5.0;
constexpr double kAdcMaxCode = 7.0;

struct RgbaColor {
  float red;
  float green;
  float blue;
  float alpha;
};

constexpr RgbaColor kStrokeColor{0.3254902F, 0.6862745F, 0.56078434F, 1.0F};
constexpr RgbaColor kFillColor{0.8392157F, 0.9411765F, 0.9019608F, 1.0F};
constexpr RgbaColor kLabelColor{0.43529412F, 0.54901963F, 0.5058824F, 1.0F};
constexpr RgbaColor kAccentColor{0.9254902F, 0.61960787F, 0.22745098F, 1.0F};
constexpr std::array<RgbaColor, 5> kWaveformSignalColors{{
  RgbaColor{0.98039216F, 0.7254902F, 0.25882354F, 1.0F},
  RgbaColor{0.34901962F, 0.7176471F, 0.92156863F, 1.0F},
  RgbaColor{0.92941177F, 0.4862745F, 0.5647059F, 1.0F},
  RgbaColor{0.4862745F, 0.8392157F, 0.62352943F, 1.0F},
  RgbaColor{0.7411765F, 0.6039216F, 0.9607843F, 1.0F},
}};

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

MixedSignalComponentSpec parse_component(const json& component) {
  return {
    require_string(require_field(component, "id"), "component.id"),
    require_string(require_field(component, "label"), "component.label"),
    require_string(require_field(component, "kind"), "component.kind"),
    require_number<double>(require_field(component, "value"), "component.value"),
    require_string(require_field(component, "unit"), "component.unit")
  };
}

MixedSignalScenePrimitive parse_primitive(const json& primitive) {
  MixedSignalScenePrimitive parsedPrimitive{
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

MixedSignalWaveformProfile parse_waveform(const json& waveform) {
  return {
    require_string(require_field(waveform, "type"), "waveform.type"),
    parse_string_array(require_field(waveform, "signalOrder"), "waveform.signalOrder"),
    require_number<double>(require_field(waveform, "propagationDelayUs"), "waveform.propagationDelayUs")
  };
}

MixedSignalCircuitPreset parse_preset(const json& preset) {
  MixedSignalCircuitPreset parsedPreset{
    require_string(require_field(preset, "id"), "preset.id"),
    require_string(require_field(preset, "title"), "preset.title"),
    require_string(require_field(preset, "summary"), "preset.summary"),
    require_string(require_field(preset, "usageFrequency"), "preset.usageFrequency"),
    require_string(require_field(preset, "analysisFocus"), "preset.analysisFocus"),
    {},
    {},
    parse_string_array(require_field(preset, "learningGoals"), "preset.learningGoals"),
    parse_waveform(require_field(preset, "waveform"))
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

MixedSignalMetricFixture parse_metric_fixture(const json& metric) {
  return {
    require_string(require_field(metric, "label"), "metric.label"),
    require_number<double>(require_field(metric, "value"), "metric.value"),
    require_string(require_field(metric, "unit"), "metric.unit")
  };
}

MixedSignalWaveformCheckpoint parse_waveform_checkpoint(const json& checkpoint) {
  MixedSignalWaveformCheckpoint parsedCheckpoint{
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

MixedSignalParityFixture parse_fixture(const json& fixture) {
  MixedSignalParityFixture parsedFixture{
    require_string(require_field(fixture, "presetId"), "fixture.presetId"),
    {},
    require_number<int>(require_field(fixture, "waveformSampleCount"), "fixture.waveformSampleCount"),
    require_number<double>(require_field(fixture, "waveformDurationUs"), "fixture.waveformDurationUs"),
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

  const auto& checkpoints = require_field(fixture, "waveformCheckpoints");
  if (!checkpoints.is_array()) {
    throw std::invalid_argument("fixture.waveformCheckpoints must be an array.");
  }

  parsedFixture.waveformCheckpoints.reserve(checkpoints.size());
  for (const auto& checkpoint : checkpoints) {
    parsedFixture.waveformCheckpoints.push_back(parse_waveform_checkpoint(checkpoint));
  }

  return parsedFixture;
}

MixedSignalParityPack parse_parity_pack_json(const json& parsedJson) {
  MixedSignalParityPack parityPack{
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

json serialize_component(const MixedSignalComponentSpec& component) {
  return json{{"id", component.id}, {"label", component.label}, {"kind", component.kind}, {"value", component.value}, {"unit", component.unit}};
}

json serialize_primitive(const MixedSignalScenePrimitive& primitive) {
  auto serialized = json{{"id", primitive.id}, {"kind", primitive.kind}, {"x", primitive.x}, {"y", primitive.y}, {"x2", primitive.x2}, {"y2", primitive.y2}, {"label", primitive.label.empty() ? json(nullptr) : json(primitive.label)}, {"componentId", primitive.componentId.empty() ? json(nullptr) : json(primitive.componentId)}};

  if (primitive.x2 == 0.0) {
    serialized["x2"] = nullptr;
  }

  if (primitive.y2 == 0.0) {
    serialized["y2"] = nullptr;
  }

  return serialized;
}

json serialize_waveform(const MixedSignalWaveformProfile& waveform) {
  return json{{"type", waveform.type}, {"signalOrder", waveform.signalOrder}, {"propagationDelayUs", waveform.propagationDelayUs}};
}

json serialize_preset(const MixedSignalCircuitPreset& preset) {
  json components = json::array();
  for (const auto& component : preset.components) {
    components.push_back(serialize_component(component));
  }

  json scene = json::array();
  for (const auto& primitive : preset.scene) {
    scene.push_back(serialize_primitive(primitive));
  }

  return json{{"id", preset.id}, {"title", preset.title}, {"summary", preset.summary}, {"usageFrequency", preset.usageFrequency}, {"analysisFocus", preset.analysisFocus}, {"components", components}, {"scene", scene}, {"learningGoals", preset.learningGoals}, {"waveform", serialize_waveform(preset.waveform)}};
}

json serialize_metric_fixture(const MixedSignalMetricFixture& metric) {
  return json{{"label", metric.label}, {"value", metric.value}, {"unit", metric.unit}};
}

json serialize_waveform_checkpoint(const MixedSignalWaveformCheckpoint& checkpoint) {
  return json{{"sampleIndex", checkpoint.sampleIndex}, {"expectedSignals", checkpoint.expectedSignals}};
}

json serialize_fixture(const MixedSignalParityFixture& fixture) {
  json metrics = json::array();
  for (const auto& metric : fixture.expectedMetrics) {
    metrics.push_back(serialize_metric_fixture(metric));
  }

  json checkpoints = json::array();
  for (const auto& checkpoint : fixture.waveformCheckpoints) {
    checkpoints.push_back(serialize_waveform_checkpoint(checkpoint));
  }

  return json{{"presetId", fixture.presetId}, {"expectedMetrics", metrics}, {"waveformSampleCount", fixture.waveformSampleCount}, {"waveformDurationUs", fixture.waveformDurationUs}, {"waveformCheckpoints", checkpoints}};
}

json serialize_parity_pack_json(const MixedSignalParityPack& parityPack) {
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

double get_component_value(const MixedSignalCircuitPreset& preset, std::string_view componentId) {
  for (const auto& component : preset.components) {
    if (component.id == componentId) {
      return component.value;
    }
  }

  return 0.0;
}

double get_schmitt_output(const MixedSignalCircuitPreset& preset) {
  const auto vin = get_component_value(preset, "vin");
  const auto lower = get_component_value(preset, "vlow");
  const auto upper = get_component_value(preset, "vhigh");
  const auto currentState = get_component_value(preset, "q");

  if (vin >= upper) {
    return 1.0;
  }

  if (vin <= lower) {
    return 0.0;
  }

  return currentState;
}

int quantize_analog_input(const double inputVoltage, const double referenceVoltage) {
  const auto normalizedInput = clamp_value(inputVoltage / std::max(referenceVoltage, 0.0001), 0.0, 1.0);
  return static_cast<int>(std::round(normalizedInput * kAdcMaxCode));
}

int decode_dac_code(const MixedSignalCircuitPreset& preset) {
  return static_cast<int>(get_component_value(preset, "b2") * 4.0 + get_component_value(preset, "b1") * 2.0 + get_component_value(preset, "b0"));
}

struct AstableProperties {
  double frequencyHz;
  double dutyCycle;
  double periodUs;
  double highTimeUs;
};

AstableProperties get_astable_properties(const MixedSignalCircuitPreset& preset) {
  const auto ra = get_component_value(preset, "ra");
  const auto rb = get_component_value(preset, "rb");
  const auto capacitanceFarads = get_component_value(preset, "c1") * 1e-6;
  const auto frequencyHz = 1.44 / ((ra + 2.0 * rb) * capacitanceFarads);
  const auto dutyCycle = (ra + rb) / (ra + 2.0 * rb);
  const auto periodUs = (1.0 / frequencyHz) * 1e6;
  const auto highTimeUs = periodUs * dutyCycle;

  return {frequencyHz, dutyCycle, periodUs, highTimeUs};
}

double get_astable_capacitor_voltage(const double normalizedTimeUs, const double highTimeUs, const double periodUs) {
  const auto lowThreshold = kDefaultSupplyVoltage / 3.0;
  const auto highThreshold = (kDefaultSupplyVoltage * 2.0) / 3.0;
  const auto span = highThreshold - lowThreshold;

  if (normalizedTimeUs < highTimeUs) {
    return lowThreshold + span * (normalizedTimeUs / highTimeUs);
  }

  const auto lowTimeUs = periodUs - highTimeUs;
  const auto dischargeFraction = (normalizedTimeUs - highTimeUs) / std::max(lowTimeUs, 0.0001);
  return highThreshold - span * dischargeFraction;
}

double sanitize_component_value(const std::string& kind, const double value) {
  if (kind == "code-bit" || kind == "state") {
    return value >= 0.5 ? 1.0 : 0.0;
  }

  if (kind == "analog-input" || kind == "threshold") {
    return round_value(clamp_value(value, 0.0, kDefaultSupplyVoltage));
  }

  if (kind == "clock" || kind == "frequency") {
    return round_value(std::max(value, 0.1));
  }

  if (kind == "resistor" || kind == "capacitor") {
    return round_value(std::max(value, 0.001));
  }

  return round_value(value);
}

std::string format_component_value(const double value, const std::string& unit) {
  if (unit == "bit" || unit == "state") {
    return std::to_string(static_cast<int>(std::round(value)));
  }

  if (unit == "Ohm") {
    std::ostringstream stream;
    stream.setf(std::ios::fixed);
    stream.precision(2);
    if (value >= 1000.0) {
      stream << round_value(value / 1000.0, 2) << " kOhm";
    } else {
      stream << round_value(value, 2) << " Ohm";
    }
    return stream.str();
  }

  std::ostringstream stream;
  stream.setf(std::ios::fixed);
  stream.precision(2);
  stream << round_value(value, 2) << ' ' << unit;
  return stream.str();
}

std::string describe_component(const MixedSignalComponentSpec& component) {
  return component.label + " " + format_component_value(component.value, component.unit);
}

std::map<std::string, double> sample_signals_at_time(const MixedSignalCircuitPreset& preset, const double timeUs) {
  if (preset.waveform.type == "comparator-threshold") {
    const auto vin = get_component_value(preset, "vin");
    const auto vref = get_component_value(preset, "vref");
    const auto out = timeUs >= preset.waveform.propagationDelayUs ? (vin >= vref ? 1.0 : 0.0) : 0.0;
    return {{"vin", vin}, {"vref", vref}, {"out", out}};
  }

  if (preset.waveform.type == "schmitt-trigger") {
    const auto vin = get_component_value(preset, "vin");
    const auto vlow = get_component_value(preset, "vlow");
    const auto vhigh = get_component_value(preset, "vhigh");
    const auto out = timeUs >= preset.waveform.propagationDelayUs ? get_schmitt_output(preset) : get_component_value(preset, "q");
    return {{"vin", vin}, {"vlow", vlow}, {"vhigh", vhigh}, {"out", out}};
  }

  if (preset.waveform.type == "adc-sampling") {
    const auto vin = get_component_value(preset, "vin");
    const auto code = timeUs >= preset.waveform.propagationDelayUs ? quantize_analog_input(vin, get_component_value(preset, "vref")) : 0;
    return {{"vin", vin}, {"q2", static_cast<double>((code >> 2) & 1)}, {"q1", static_cast<double>((code >> 1) & 1)}, {"q0", static_cast<double>(code & 1)}};
  }

  if (preset.waveform.type == "dac-reconstruction") {
    const auto b2 = get_component_value(preset, "b2");
    const auto b1 = get_component_value(preset, "b1");
    const auto b0 = get_component_value(preset, "b0");
    const auto vout = timeUs >= preset.waveform.propagationDelayUs ? round_value((static_cast<double>(decode_dac_code(preset)) / kAdcMaxCode) * get_component_value(preset, "vref")) : 0.0;
    return {{"b2", b2}, {"b1", b1}, {"b0", b0}, {"vout", vout}};
  }

  if (preset.waveform.type == "555-astable") {
    const auto astable = get_astable_properties(preset);
    const auto normalizedTime = std::fmod(timeUs, astable.periodUs);
    const auto output = normalizedTime < astable.highTimeUs ? 1.0 : 0.0;
    const auto capacitorVoltage = get_astable_capacitor_voltage(normalizedTime, astable.highTimeUs, astable.periodUs);
    return {{"out", output}, {"cap", round_value(capacitorVoltage)}};
  }

  const auto fin = get_component_value(preset, "fin");
  const auto fvcoFree = get_component_value(preset, "fvco");
  const auto propagationDelayUs = std::max(preset.waveform.propagationDelayUs, 0.0001);
  const auto convergence = std::min(timeUs / propagationDelayUs, 1.0);
  const auto lock = timeUs >= preset.waveform.propagationDelayUs ? 1.0 : 0.0;
  const auto fvco = round_value(fvcoFree + (fin - fvcoFree) * convergence);
  const auto vctrl = round_value(0.2 + 0.2 * convergence);
  return {{"fin", fin}, {"fvco", fvco}, {"lock", lock}, {"vctrl", vctrl}};
}

void append_input_geometry(GeometryBuilder& builder, const MixedSignalScenePrimitive& primitive) {
  builder.add_filled_rect(primitive.x, primitive.y, 78.0, 28.0, kFillColor);
  builder.add_polyline(
    {
      {primitive.x, primitive.y},
      {primitive.x + 78.0, primitive.y},
      {primitive.x + 78.0, primitive.y + 28.0},
      {primitive.x, primitive.y + 28.0},
      {primitive.x, primitive.y}
    },
    kStrokeColor
  );
  builder.add_line(primitive.x + 78.0, primitive.y + 14.0, primitive.x + 102.0, primitive.y + 14.0, kStrokeColor);

  if (!primitive.label.empty()) {
    builder.add_label_stub(primitive.label, primitive.x + 6.0, primitive.y - 10.0, kLabelColor);
  }
}

void append_output_geometry(GeometryBuilder& builder, const MixedSignalScenePrimitive& primitive) {
  builder.add_line(primitive.x - 24.0, primitive.y + 14.0, primitive.x, primitive.y + 14.0, kStrokeColor);
  builder.add_filled_rect(primitive.x, primitive.y, 82.0, 28.0, kAccentColor);
  builder.add_polyline(
    {
      {primitive.x, primitive.y},
      {primitive.x + 82.0, primitive.y},
      {primitive.x + 82.0, primitive.y + 28.0},
      {primitive.x, primitive.y + 28.0},
      {primitive.x, primitive.y}
    },
    kStrokeColor
  );

  if (!primitive.label.empty()) {
    builder.add_label_stub(primitive.label, primitive.x + 6.0, primitive.y - 10.0, kLabelColor);
  }
}

void append_block_geometry(
  GeometryBuilder& builder,
  const MixedSignalScenePrimitive& primitive,
  const double widthValue,
  const double heightValue,
  const RgbaColor& fillColor
) {
  builder.add_filled_rect(primitive.x, primitive.y, widthValue, heightValue, fillColor);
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
    builder.add_label_stub(primitive.label, primitive.x + 10.0, primitive.y + heightValue / 2.0, kLabelColor);
  }
}

void append_comparator_geometry(GeometryBuilder& builder, const MixedSignalScenePrimitive& primitive) {
  builder.add_polyline(
    {
      {primitive.x, primitive.y},
      {primitive.x, primitive.y + 68.0},
      {primitive.x + 74.0, primitive.y + 34.0},
      {primitive.x, primitive.y}
    },
    kStrokeColor
  );
  builder.push_triangle_vertex(primitive.x, primitive.y, kFillColor);
  builder.push_triangle_vertex(primitive.x, primitive.y + 68.0, kFillColor);
  builder.push_triangle_vertex(primitive.x + 74.0, primitive.y + 34.0, kFillColor);
  builder.add_line(primitive.x - 20.0, primitive.y + 18.0, primitive.x, primitive.y + 18.0, kStrokeColor);
  builder.add_line(primitive.x - 20.0, primitive.y + 50.0, primitive.x, primitive.y + 50.0, kStrokeColor);
  builder.add_line(primitive.x + 74.0, primitive.y + 34.0, primitive.x + 98.0, primitive.y + 34.0, kStrokeColor);

  if (!primitive.label.empty()) {
    builder.add_label_stub(primitive.label, primitive.x + 10.0, primitive.y - 12.0, kLabelColor);
  }
}

void append_label_geometry(GeometryBuilder& builder, const MixedSignalScenePrimitive& primitive) {
  if (!primitive.label.empty()) {
    builder.add_label_stub(primitive.label, primitive.x, primitive.y, kLabelColor);
  }
}

void append_geometry(SceneGeometry& target, const SceneGeometry& source) {
  target.lineVertices.insert(target.lineVertices.end(), source.lineVertices.begin(), source.lineVertices.end());
  target.triangleVertices.insert(target.triangleVertices.end(), source.triangleVertices.begin(), source.triangleVertices.end());
}

std::pair<double, double> signal_bounds(
  const std::vector<MixedSignalWaveformSample>& samples,
  std::string_view signalId
) {
  double minValue = std::numeric_limits<double>::infinity();
  double maxValue = -std::numeric_limits<double>::infinity();

  for (const auto& sample : samples) {
    const auto iterator = sample.signals.find(std::string(signalId));
    if (iterator == sample.signals.end()) {
      continue;
    }

    minValue = std::min(minValue, iterator->second);
    maxValue = std::max(maxValue, iterator->second);
  }

  if (!std::isfinite(minValue) || !std::isfinite(maxValue)) {
    return {0.0, 1.0};
  }

  if (std::abs(maxValue - minValue) < 1e-6) {
    if (std::abs(maxValue) < 1e-6) {
      return {-1.0, 1.0};
    }

    return {minValue - std::abs(minValue) * 0.1, maxValue + std::abs(maxValue) * 0.1};
  }

  return {minValue, maxValue};
}

}  // namespace

MixedSignalParityPack parseMixedSignalParityPack(const std::string& serializedParityPack) {
  const auto parsedJson = json::parse(serializedParityPack);
  MixedSignalParityPack parityPack = parse_parity_pack_json(parsedJson);
  validateMixedSignalParityPack(parityPack);
  return parityPack;
}

MixedSignalParityPack loadMixedSignalParityPack(const std::filesystem::path& parityPackPath) {
  std::ifstream parityPackStream(parityPackPath);
  if (!parityPackStream) {
    throw std::runtime_error("Unable to open parity pack: " + parityPackPath.string());
  }

  std::stringstream buffer;
  buffer << parityPackStream.rdbuf();
  return parseMixedSignalParityPack(buffer.str());
}

std::string serializeMixedSignalParityPack(const MixedSignalParityPack& parityPack) {
  validateMixedSignalParityPack(parityPack);
  return serialize_parity_pack_json(parityPack).dump(2);
}

void saveMixedSignalParityPack(const MixedSignalParityPack& parityPack, const std::filesystem::path& parityPackPath) {
  std::ofstream parityPackStream(parityPackPath);
  if (!parityPackStream) {
    throw std::runtime_error("Unable to write parity pack: " + parityPackPath.string());
  }

  parityPackStream << serializeMixedSignalParityPack(parityPack) << '\n';
}

IndexedMixedSignalParityPack indexMixedSignalParityPack(MixedSignalParityPack parityPack) {
  validateMixedSignalParityPack(parityPack);

  IndexedMixedSignalParityPack indexedParityPack{std::move(parityPack), {}, {}};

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

void validateMixedSignalParityPack(const MixedSignalParityPack& parityPack) {
  if (parityPack.formatVersion != "phase-5-mixed-signal-v1") {
    throw std::invalid_argument("Parity pack formatVersion must be phase-5-mixed-signal-v1.");
  }

  if (parityPack.domain != "mixed-signal-electronics") {
    throw std::invalid_argument("Parity pack domain must be mixed-signal-electronics.");
  }

  if (parityPack.generatedAt.empty()) {
    throw std::invalid_argument("Parity pack generatedAt must be present.");
  }

  if (parityPack.presets.empty()) {
    throw std::invalid_argument("Parity pack must contain presets.");
  }

  if (parityPack.fixtures.empty()) {
    throw std::invalid_argument("Parity pack must contain fixtures.");
  }

  std::map<std::string, bool> presetIds;
  for (const auto& preset : parityPack.presets) {
    if (preset.id.empty()) {
      throw std::invalid_argument("Each parity preset must include a non-empty id.");
    }

    presetIds.emplace(preset.id, true);
  }

  for (const auto& fixture : parityPack.fixtures) {
    if (fixture.presetId.empty()) {
      throw std::invalid_argument("Each parity fixture must include a non-empty presetId.");
    }

    if (!presetIds.contains(fixture.presetId)) {
      throw std::invalid_argument("Parity fixture presetId " + fixture.presetId + " is missing from presets.");
    }

    if (fixture.waveformSampleCount <= 0) {
      throw std::invalid_argument("Each parity fixture must include a positive waveformSampleCount.");
    }

    if (fixture.waveformCheckpoints.empty()) {
      throw std::invalid_argument("Each parity fixture must include waveform checkpoints.");
    }
  }
}

std::vector<MixedSignalMetric> calculateMetrics(const MixedSignalCircuitPreset& preset) {
  if (preset.id == "comparator-threshold") {
    const auto vin = get_component_value(preset, "vin");
    const auto vref = get_component_value(preset, "vref");
    const auto output = vin >= vref ? 1.0 : 0.0;
    return {{"Input", vin, "V"}, {"Threshold", vref, "V"}, {"Output", output, "bit"}, {"Overdrive", vin - vref, "V"}};
  }

  if (preset.id == "schmitt-trigger") {
    const auto vin = get_component_value(preset, "vin");
    const auto lower = get_component_value(preset, "vlow");
    const auto upper = get_component_value(preset, "vhigh");
    const auto output = get_schmitt_output(preset);
    return {{"Input", vin, "V"}, {"Lower Threshold", lower, "V"}, {"Upper Threshold", upper, "V"}, {"Output", output, "bit"}};
  }

  if (preset.id == "adc-sampling") {
    const auto vin = get_component_value(preset, "vin");
    const auto vref = get_component_value(preset, "vref");
    const auto code = static_cast<double>(quantize_analog_input(vin, vref));
    const auto lsb = vref / kAdcMaxCode;
    return {{"Input", vin, "V"}, {"Quantized Code", code, "count"}, {"Quantized Voltage", (code / kAdcMaxCode) * vref, "V"}, {"LSB Size", lsb, "V"}};
  }

  if (preset.id == "dac-reconstruction") {
    const auto vref = get_component_value(preset, "vref");
    const auto code = static_cast<double>(decode_dac_code(preset));
    const auto lsb = vref / kAdcMaxCode;
    return {{"Input Code", code, "count"}, {"Output Voltage", (code / kAdcMaxCode) * vref, "V"}, {"LSB Size", lsb, "V"}, {"Settling Delay", preset.waveform.propagationDelayUs, "us"}};
  }

  if (preset.id == "555-astable") {
    const auto astable = get_astable_properties(preset);
    return {{"Frequency", astable.frequencyHz / 1000.0, "kHz"}, {"Duty Cycle", astable.dutyCycle * 100.0, "%"}, {"Period", astable.periodUs, "us"}, {"High Time", astable.highTimeUs, "us"}};
  }

  if (preset.id == "simple-pll") {
    const auto inputFrequency = get_component_value(preset, "fin");
    const auto freeVcoFrequency = get_component_value(preset, "fvco");
    const auto lockState = get_component_value(preset, "lock");
    return {{"Input Frequency", inputFrequency, "kHz"}, {"Free-Run Frequency", freeVcoFrequency, "kHz"}, {"Frequency Error", inputFrequency - freeVcoFrequency, "kHz"}, {"Lock State", lockState, "state"}};
  }

  return {};
}

std::vector<MixedSignalWaveformSample> generateWaveformSamples(
  const MixedSignalCircuitPreset& preset,
  const double durationUs,
  const std::size_t sampleCount
) {
  const auto safeDurationUs = std::max(durationUs, 1.0);
  const auto safeSampleCount = std::max<std::size_t>(sampleCount, 8U);
  const auto step = safeDurationUs / static_cast<double>(safeSampleCount - 1);

  std::vector<MixedSignalWaveformSample> samples;
  samples.reserve(safeSampleCount);

  for (std::size_t index = 0; index < safeSampleCount; ++index) {
    const auto timeUs = static_cast<double>(index) * step;
    samples.push_back({timeUs, sample_signals_at_time(preset, timeUs)});
  }

  return samples;
}

MixedSignalCircuitPreset buildWorkingCircuit(
  const MixedSignalCircuitPreset& preset,
  const std::map<std::string, double>& componentValues
) {
  MixedSignalCircuitPreset workingCircuit = preset;
  std::map<std::string, MixedSignalComponentSpec*> componentsById;

  for (auto& component : workingCircuit.components) {
    const auto overrideIterator = componentValues.find(component.id);
    if (overrideIterator != componentValues.end() && !std::isnan(overrideIterator->second)) {
      component.value = sanitize_component_value(component.kind, overrideIterator->second);
    }

    componentsById.emplace(component.id, &component);
  }

  for (auto& primitive : workingCircuit.scene) {
    if (primitive.componentId.empty()) {
      continue;
    }

    const auto componentIterator = componentsById.find(primitive.componentId);
    if (componentIterator == componentsById.end() || componentIterator->second == nullptr) {
      continue;
    }

    primitive.label = describe_component(*componentIterator->second);
  }

  return workingCircuit;
}

SceneGeometry buildSceneGeometry(
  const double width,
  const double height,
  const std::vector<MixedSignalScenePrimitive>& primitives
) {
  GeometryBuilder builder{width, height, {}};

  for (const auto& primitive : primitives) {
    if (primitive.kind == "input") {
      append_input_geometry(builder, primitive);
      continue;
    }

    if (primitive.kind == "output") {
      append_output_geometry(builder, primitive);
      continue;
    }

    if (primitive.kind == "block") {
      append_block_geometry(builder, primitive, 92.0, 34.0, kFillColor);
      continue;
    }

    if (primitive.kind == "comparator") {
      append_comparator_geometry(builder, primitive);
      continue;
    }

    if (primitive.kind == "adc") {
      append_block_geometry(builder, primitive, 104.0, 62.0, kAccentColor);
      continue;
    }

    if (primitive.kind == "dac") {
      append_block_geometry(builder, primitive, 104.0, 62.0, kAccentColor);
      continue;
    }

    if (primitive.kind == "timer") {
      append_block_geometry(builder, primitive, 84.0, 54.0, kFillColor);
      continue;
    }

    if (primitive.kind == "pll") {
      append_block_geometry(builder, primitive, 118.0, 64.0, kFillColor);
      continue;
    }

    if (primitive.kind == "label") {
      append_label_geometry(builder, primitive);
    }
  }

  return builder.geometry;
}

SceneGeometry buildWaveformGeometry(
  const double width,
  const double height,
  const MixedSignalWaveformProfile& waveform,
  const std::vector<MixedSignalWaveformSample>& samples
) {
  GeometryBuilder builder{width, height, {}};
  if (samples.size() < 2 || waveform.signalOrder.empty()) {
    return builder.geometry;
  }

  const auto panelX = width * 0.54;
  const auto panelY = height * 0.08;
  const auto panelWidth = width * 0.40;
  const auto panelHeight = height * 0.80;
  builder.add_filled_rect(panelX, panelY, panelWidth, panelHeight, RgbaColor{0.0627451F, 0.1254902F, 0.11764706F, 0.82F});
  builder.add_polyline(
    {
      {panelX, panelY},
      {panelX + panelWidth, panelY},
      {panelX + panelWidth, panelY + panelHeight},
      {panelX, panelY + panelHeight},
      {panelX, panelY}
    },
    kStrokeColor
  );
  builder.add_label_stub("Waveforms", panelX + 10.0, panelY - 10.0, kLabelColor);

  const auto laneCount = static_cast<double>(waveform.signalOrder.size());
  const auto laneHeight = panelHeight / laneCount;
  const auto firstTime = samples.front().timeUs;
  const auto lastTime = samples.back().timeUs;
  const auto timeSpan = std::max(lastTime - firstTime, 1.0);

  for (std::size_t signalIndex = 0; signalIndex < waveform.signalOrder.size(); ++signalIndex) {
    const auto& signalId = waveform.signalOrder[signalIndex];
    const auto [minValue, maxValue] = signal_bounds(samples, signalId);
    const auto laneTop = panelY + static_cast<double>(signalIndex) * laneHeight;
    const auto laneBottom = laneTop + laneHeight;
    const auto laneMid = (laneTop + laneBottom) * 0.5;
    const auto color = kWaveformSignalColors[signalIndex % kWaveformSignalColors.size()];

    builder.add_line(panelX + 8.0, laneMid, panelX + panelWidth - 8.0, laneMid, RgbaColor{0.2F, 0.31764707F, 0.3019608F, 1.0F});
    builder.add_label_stub(signalId, panelX + 10.0, laneTop + 16.0, color);

    std::vector<std::pair<double, double>> polyline;
    polyline.reserve(samples.size());
    for (const auto& sample : samples) {
      const auto iterator = sample.signals.find(signalId);
      const auto signalValue = iterator == sample.signals.end() ? 0.0 : iterator->second;
      const auto normalizedTime = (sample.timeUs - firstTime) / timeSpan;
      const auto normalizedValue = clamp_value((signalValue - minValue) / std::max(maxValue - minValue, 1e-6), 0.0, 1.0);
      const auto x = panelX + 16.0 + normalizedTime * (panelWidth - 28.0);
      const auto y = laneBottom - 10.0 - normalizedValue * std::max(laneHeight - 20.0, 8.0);
      polyline.emplace_back(x, y);
    }

    builder.add_polyline(polyline, color);
  }

  return builder.geometry;
}

}  // namespace visual_electronics_vulkan