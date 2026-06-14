#include "visual_electronics_vulkan/analog_parity.hpp"

#include <cmath>
#include <fstream>
#include <numbers>
#include <sstream>
#include <stdexcept>
#include <utility>

#include <nlohmann/json.hpp>

namespace visual_electronics_vulkan {

namespace {

using nlohmann::json;

constexpr double kDefaultStrokeWidth = 2.6;

struct RgbaColor {
  float red;
  float green;
  float blue;
  float alpha;
};

constexpr RgbaColor kStrokeColor{0.49019608F, 0.827451F, 0.9882353F, 1.0F};
constexpr RgbaColor kFillColor{0.8352941F, 0.9529412F, 1.0F, 1.0F};
constexpr RgbaColor kLabelColor{0.62352943F, 0.7058824F, 0.78039217F, 1.0F};
constexpr RgbaColor kResistorColor{0.9843137F, 0.7490196F, 0.14117648F, 1.0F};

struct GeometryBuilder {
  double width;
  double height;
  SceneGeometry geometry;

  [[nodiscard]] std::pair<float, float> to_clip_space(double x, double y) const {
    const auto clipX = static_cast<float>((x / width) * 2.0 - 1.0);
    const auto clipY = static_cast<float>(1.0 - (y / height) * 2.0);
    return {clipX, clipY};
  }

  void push_line_vertex(double x, double y, const RgbaColor& color) {
    const auto [clipX, clipY] = to_clip_space(x, y);
    geometry.lineVertices.insert(
      geometry.lineVertices.end(),
      {clipX, clipY, color.red, color.green, color.blue, color.alpha}
    );
  }

  void push_triangle_vertex(double x, double y, const RgbaColor& color) {
    const auto [clipX, clipY] = to_clip_space(x, y);
    geometry.triangleVertices.insert(
      geometry.triangleVertices.end(),
      {clipX, clipY, color.red, color.green, color.blue, color.alpha}
    );
  }

  void add_line(double x1, double y1, double x2, double y2, const RgbaColor& color) {
    push_line_vertex(x1, y1, color);
    push_line_vertex(x2, y2, color);
  }

  void add_polyline(const std::vector<std::pair<double, double>>& points, const RgbaColor& color) {
    if (points.size() < 2) {
      return;
    }

    for (std::size_t index = 1; index < points.size(); index += 1) {
      add_line(points[index - 1].first, points[index - 1].second, points[index].first, points[index].second, color);
    }
  }

  void add_filled_rect(double x, double y, double widthValue, double heightValue, const RgbaColor& color) {
    push_triangle_vertex(x, y, color);
    push_triangle_vertex(x + widthValue, y, color);
    push_triangle_vertex(x + widthValue, y + heightValue, color);
    push_triangle_vertex(x, y, color);
    push_triangle_vertex(x + widthValue, y + heightValue, color);
    push_triangle_vertex(x, y + heightValue, color);
  }

  void add_filled_circle(double centerX, double centerY, double radius, const RgbaColor& color, int segments) {
    const auto safeSegments = std::max(segments, 3);

    for (int index = 0; index < safeSegments; index += 1) {
      const double startAngle = (static_cast<double>(index) / safeSegments) * 2.0 * std::numbers::pi_v<double>;
      const double endAngle = (static_cast<double>(index + 1) / safeSegments) * 2.0 * std::numbers::pi_v<double>;

      push_triangle_vertex(centerX, centerY, color);
      push_triangle_vertex(centerX + std::cos(startAngle) * radius, centerY + std::sin(startAngle) * radius, color);
      push_triangle_vertex(centerX + std::cos(endAngle) * radius, centerY + std::sin(endAngle) * radius, color);
    }
  }

  void add_arc_outline(
    double centerX,
    double centerY,
    double radius,
    double startAngle,
    double endAngle,
    const RgbaColor& color,
    int segments
  ) {
    const auto safeSegments = std::max(segments, 2);
    double previousX = centerX + std::cos(startAngle) * radius;
    double previousY = centerY + std::sin(startAngle) * radius;

    for (int index = 1; index <= safeSegments; index += 1) {
      const double angle = startAngle + ((endAngle - startAngle) * index) / safeSegments;
      const double currentX = centerX + std::cos(angle) * radius;
      const double currentY = centerY + std::sin(angle) * radius;
      add_line(previousX, previousY, currentX, currentY, color);
      previousX = currentX;
      previousY = currentY;
    }
  }

