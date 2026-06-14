#include "visual_electronics_vulkan/power_electronics_parity.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iomanip>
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

struct RgbaColor {
  float red;
  float green;
  float blue;
  float alpha;
};

constexpr RgbaColor kStrokeColor{0.16470589F, 0.3137255F, 0.41960785F, 1.0F};
constexpr RgbaColor kFillColor{0.72156864F, 0.8666667F, 0.8392157F, 1.0F};
constexpr RgbaColor kLabelColor{0.2784314F, 0.33333334F, 0.38431373F, 1.0F};
constexpr RgbaColor kAccentColor{0.9019608F, 0.50980395F, 0.21960784F, 1.0F};
constexpr std::array<RgbaColor, 5> kWaveformSignalColors{{
  RgbaColor{0.9529412F, 0.73333335F, 0.2901961F, 1.0F},
  RgbaColor{0.34901962F, 0.7176471F, 0.92156863F, 1.0F},
  RgbaColor{0.9137255F, 0.45490196F, 0.3529412F, 1.0F},
  RgbaColor{0.42352942F, 0.80784315F, 0.5882353F, 1.0F},
  RgbaColor{0.6392157F, 0.6039216F, 0.94509804F, 1.0F},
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

  void add_rect_outline(const double x, const double y, const double widthValue, const double heightValue, const RgbaColor& color) {
    add_line(x, y, x + widthValue, y, color);
    add_line(x + widthValue, y, x + widthValue, y + heightValue, color);
    add_line(x + widthValue, y + heightValue, x, y + heightValue, color);
    add_line(x, y + heightValue, x, y, color);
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

double round_value(const double value) {
  return std::round(value * 1000.0) / 1000.0;
}

double clamp_value(const double value, const double minValue, const double maxValue) {
  return std::min(std::max(value, minValue), maxValue);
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

PowerComponentSpec parse_component(const json& component) {
  return {
    require_string(require_field(component, "id"), "component.id"),
    require_string(require_field(component, "label"), "component.label"),
    require_string(require_field(component, "kind"), "component.kind"),
    require_number<double>(require_field(component, "value"), "component.value"),
    require_string(require_field(component, "unit"), "component.unit")
  };
}

PowerScenePrimitive parse_primitive(const json& primitive) {
  PowerScenePrimitive parsedPrimitive{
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

PowerWaveformProfile parse_waveform(const json& waveform) {
  return {
    require_string(require_field(waveform, "type"), "waveform.type"),
    parse_string_array(require_field(waveform, "signalOrder"), "waveform.signalOrder"),
    require_number<double>(require_field(waveform, "switchingFrequencyHz"), "waveform.switchingFrequencyHz")
  };
}

PowerCircuitPreset parse_preset(const json& preset) {
  PowerCircuitPreset parsedPreset{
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

PowerMetricFixture parse_metric_fixture(const json& metric) {
  return {
    require_string(require_field(metric, "label"), "metric.label"),
    require_number<double>(require_field(metric, "value"), "metric.value"),
    require_string(require_field(metric, "unit"), "metric.unit")
  };
}

PowerWaveformCheckpoint parse_waveform_checkpoint(const json& checkpoint) {
  PowerWaveformCheckpoint parsedCheckpoint{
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

PowerParityFixture parse_fixture(const json& fixture) {
  PowerParityFixture parsedFixture{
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

  const auto& waveformCheckpoints = require_field(fixture, "waveformCheckpoints");
  if (!waveformCheckpoints.is_array()) {
    throw std::invalid_argument("fixture.waveformCheckpoints must be an array.");
  }

  parsedFixture.waveformCheckpoints.reserve(waveformCheckpoints.size());
  for (const auto& checkpoint : waveformCheckpoints) {
    parsedFixture.waveformCheckpoints.push_back(parse_waveform_checkpoint(checkpoint));
  }

  return parsedFixture;
}

PowerParityPack parse_parity_pack_json(const json& root) {
  PowerParityPack parityPack{
    require_string(require_field(root, "formatVersion"), "formatVersion"),
    require_string(require_field(root, "domain"), "domain"),
    require_string(require_field(root, "generatedAt"), "generatedAt"),
    {},
    {}
  };

  const auto& presets = require_field(root, "presets");
  if (!presets.is_array()) {
    throw std::invalid_argument("presets must be an array.");
  }

  parityPack.presets.reserve(presets.size());
  for (const auto& preset : presets) {
    parityPack.presets.push_back(parse_preset(preset));
  }

  const auto& fixtures = require_field(root, "fixtures");
  if (!fixtures.is_array()) {
    throw std::invalid_argument("fixtures must be an array.");
  }

  parityPack.fixtures.reserve(fixtures.size());
  for (const auto& fixture : fixtures) {
    parityPack.fixtures.push_back(parse_fixture(fixture));
  }

  return parityPack;
}

json serialize_metric(const PowerMetricFixture& metric) {
  return json{{"label", metric.label}, {"value", metric.value}, {"unit", metric.unit}};
}

json serialize_waveform_checkpoint(const PowerWaveformCheckpoint& checkpoint) {
  return json{{"sampleIndex", checkpoint.sampleIndex}, {"expectedSignals", checkpoint.expectedSignals}};
}

json serialize_fixture(const PowerParityFixture& fixture) {
  json serializedFixture = {
    {"presetId", fixture.presetId},
    {"waveformSampleCount", fixture.waveformSampleCount},
    {"waveformDurationUs", fixture.waveformDurationUs}
  };

  serializedFixture["expectedMetrics"] = json::array();
  for (const auto& metric : fixture.expectedMetrics) {
    serializedFixture["expectedMetrics"].push_back(serialize_metric(metric));
  }

  serializedFixture["waveformCheckpoints"] = json::array();
  for (const auto& checkpoint : fixture.waveformCheckpoints) {
    serializedFixture["waveformCheckpoints"].push_back(serialize_waveform_checkpoint(checkpoint));
  }

  return serializedFixture;
}

json serialize_component(const PowerComponentSpec& component) {
  return json{
    {"id", component.id},
    {"label", component.label},
    {"kind", component.kind},
    {"value", component.value},
    {"unit", component.unit}
  };
}

json serialize_primitive(const PowerScenePrimitive& primitive) {
  json serializedPrimitive{{"id", primitive.id}, {"kind", primitive.kind}, {"x", primitive.x}, {"y", primitive.y}};

  if (primitive.x2 != 0.0) {
    serializedPrimitive["x2"] = primitive.x2;
  }

  if (primitive.y2 != 0.0) {
    serializedPrimitive["y2"] = primitive.y2;
  }

  if (!primitive.label.empty()) {
    serializedPrimitive["label"] = primitive.label;
  }

  if (!primitive.componentId.empty()) {
    serializedPrimitive["componentId"] = primitive.componentId;
  }

  return serializedPrimitive;
}

json serialize_preset(const PowerCircuitPreset& preset) {
  json serializedPreset = {
    {"id", preset.id},
    {"title", preset.title},
    {"summary", preset.summary},
    {"usageFrequency", preset.usageFrequency},
    {"analysisFocus", preset.analysisFocus},
    {"learningGoals", preset.learningGoals},
    {
      "waveform",
      {
        {"type", preset.waveform.type},
        {"signalOrder", preset.waveform.signalOrder},
        {"switchingFrequencyHz", preset.waveform.switchingFrequencyHz}
      }
    }
  };

  serializedPreset["components"] = json::array();
  for (const auto& component : preset.components) {
    serializedPreset["components"].push_back(serialize_component(component));
  }

  serializedPreset["scene"] = json::array();
  for (const auto& primitive : preset.scene) {
    serializedPreset["scene"].push_back(serialize_primitive(primitive));
  }

  return serializedPreset;
}

json serialize_parity_pack_json(const PowerParityPack& parityPack) {
  json serializedParityPack = {
    {"formatVersion", parityPack.formatVersion},
    {"domain", parityPack.domain},
    {"generatedAt", parityPack.generatedAt}
  };

  serializedParityPack["presets"] = json::array();
  for (const auto& preset : parityPack.presets) {
    serializedParityPack["presets"].push_back(serialize_preset(preset));
  }

  serializedParityPack["fixtures"] = json::array();
  for (const auto& fixture : parityPack.fixtures) {
    serializedParityPack["fixtures"].push_back(serialize_fixture(fixture));
  }

  return serializedParityPack;
}

double get_component_value(const PowerCircuitPreset& preset, const std::string& componentId) {
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [&componentId](const PowerComponentSpec& component) {
      return component.id == componentId;
    }
  );

  return componentIterator == preset.components.end() ? 0.0 : componentIterator->value;
}

PowerMetric build_metric(const std::string& label, const double value, const std::string& unit) {
  return {label, round_value(value), unit};
}

double triangular_current(const double center, const double ripple, const double phase, const double duty) {
  const auto halfRipple = ripple / 2.0;
  if (phase < duty) {
    return round_value(center - halfRipple + (ripple * phase) / std::max(duty, 0.001));
  }

  return round_value(center + halfRipple - (ripple * (phase - duty)) / std::max(1.0 - duty, 0.001));
}

double motor_ripple(const PowerCircuitPreset& preset) {
  const auto vbus = get_component_value(preset, "vbus");
  const auto duty = get_component_value(preset, "duty") / 100.0;
  const auto backEmf = get_component_value(preset, "bemf");
  const auto armatureL = get_component_value(preset, "armatureL");
  const auto fswKhz = preset.waveform.switchingFrequencyHz / 1000.0;

  return round_value(((vbus - backEmf) * duty * 1000.0) / (armatureL * fswKhz));
}

double exponential_ramp(const double phase, const double exponent) {
  const auto numerator = 1.0 - std::exp(-exponent * phase);
  const auto denominator = 1.0 - std::exp(-exponent);
  return denominator == 0.0 ? 0.0 : numerator / denominator;
}

std::string describe_component(const PowerComponentSpec& component) {
  std::ostringstream stream;
  stream << component.label << ' ' << std::fixed << std::setprecision(2) << component.value << ' ' << component.unit;
  return stream.str();
}

std::map<std::string, double> build_waveform_signals(const PowerCircuitPreset& preset, const double phase) {
  if (preset.id == "buck-converter-basics") {
    const auto duty = get_component_value(preset, "duty") / 100.0;
    const auto metrics = calculateMetrics(preset);
    return {
      {"gate", phase < duty ? 1.0 : 0.0},
      {"switchNode", phase < duty ? get_component_value(preset, "vin") : 0.0},
      {"inductorCurrent", triangular_current(metrics[1].value, metrics[2].value, phase, duty)}
    };
  }

  if (preset.id == "boost-converter-basics") {
    const auto duty = get_component_value(preset, "duty") / 100.0;
    const auto metrics = calculateMetrics(preset);
    return {
      {"gate", phase < duty ? 1.0 : 0.0},
      {"switchNode", phase < duty ? 0.0 : metrics[0].value},
      {"inductorCurrent", triangular_current(metrics[1].value / std::max(1.0 - duty, 0.001), metrics[2].value, phase, duty)}
    };
  }

  if (preset.id == "buck-boost-converter") {
    const auto duty = get_component_value(preset, "duty") / 100.0;
    const auto outputVoltage = calculateMetrics(preset)[0].value;
    return {
      {"gate", phase < duty ? 1.0 : 0.0},
      {"switchNode", phase < duty ? 0.0 : outputVoltage},
      {"outputVoltage", outputVoltage}
    };
  }

  if (preset.id == "single-phase-inverter") {
    const auto vdc = get_component_value(preset, "vdc");
    const auto modulation = get_component_value(preset, "modulation") / 100.0;
    const auto reference = std::sin(2.0 * std::numbers::pi * phase);
    return {
      {"reference", round_value(reference)},
      {"vout", round_value((vdc * modulation * reference) / 2.0)},
      {"gateA", reference >= 0.0 ? 1.0 : -1.0}
    };
  }

  if (preset.id == "motor-drive-pwm") {
    const auto duty = get_component_value(preset, "duty") / 100.0;
    return {
      {"gate", phase < duty ? 1.0 : 0.0},
      {"armatureVoltage", phase < duty ? get_component_value(preset, "vbus") : 0.0},
      {"armatureCurrent", triangular_current(calculateMetrics(preset)[1].value, motor_ripple(preset), phase, duty)}
    };
  }

  if (preset.id == "pfc-boost-stage") {
    const auto sine = std::sin(std::numbers::pi * phase);
    return {
      {"lineVoltage", round_value(get_component_value(preset, "vinRms") * std::numbers::sqrt2 * sine)},
      {"inputCurrent", round_value(calculateMetrics(preset)[1].value * sine)},
      {"busVoltage", round_value(get_component_value(preset, "vbus") - 5.0 * std::cos(2.0 * std::numbers::pi * phase))}
    };
  }

  if (preset.id == "thermal-design-power-stage") {
    const auto ambient = get_component_value(preset, "ambient");
    const auto airflow = get_component_value(preset, "airflow");
    const auto junction = calculateMetrics(preset)[1].value;
    const auto caseFinal = ambient + (junction - ambient) * 0.65;
    return {
      {"junctionTemp", round_value(ambient + (junction - ambient) * exponential_ramp(phase, 3.0))},
      {"caseTemp", round_value(ambient + (caseFinal - ambient) * exponential_ramp(phase, 2.4))},
      {"airflow", round_value(airflow)}
    };
  }

  return {};
}

void append_block_geometry(
  GeometryBuilder& builder,
  const PowerScenePrimitive& primitive,
  const double width,
  const double height,
  const RgbaColor& fillColor
) {
  builder.add_filled_rect(primitive.x, primitive.y, width, height, fillColor);
  builder.add_rect_outline(primitive.x, primitive.y, width, height, kStrokeColor);
  if (!primitive.label.empty()) {
    builder.add_label_stub(primitive.label, primitive.x, primitive.y - 6.0, kLabelColor);
  }
}

void append_label_geometry(GeometryBuilder& builder, const PowerScenePrimitive& primitive) {
  if (!primitive.label.empty()) {
    builder.add_label_stub(primitive.label, primitive.x, primitive.y, kLabelColor);
  }
}

std::pair<double, double> signal_bounds(
  const std::vector<PowerWaveformSample>& samples,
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

PowerParityPack parsePowerParityPack(const std::string& serializedParityPack) {
  PowerParityPack parityPack = parse_parity_pack_json(json::parse(serializedParityPack));
  validatePowerParityPack(parityPack);
  return parityPack;
}

PowerParityPack loadPowerParityPack(const std::filesystem::path& parityPackPath) {
  std::ifstream parityPackFile(parityPackPath);
  if (!parityPackFile) {
    throw std::runtime_error("Unable to open power parity pack at " + parityPackPath.string());
  }

  std::stringstream buffer;
  buffer << parityPackFile.rdbuf();
  return parsePowerParityPack(buffer.str());
}

std::string serializePowerParityPack(const PowerParityPack& parityPack) {
  validatePowerParityPack(parityPack);
  return serialize_parity_pack_json(parityPack).dump(2) + '\n';
}

void savePowerParityPack(const PowerParityPack& parityPack, const std::filesystem::path& parityPackPath) {
  std::ofstream parityPackFile(parityPackPath);
  if (!parityPackFile) {
    throw std::runtime_error("Unable to write power parity pack to " + parityPackPath.string());
  }

  parityPackFile << serializePowerParityPack(parityPack);
}

IndexedPowerParityPack indexPowerParityPack(PowerParityPack parityPack) {
  validatePowerParityPack(parityPack);

  IndexedPowerParityPack indexedParityPack{std::move(parityPack), {}, {}};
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

void validatePowerParityPack(const PowerParityPack& parityPack) {
  if (parityPack.formatVersion != "phase-9-power-electronics-v1") {
    throw std::invalid_argument("Power parity pack formatVersion must be phase-9-power-electronics-v1.");
  }

  if (parityPack.domain != "power-electronics") {
    throw std::invalid_argument("Power parity pack domain must be power-electronics.");
  }

  if (parityPack.generatedAt.empty()) {
    throw std::invalid_argument("Power parity pack generatedAt must be present.");
  }

  if (parityPack.presets.empty()) {
    throw std::invalid_argument("Power parity pack must include at least one preset.");
  }

  if (parityPack.fixtures.empty()) {
    throw std::invalid_argument("Power parity pack must include at least one fixture.");
  }

  std::map<std::string, bool> presetIds;
  for (const auto& preset : parityPack.presets) {
    if (preset.id.empty()) {
      throw std::invalid_argument("Power preset id must not be empty.");
    }

    presetIds.emplace(preset.id, true);
  }

  for (const auto& fixture : parityPack.fixtures) {
    if (fixture.presetId.empty()) {
      throw std::invalid_argument("Power parity fixture presetId must not be empty.");
    }

    if (!presetIds.contains(fixture.presetId)) {
      throw std::invalid_argument("Parity fixture presetId " + fixture.presetId + " is missing from presets.");
    }

    if (fixture.waveformSampleCount <= 0) {
      throw std::invalid_argument("Each power parity fixture must include a positive waveformSampleCount.");
    }

    if (fixture.waveformDurationUs <= 0.0) {
      throw std::invalid_argument("Each power parity fixture must include a positive waveformDurationUs.");
    }

    if (fixture.expectedMetrics.empty()) {
      throw std::invalid_argument("Each power parity fixture must include expected metrics.");
    }

    if (fixture.waveformCheckpoints.empty()) {
      throw std::invalid_argument("Each power parity fixture must include waveform checkpoints.");
    }
  }
}

SceneGeometry buildSceneGeometry(
  const double width,
  const double height,
  const std::vector<PowerScenePrimitive>& primitives
) {
  GeometryBuilder builder{width, height, {}};

  for (const auto& primitive : primitives) {
    if (primitive.kind == "label") {
      append_label_geometry(builder, primitive);
      continue;
    }

    if (primitive.kind == "source") {
      append_block_geometry(builder, primitive, 72.0, 32.0, kAccentColor);
      continue;
    }

    if (primitive.kind == "controller") {
      append_block_geometry(builder, primitive, 84.0, 28.0, kFillColor);
      continue;
    }

    if (primitive.kind == "switch") {
      append_block_geometry(builder, primitive, 92.0, 36.0, kStrokeColor);
      continue;
    }

    if (primitive.kind == "reactive") {
      append_block_geometry(builder, primitive, 88.0, 32.0, kFillColor);
      continue;
    }

    if (primitive.kind == "load") {
      append_block_geometry(builder, primitive, 96.0, 34.0, kFillColor);
    }
  }

  return builder.geometry;
}

SceneGeometry buildWaveformGeometry(
  const double width,
  const double height,
  const PowerWaveformProfile& waveform,
  const std::vector<PowerWaveformSample>& samples
) {
  GeometryBuilder builder{width, height, {}};
  if (samples.size() < 2 || waveform.signalOrder.empty()) {
    return builder.geometry;
  }

  const auto panelX = width * 0.54;
  const auto panelY = height * 0.08;
  const auto panelWidth = width * 0.40;
  const auto panelHeight = height * 0.80;
  builder.add_filled_rect(panelX, panelY, panelWidth, panelHeight, RgbaColor{0.047058824F, 0.08627451F, 0.10980392F, 0.84F});
  builder.add_rect_outline(panelX, panelY, panelWidth, panelHeight, kStrokeColor);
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

    builder.add_line(panelX + 8.0, laneMid, panelX + panelWidth - 8.0, laneMid, RgbaColor{0.18039216F, 0.27058825F, 0.31764707F, 1.0F});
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

std::vector<PowerMetric> calculateMetrics(const PowerCircuitPreset& preset) {
  if (preset.id == "buck-converter-basics") {
    const auto vin = get_component_value(preset, "vin");
    const auto duty = get_component_value(preset, "duty") / 100.0;
    const auto load = get_component_value(preset, "load");
    const auto inductor = get_component_value(preset, "inductor");
    const auto fsw = get_component_value(preset, "fsw");
    const auto ripple = (vin * duty * (1.0 - duty) * 1000.0) / (inductor * fsw);
    return {
      build_metric("Output Voltage", vin * duty, "V"),
      build_metric("Load Current", (vin * duty) / load, "A"),
      build_metric("Inductor Ripple", ripple, "A"),
      build_metric("Efficiency", 95.0 - ripple * 0.5, "%")
    };
  }

  if (preset.id == "boost-converter-basics") {
    const auto vin = get_component_value(preset, "vin");
    const auto duty = get_component_value(preset, "duty") / 100.0;
    const auto load = get_component_value(preset, "load");
    const auto inductor = get_component_value(preset, "inductor");
    const auto fsw = get_component_value(preset, "fsw");
    const auto ripple = (vin * duty * 1000.0) / (inductor * fsw);
    const auto outputVoltage = vin / (1.0 - duty);
    return {
      build_metric("Output Voltage", outputVoltage, "V"),
      build_metric("Load Current", outputVoltage / load, "A"),
      build_metric("Inductor Ripple", ripple, "A"),
      build_metric("Efficiency", 93.5 - ripple * 0.4, "%")
    };
  }

  if (preset.id == "buck-boost-converter") {
    const auto vin = get_component_value(preset, "vin");
    const auto duty = get_component_value(preset, "duty") / 100.0;
    const auto load = get_component_value(preset, "load");
    const auto inductor = get_component_value(preset, "inductor");
    const auto fsw = get_component_value(preset, "fsw");
    const auto ripple = (vin * duty * 1000.0) / (inductor * fsw);
    const auto outputVoltage = -(vin * duty) / (1.0 - duty);
    return {
      build_metric("Output Voltage", outputVoltage, "V"),
      build_metric("Load Current", std::abs(outputVoltage) / load, "A"),
      build_metric("Inductor Ripple", ripple, "A"),
      build_metric("Efficiency", 92.5 - ripple * 0.35, "%")
    };
  }

  if (preset.id == "single-phase-inverter") {
    const auto vdc = get_component_value(preset, "vdc");
    const auto modulation = get_component_value(preset, "modulation") / 100.0;
    const auto load = get_component_value(preset, "load");
    const auto fundamentalRms = (vdc * modulation) / (2.0 * std::numbers::sqrt2);
    return {
      build_metric("Fundamental RMS", fundamentalRms, "V"),
      build_metric("Load Current RMS", fundamentalRms / load, "A"),
      build_metric("THD", 8.0 + (1.0 - modulation) * 12.0, "%"),
      build_metric("Efficiency", 96.0 - (1.0 - modulation) * 4.0, "%")
    };
  }

  if (preset.id == "motor-drive-pwm") {
    const auto vbus = get_component_value(preset, "vbus");
    const auto duty = get_component_value(preset, "duty") / 100.0;
    const auto backEmf = get_component_value(preset, "bemf");
    const auto armatureR = get_component_value(preset, "armatureR");
    const auto averageVoltage = vbus * duty;
    const auto motorCurrent = (averageVoltage - backEmf) / armatureR;
    return {
      build_metric("Average Armature Voltage", averageVoltage, "V"),
      build_metric("Motor Current", motorCurrent, "A"),
      build_metric("Estimated Speed", backEmf * 40.0, "rpm"),
      build_metric("Copper Loss", motorCurrent * motorCurrent * armatureR, "W")
    };
  }

  if (preset.id == "pfc-boost-stage") {
    const auto vinRms = get_component_value(preset, "vinRms");
    const auto loadPower = get_component_value(preset, "loadPower");
    const auto duty = get_component_value(preset, "duty") / 100.0;
    return {
      build_metric("Bus Voltage", get_component_value(preset, "vbus"), "V"),
      build_metric("Input Current RMS", loadPower / (vinRms * ((96.0 - duty * 2.0) / 100.0)), "A"),
      build_metric("Power Factor", 0.99, "ratio"),
      build_metric("Efficiency", 96.0 - duty * 2.0, "%")
    };
  }

  if (preset.id == "thermal-design-power-stage") {
    const auto loss = get_component_value(preset, "loss");
    const auto ambient = get_component_value(preset, "ambient");
    const auto airflow = get_component_value(preset, "airflow");
    const auto effectiveThermalResistance = get_component_value(preset, "thermalResistance") * (1.0 - airflow / 200.0);
    const auto junctionTemperature = ambient + loss * effectiveThermalResistance;
    return {
      build_metric("Power Loss", loss, "W"),
      build_metric("Junction Temperature", junctionTemperature, "degC"),
      build_metric("Margin To Limit", 125.0 - junctionTemperature, "degC"),
      build_metric("Effective Thermal Resistance", effectiveThermalResistance, "degC/W")
    };
  }

  return {};
}

std::vector<PowerWaveformSample> generateWaveformSamples(
  const PowerCircuitPreset& preset,
  const double durationUs,
  const std::size_t sampleCount
) {
  const auto safeDurationUs = std::max(durationUs, 0.1);
  const auto safeSampleCount = std::max<std::size_t>(sampleCount, 2U);

  std::vector<PowerWaveformSample> samples;
  samples.reserve(safeSampleCount);

  for (std::size_t index = 0; index < safeSampleCount; ++index) {
    const auto phase = static_cast<double>(index) / static_cast<double>(safeSampleCount - 1U);
    samples.push_back({round_value(safeDurationUs * phase), build_waveform_signals(preset, phase)});
  }

  return samples;
}

PowerCircuitPreset buildWorkingCircuit(
  const PowerCircuitPreset& preset,
  const std::map<std::string, double>& componentValues
) {
  PowerCircuitPreset workingCircuit = preset;

  for (auto& component : workingCircuit.components) {
    const auto overrideIterator = componentValues.find(component.id);
    if (overrideIterator == componentValues.end() || std::isnan(overrideIterator->second)) {
      continue;
    }

    component.value = round_value(overrideIterator->second);
  }

  std::map<std::string, const PowerComponentSpec*> componentMap;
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