  void add_circle_outline(double centerX, double centerY, double radius, const RgbaColor& color, int segments) {
    add_arc_outline(centerX, centerY, radius, 0.0, 2.0 * std::numbers::pi_v<double>, color, segments);
  }

  void add_label_stub(const std::string& label, double x, double y, const RgbaColor& color) {
    if (label.empty()) {
      return;
    }

    const double widthValue = std::max(18.0, static_cast<double>(label.size()) * 4.0);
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
    throw std::invalid_argument(std::string("Missing required field: ") + std::string(fieldName));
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

AnalogComponentSpec parse_component(const json& component) {
  return {
    require_string(require_field(component, "id"), "component.id"),
    require_string(require_field(component, "label"), "component.label"),
    require_string(require_field(component, "kind"), "component.kind"),
    require_number<double>(require_field(component, "value"), "component.value"),
    require_string(require_field(component, "unit"), "component.unit")
  };
}

AnalogScenePrimitive parse_primitive(const json& primitive) {
  AnalogScenePrimitive parsedPrimitive{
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

AnalogWaveformProfile parse_waveform(const json& waveform) {
  AnalogWaveformProfile profile{
    require_string(require_field(waveform, "type"), "waveform.type"),
    require_number<double>(require_field(waveform, "amplitude"), "waveform.amplitude"),
    0.0
  };

  if (waveform.contains("frequencyHz") && !waveform.at("frequencyHz").is_null()) {
    profile.frequencyHz = require_number<double>(waveform.at("frequencyHz"), "waveform.frequencyHz");
  }

  return profile;
}

json serialize_component(const AnalogComponentSpec& component) {
  return json{
    {"id", component.id},
    {"label", component.label},
    {"kind", component.kind},
    {"value", component.value},
    {"unit", component.unit},
  };
}

json serialize_primitive(const AnalogScenePrimitive& primitive) {
  auto serialized = json{
    {"id", primitive.id},
    {"kind", primitive.kind},
    {"x", primitive.x},
    {"y", primitive.y},
    {"x2", primitive.x2},
    {"y2", primitive.y2},
    {"label", primitive.label.empty() ? json(nullptr) : json(primitive.label)},
    {"componentId", primitive.componentId.empty() ? json(nullptr) : json(primitive.componentId)},
  };

  if (primitive.x2 == 0.0) {
    serialized["x2"] = nullptr;
  }

  if (primitive.y2 == 0.0) {
    serialized["y2"] = nullptr;
  }

  return serialized;
}

json serialize_waveform(const AnalogWaveformProfile& waveform) {
  auto serialized = json{
    {"type", waveform.type},
    {"amplitude", waveform.amplitude},
  };

  if (waveform.frequencyHz != 0.0) {
    serialized["frequencyHz"] = waveform.frequencyHz;
  }

  return serialized;
}

json serialize_preset(const AnalogCircuitPreset& preset) {
  json components = json::array();
  for (const auto& component : preset.components) {
    components.push_back(serialize_component(component));
  }

  json scene = json::array();
  for (const auto& primitive : preset.scene) {
    scene.push_back(serialize_primitive(primitive));
  }

  return json{
    {"id", preset.id},
    {"title", preset.title},
    {"summary", preset.summary},
    {"usageFrequency", preset.usageFrequency},
    {"analysisFocus", preset.analysisFocus},
    {"components", components},
    {"scene", scene},
    {"learningGoals", preset.learningGoals},
    {"waveform", serialize_waveform(preset.waveform)},
  };
}

json serialize_metric_fixture(const AnalogMetricFixture& metric) {
  return json{
    {"label", metric.label},
    {"value", metric.value},
    {"unit", metric.unit},
  };
}

json serialize_waveform_checkpoint(const AnalogWaveformCheckpoint& checkpoint) {
  return json{
    {"sampleIndex", checkpoint.sampleIndex},
    {"expectedValue", checkpoint.expectedValue},
  };
}

json serialize_fixture(const AnalogParityFixture& fixture) {
  json metrics = json::array();
  for (const auto& metric : fixture.expectedMetrics) {
    metrics.push_back(serialize_metric_fixture(metric));
  }

  json checkpoints = json::array();
  for (const auto& checkpoint : fixture.waveformCheckpoints) {
    checkpoints.push_back(serialize_waveform_checkpoint(checkpoint));
  }

  return json{
    {"presetId", fixture.presetId},
    {"expectedMetrics", metrics},
    {"waveformSampleCount", fixture.waveformSampleCount},
    {"waveformDurationMs", fixture.waveformDurationMs},
    {"waveformCheckpoints", checkpoints},
  };
}

json serialize_parity_pack_json(const AnalogParityPack& parityPack) {
  json presets = json::array();
  for (const auto& preset : parityPack.presets) {
    presets.push_back(serialize_preset(preset));
  }

  json fixtures = json::array();
  for (const auto& fixture : parityPack.fixtures) {
    fixtures.push_back(serialize_fixture(fixture));
  }

  return json{
    {"formatVersion", parityPack.formatVersion},
    {"domain", parityPack.domain},
    {"generatedAt", parityPack.generatedAt},
    {"presets", presets},
    {"fixtures", fixtures},
  };
}

AnalogCircuitPreset parse_preset(const json& preset) {
  AnalogCircuitPreset parsedPreset{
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

AnalogMetricFixture parse_metric_fixture(const json& metric) {
  return {
    require_string(require_field(metric, "label"), "metric.label"),
    require_number<double>(require_field(metric, "value"), "metric.value"),
    require_string(require_field(metric, "unit"), "metric.unit")
  };
}

AnalogWaveformCheckpoint parse_waveform_checkpoint(const json& checkpoint) {
  return {
    require_number<int>(require_field(checkpoint, "sampleIndex"), "checkpoint.sampleIndex"),
    require_number<double>(require_field(checkpoint, "expectedValue"), "checkpoint.expectedValue")
  };
}

AnalogParityFixture parse_fixture(const json& fixture) {
  AnalogParityFixture parsedFixture{
    require_string(require_field(fixture, "presetId"), "fixture.presetId"),
    {},
    require_number<int>(require_field(fixture, "waveformSampleCount"), "fixture.waveformSampleCount"),
    require_number<double>(require_field(fixture, "waveformDurationMs"), "fixture.waveformDurationMs"),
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

AnalogParityPack parse_parity_pack_json(const json& parsedJson) {
  AnalogParityPack parityPack{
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

double get_component_value(const AnalogCircuitPreset& preset, std::string_view componentId) {
  for (const auto& component : preset.components) {
    if (component.id == componentId) {
      return component.value;
    }
  }

  throw std::invalid_argument(
    "Unknown component " + std::string(componentId) + " for preset " + preset.id
  );
}

double get_metric_value(const std::vector<AnalogMetric>& metrics, std::string_view label) {
  for (const auto& metric : metrics) {
    if (metric.label == label) {
      return metric.value;
    }
  }

  throw std::invalid_argument("Unknown metric " + std::string(label));
}

void append_wire_geometry(GeometryBuilder& builder, const AnalogScenePrimitive& primitive) {
  const double endX = primitive.x2 == 0.0 ? primitive.x : primitive.x2;
  const double endY = primitive.y2 == 0.0 ? primitive.y : primitive.y2;

  builder.add_line(
    primitive.x,
    primitive.y,
    endX,
    endY,
    kStrokeColor
  );
}

void append_node_geometry(GeometryBuilder& builder, const AnalogScenePrimitive& primitive) {
  builder.add_filled_circle(primitive.x, primitive.y, 5.0, kFillColor, 12);

  if (!primitive.label.empty()) {
    builder.add_label_stub(primitive.label, primitive.x + 10.0, primitive.y - 8.0, kLabelColor);
  }
}

void append_source_geometry(GeometryBuilder& builder, const AnalogScenePrimitive& primitive) {
  builder.add_circle_outline(primitive.x, primitive.y, 18.0, kStrokeColor, 24);
  builder.add_line(primitive.x - 6.0, primitive.y, primitive.x + 6.0, primitive.y, kStrokeColor);
  builder.add_line(primitive.x, primitive.y - 6.0, primitive.x, primitive.y + 6.0, kStrokeColor);
  builder.add_filled_rect(primitive.x - 8.0, primitive.y - 8.0, 16.0, 16.0, kFillColor);

  if (!primitive.label.empty()) {
    builder.add_label_stub(primitive.label, primitive.x - 14.0, primitive.y - 28.0, kFillColor);
  }
}

void append_resistor_geometry(GeometryBuilder& builder, const AnalogScenePrimitive& primitive) {
  const double endX = primitive.x2 == 0.0 ? primitive.x + 90.0 : primitive.x2;
  builder.add_polyline(
    {
      {primitive.x, primitive.y},
      {endX, primitive.y},
      {endX, primitive.y + 22.0},
      {primitive.x, primitive.y + 22.0},
      {primitive.x, primitive.y}
    },
    kResistorColor
  );
  builder.add_filled_rect(primitive.x, primitive.y, endX - primitive.x, 22.0, kResistorColor);

  if (!primitive.label.empty()) {
    builder.add_label_stub(primitive.label, primitive.x + 8.0, primitive.y - 20.0, kFillColor);
  }
}

void append_capacitor_geometry(GeometryBuilder& builder, const AnalogScenePrimitive& primitive) {
  const double endY = primitive.y2 == 0.0 ? primitive.y + 70.0 : primitive.y2;
  builder.add_line(primitive.x, primitive.y + 12.0, primitive.x, primitive.y + 44.0, kStrokeColor);
  builder.add_line(primitive.x + 10.0, primitive.y + 12.0, primitive.x + 10.0, primitive.y + 44.0, kStrokeColor);
  builder.add_line(primitive.x + 5.0, primitive.y, primitive.x + 5.0, primitive.y + 12.0, kStrokeColor);
  builder.add_line(primitive.x + 5.0, primitive.y + 44.0, primitive.x + 5.0, endY, kStrokeColor);
  builder.add_filled_rect(primitive.x, primitive.y + 18.0, 10.0, 20.0, kFillColor);

  if (!primitive.label.empty()) {
    builder.add_label_stub(primitive.label, primitive.x + 18.0, primitive.y + 30.0, kFillColor);
  }
}

void append_inductor_geometry(GeometryBuilder& builder, const AnalogScenePrimitive& primitive) {
  const double endX = primitive.x2 == 0.0 ? primitive.x + 80.0 : primitive.x2;
  builder.add_line(primitive.x, primitive.y, primitive.x + 6.0, primitive.y, kStrokeColor);

  for (int index = 0; index < 4; index += 1) {
    builder.add_arc_outline(
      primitive.x + 14.0 + index * 16.0,
      primitive.y,
      8.0,
      std::numbers::pi_v<double>,
      0.0,
      kStrokeColor,
      10
    );
  }

  builder.add_line(primitive.x + 78.0, primitive.y, endX, primitive.y, kStrokeColor);
  builder.add_filled_rect(primitive.x + 10.0, primitive.y - 8.0, 56.0, 16.0, kFillColor);

  if (!primitive.label.empty()) {
    builder.add_label_stub(primitive.label, primitive.x + 12.0, primitive.y - 16.0, kFillColor);
  }
}

void append_ground_geometry(GeometryBuilder& builder, const AnalogScenePrimitive& primitive) {
  builder.add_line(primitive.x, primitive.y - 18.0, primitive.x, primitive.y - 4.0, kStrokeColor);
  builder.add_line(primitive.x - 16.0, primitive.y, primitive.x + 16.0, primitive.y, kStrokeColor);
  builder.add_line(primitive.x - 10.0, primitive.y + 6.0, primitive.x + 10.0, primitive.y + 6.0, kStrokeColor);
  builder.add_line(primitive.x - 4.0, primitive.y + 12.0, primitive.x + 4.0, primitive.y + 12.0, kStrokeColor);
  builder.add_filled_rect(primitive.x - 3.0, primitive.y - 3.0, 6.0, 6.0, kFillColor);
}

void append_op_amp_geometry(GeometryBuilder& builder, const AnalogScenePrimitive& primitive) {
  builder.add_polyline(
    {
      {primitive.x - 28.0, primitive.y - 36.0},
      {primitive.x - 28.0, primitive.y + 36.0},
      {primitive.x + 26.0, primitive.y},
      {primitive.x - 28.0, primitive.y - 36.0}
    },
    kStrokeColor
  );
  builder.push_triangle_vertex(primitive.x - 28.0, primitive.y - 36.0, kFillColor);
  builder.push_triangle_vertex(primitive.x - 28.0, primitive.y + 36.0, kFillColor);
  builder.push_triangle_vertex(primitive.x + 26.0, primitive.y, kFillColor);
  builder.add_label_stub("+", primitive.x - 18.0, primitive.y - 10.0, kLabelColor);
  builder.add_label_stub("-", primitive.x - 18.0, primitive.y + 18.0, kLabelColor);

  if (!primitive.label.empty()) {
    builder.add_label_stub(primitive.label, primitive.x - 10.0, primitive.y - 48.0, kFillColor);
  }
}

void append_label_geometry(GeometryBuilder& builder, const AnalogScenePrimitive& primitive) {
  if (!primitive.label.empty()) {
    builder.add_label_stub(primitive.label, primitive.x, primitive.y, kLabelColor);
  }
}

}  // namespace

AnalogParityPack parseAnalogParityPack(const std::string& serializedParityPack) {
  const auto parsedJson = json::parse(serializedParityPack);
  AnalogParityPack parityPack = parse_parity_pack_json(parsedJson);
  validateAnalogParityPack(parityPack);
  return parityPack;
}

AnalogParityPack loadAnalogParityPack(const std::filesystem::path& parityPackPath) {
  std::ifstream parityPackStream(parityPackPath);
  if (!parityPackStream.is_open()) {
    throw std::runtime_error("Unable to open parity pack: " + parityPackPath.string());
  }

  std::ostringstream buffer;
  buffer << parityPackStream.rdbuf();
  return parseAnalogParityPack(buffer.str());
}

std::string serializeAnalogParityPack(const AnalogParityPack& parityPack) {
  validateAnalogParityPack(parityPack);
  return serialize_parity_pack_json(parityPack).dump(2);
}

void saveAnalogParityPack(const AnalogParityPack& parityPack, const std::filesystem::path& parityPackPath) {
  std::ofstream parityPackStream(parityPackPath);
  if (!parityPackStream.is_open()) {
    throw std::runtime_error("Unable to write parity pack: " + parityPackPath.string());
  }

  parityPackStream << serializeAnalogParityPack(parityPack) << '\n';
}

IndexedAnalogParityPack indexAnalogParityPack(AnalogParityPack parityPack) {
  validateAnalogParityPack(parityPack);

  IndexedAnalogParityPack indexedParityPack{std::move(parityPack), {}, {}};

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

void validateAnalogParityPack(const AnalogParityPack& parityPack) {
  if (parityPack.formatVersion != "phase-1-analog-v1") {
    throw std::invalid_argument("Parity pack formatVersion must be phase-1-analog-v1.");
  }

  if (parityPack.domain != "analog-electronics") {
    throw std::invalid_argument("Parity pack domain must be analog-electronics.");
  }

  if (parityPack.generatedAt.empty()) {
    throw std::invalid_argument("Parity pack generatedAt must be present.");
  }

  std::map<std::string, bool> presetIds;
  for (const auto& preset : parityPack.presets) {
    if (preset.id.empty()) {
      throw std::invalid_argument("Each parity pack preset must include a string id.");
    }

    presetIds.emplace(preset.id, true);
  }

  for (const auto& fixture : parityPack.fixtures) {
    if (fixture.presetId.empty()) {
      throw std::invalid_argument("Each parity fixture must include a string presetId.");
    }

    if (!presetIds.contains(fixture.presetId)) {
      throw std::invalid_argument("Parity fixture presetId " + fixture.presetId + " is missing from presets.");
    }
  }
}

std::vector<AnalogMetric> calculateMetrics(const AnalogCircuitPreset& preset) {
  if (preset.id == "rc-low-pass") {
    const double resistance = get_component_value(preset, "r1");
    const double capacitance = get_component_value(preset, "c1");
    const double cutoffHz = 1.0 / (2.0 * std::numbers::pi_v<double> * resistance * capacitance);
    const double tauMs = resistance * capacitance * 1000.0;

    return {
      {"Cutoff", cutoffHz, "Hz"},
      {"Time Constant", tauMs, "ms"},
      {"Input Step", get_component_value(preset, "vin"), "V"}
    };
  }

  if (preset.id == "rl-step") {
    const double resistance = get_component_value(preset, "r1");
    const double inductance = get_component_value(preset, "l1");
    const double sourceVoltage = get_component_value(preset, "vin");
    const double tauMs = (inductance / resistance) * 1000.0;
    const double steadyCurrent = sourceVoltage / resistance;
    const double storedEnergy = 0.5 * inductance * steadyCurrent * steadyCurrent;

    return {
      {"Time Constant", tauMs, "ms"},
      {"Steady Current", steadyCurrent * 1000.0, "mA"},
      {"Stored Energy", storedEnergy * 1000.0, "mJ"}
    };
  }

  if (preset.id == "op-amp-stage") {
    const double rg = get_component_value(preset, "rg");
    const double rf = get_component_value(preset, "rf");
    const double gain = 1.0 + rf / rg;
    const double inputAmplitude = get_component_value(preset, "vin");

    return {
      {"Closed-Loop Gain", gain, "V/V"},
      {"Input Amplitude", inputAmplitude, "Vpk"},
      {"Output Amplitude", inputAmplitude * gain, "Vpk"}
    };
  }

  return {};
}

std::vector<WaveformSample> generateWaveformSamples(
  const AnalogCircuitPreset& preset,
  double durationMs,
  std::size_t sampleCount
) {
  const double safeDurationMs = std::max(durationMs, 1.0);
  const std::size_t safeSampleCount = std::max<std::size_t>(sampleCount, 32U);
  const double step = safeDurationMs / static_cast<double>(safeSampleCount - 1U);
  const auto metrics = calculateMetrics(preset);

  std::vector<WaveformSample> samples;
  samples.reserve(safeSampleCount);

  for (std::size_t index = 0; index < safeSampleCount; ++index) {
    const double timeMs = static_cast<double>(index) * step;

    if (preset.waveform.type == "rc-step") {
      const double tauMs = get_metric_value(metrics, "Time Constant");
      const double amplitude = get_component_value(preset, "vin");
      samples.push_back({timeMs, amplitude * (1.0 - std::exp(-timeMs / tauMs))});
      continue;
    }

    if (preset.waveform.type == "rl-step") {
      const double targetCurrent = get_metric_value(metrics, "Steady Current") / 1000.0;
      const double tauMs = get_metric_value(metrics, "Time Constant");
      samples.push_back({timeMs, targetCurrent * (1.0 - std::exp(-timeMs / tauMs)) * 1000.0});
      continue;
    }

    if (preset.waveform.type == "op-amp-sine") {
      const double gain = get_metric_value(metrics, "Closed-Loop Gain");
      const double frequencyHz = preset.waveform.frequencyHz == 0.0 ? 60.0 : preset.waveform.frequencyHz;
      const double radians = (2.0 * std::numbers::pi_v<double> * frequencyHz * timeMs) / 1000.0;
      samples.push_back({timeMs, get_component_value(preset, "vin") * gain * std::sin(radians)});
      continue;
    }

    samples.push_back({timeMs, 0.0});
  }

  return samples;
}

SceneGeometry buildSceneGeometry(
  double width,
  double height,
  const std::vector<AnalogScenePrimitive>& primitives
) {
  GeometryBuilder builder{width, height, {}};

  for (const auto& primitive : primitives) {
    if (primitive.kind == "wire") {
      append_wire_geometry(builder, primitive);
      continue;
    }

    if (primitive.kind == "node") {
      append_node_geometry(builder, primitive);
      continue;
    }

    if (primitive.kind == "source") {
      append_source_geometry(builder, primitive);
      continue;
    }

    if (primitive.kind == "resistor") {
      append_resistor_geometry(builder, primitive);
      continue;
    }

    if (primitive.kind == "capacitor") {
      append_capacitor_geometry(builder, primitive);
      continue;
    }

    if (primitive.kind == "inductor") {
      append_inductor_geometry(builder, primitive);
      continue;
    }

    if (primitive.kind == "ground") {
      append_ground_geometry(builder, primitive);
      continue;
    }

    if (primitive.kind == "op-amp") {
      append_op_amp_geometry(builder, primitive);
      continue;
    }

    if (primitive.kind == "label") {
      append_label_geometry(builder, primitive);
    }
  }

  return builder.geometry;
}

}  // namespace visual_electronics_vulkan