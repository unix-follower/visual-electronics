#include "visual_electronics_vulkan/control_systems_parity.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iomanip>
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

struct GeometryBuilder {
  double width;
  double height;
  SceneGeometry geometry;

  [[nodiscard]] std::pair<float, float> toClipSpace(const double x, const double y) const {
    const auto clipX = static_cast<float>((x / width) * 2.0 - 1.0);
    const auto clipY = static_cast<float>(1.0 - (y / height) * 2.0);
    return {clipX, clipY};
  }

  void pushLineVertex(const double x, const double y, const RgbaColor& color) {
    const auto [clipX, clipY] = toClipSpace(x, y);
    geometry.lineVertices.insert(
      geometry.lineVertices.end(),
      {clipX, clipY, color.red, color.green, color.blue, color.alpha}
    );
  }

  void pushTriangleVertex(const double x, const double y, const RgbaColor& color) {
    const auto [clipX, clipY] = toClipSpace(x, y);
    geometry.triangleVertices.insert(
      geometry.triangleVertices.end(),
      {clipX, clipY, color.red, color.green, color.blue, color.alpha}
    );
  }

  void addLine(const double x1, const double y1, const double x2, const double y2, const RgbaColor& color) {
    pushLineVertex(x1, y1, color);
    pushLineVertex(x2, y2, color);
  }

  void addFilledRect(const double x, const double y, const double widthValue, const double heightValue, const RgbaColor& color) {
    pushTriangleVertex(x, y, color);
    pushTriangleVertex(x + widthValue, y, color);
    pushTriangleVertex(x + widthValue, y + heightValue, color);
    pushTriangleVertex(x, y, color);
    pushTriangleVertex(x + widthValue, y + heightValue, color);
    pushTriangleVertex(x, y + heightValue, color);
  }

  void addRectOutline(const double x, const double y, const double widthValue, const double heightValue, const RgbaColor& color) {
    addLine(x, y, x + widthValue, y, color);
    addLine(x + widthValue, y, x + widthValue, y + heightValue, color);
    addLine(x + widthValue, y + heightValue, x, y + heightValue, color);
    addLine(x, y + heightValue, x, y, color);
  }

  void addPolyline(const std::vector<std::pair<double, double>>& points, const RgbaColor& color) {
    if (points.size() < 2) {
      return;
    }

    for (std::size_t index = 1; index < points.size(); ++index) {
      addLine(points[index - 1].first, points[index - 1].second, points[index].first, points[index].second, color);
    }
  }

  void addLabelStub(const std::string& label, const double x, const double y, const RgbaColor& color) {
    if (label.empty()) {
      return;
    }

    const auto widthValue = std::max(18.0, static_cast<double>(label.size()) * 4.0);
    addLine(x, y, x + widthValue, y, color);
    addFilledRect(x, y - 4.0, std::min(widthValue, 18.0), 4.0, color);
  }
};

struct ControlShapeParameters {
  double kp;
  double ki;
  double kd;
  double plantGain;
  double plantTau;
  double setpoint;
  double disturbance;
  double limit;
  double target;
  double riseTimeMs;
  double settlingTimeMs;
  double overshoot;
  double steadyStateError;
  bool saturated;
  double speed;
  double damping;
};

constexpr double kDefaultWaveformDurationMs = 6000.0;
constexpr RgbaColor kStrokeColor{0.16470589F, 0.3137255F, 0.41960785F, 1.0F};
constexpr RgbaColor kFillColor{0.72156864F, 0.8666667F, 0.8392157F, 1.0F};
constexpr RgbaColor kLabelColor{0.2784314F, 0.33333334F, 0.38431373F, 1.0F};
constexpr RgbaColor kAccentColor{0.9019608F, 0.50980395F, 0.21960784F, 1.0F};
constexpr std::array<RgbaColor, 4> kWaveformSignalColors{{
  RgbaColor{0.9529412F, 0.73333335F, 0.2901961F, 1.0F},
  RgbaColor{0.34901962F, 0.7176471F, 0.92156863F, 1.0F},
  RgbaColor{0.9137255F, 0.45490196F, 0.3529412F, 1.0F},
  RgbaColor{0.42352942F, 0.80784315F, 0.5882353F, 1.0F},
}};

template <typename NumericType>
NumericType requireNumber(const json& value, std::string_view fieldName) {
  if (!value.is_number()) {
    throw std::invalid_argument(std::string(fieldName) + " must be numeric.");
  }

  return value.get<NumericType>();
}

std::string requireString(const json& value, std::string_view fieldName) {
  if (!value.is_string()) {
    throw std::invalid_argument(std::string(fieldName) + " must be a string.");
  }

  return value.get<std::string>();
}

const json& requireField(const json& object, std::string_view fieldName) {
  if (!object.is_object() || !object.contains(fieldName)) {
    throw std::invalid_argument("Missing required field: " + std::string(fieldName));
  }

  return object.at(fieldName);
}

double roundValue(const double value) {
  return std::round(value * 1000.0) / 1000.0;
}

double clampValue(const double value, const double minValue, const double maxValue) {
  return std::min(std::max(value, minValue), maxValue);
}

std::vector<std::string> parseStringArray(const json& values, std::string_view fieldName) {
  if (!values.is_array()) {
    throw std::invalid_argument(std::string(fieldName) + " must be an array.");
  }

  std::vector<std::string> result;
  result.reserve(values.size());
  for (const auto& value : values) {
    result.push_back(requireString(value, fieldName));
  }
  return result;
}

ControlComponentSpec parseComponent(const json& component) {
  return {
    requireString(requireField(component, "id"), "component.id"),
    requireString(requireField(component, "label"), "component.label"),
    requireString(requireField(component, "kind"), "component.kind"),
    requireNumber<double>(requireField(component, "value"), "component.value"),
    requireString(requireField(component, "unit"), "component.unit")
  };
}

ControlScenePrimitive parsePrimitive(const json& primitive) {
  ControlScenePrimitive parsedPrimitive{
    requireString(requireField(primitive, "id"), "primitive.id"),
    requireString(requireField(primitive, "kind"), "primitive.kind"),
    requireNumber<double>(requireField(primitive, "x"), "primitive.x"),
    requireNumber<double>(requireField(primitive, "y"), "primitive.y"),
    {},
    {}
  };

  if (primitive.contains("label") && !primitive.at("label").is_null()) {
    parsedPrimitive.label = requireString(primitive.at("label"), "primitive.label");
  }

  if (primitive.contains("componentId") && !primitive.at("componentId").is_null()) {
    parsedPrimitive.componentId = requireString(primitive.at("componentId"), "primitive.componentId");
  }

  return parsedPrimitive;
}

ControlWaveformProfile parseWaveform(const json& waveform) {
  return {
    requireString(requireField(waveform, "type"), "waveform.type"),
    parseStringArray(requireField(waveform, "signalOrder"), "waveform.signalOrder"),
    requireNumber<double>(requireField(waveform, "sampleRateHz"), "waveform.sampleRateHz")
  };
}

ControlSystemsPreset parsePreset(const json& preset) {
  ControlSystemsPreset parsedPreset{
    requireString(requireField(preset, "id"), "preset.id"),
    requireString(requireField(preset, "title"), "preset.title"),
    requireString(requireField(preset, "summary"), "preset.summary"),
    requireString(requireField(preset, "usageFrequency"), "preset.usageFrequency"),
    requireString(requireField(preset, "analysisFocus"), "preset.analysisFocus"),
    {},
    {},
    parseStringArray(requireField(preset, "learningGoals"), "preset.learningGoals"),
    parseWaveform(requireField(preset, "waveform"))
  };

  const auto& components = requireField(preset, "components");
  if (!components.is_array()) {
    throw std::invalid_argument("preset.components must be an array.");
  }

  parsedPreset.components.reserve(components.size());
  for (const auto& component : components) {
    parsedPreset.components.push_back(parseComponent(component));
  }

  const auto& scene = requireField(preset, "scene");
  if (!scene.is_array()) {
    throw std::invalid_argument("preset.scene must be an array.");
  }

  parsedPreset.scene.reserve(scene.size());
  for (const auto& primitive : scene) {
    parsedPreset.scene.push_back(parsePrimitive(primitive));
  }

  return parsedPreset;
}

ControlMetricFixture parseMetricFixture(const json& metric) {
  return {
    requireString(requireField(metric, "label"), "metric.label"),
    requireNumber<double>(requireField(metric, "value"), "metric.value"),
    requireString(requireField(metric, "unit"), "metric.unit")
  };
}

ControlWaveformCheckpoint parseWaveformCheckpoint(const json& checkpoint) {
  ControlWaveformCheckpoint parsedCheckpoint{
    requireNumber<int>(requireField(checkpoint, "sampleIndex"), "checkpoint.sampleIndex"),
    {}
  };

  const auto& expectedSignals = requireField(checkpoint, "expectedSignals");
  if (!expectedSignals.is_object()) {
    throw std::invalid_argument("checkpoint.expectedSignals must be an object.");
  }

  for (auto iterator = expectedSignals.begin(); iterator != expectedSignals.end(); ++iterator) {
    parsedCheckpoint.expectedSignals.emplace(
      iterator.key(),
      requireNumber<double>(iterator.value(), "checkpoint.expectedSignals[signal]")
    );
  }

  return parsedCheckpoint;
}

ControlParityFixture parseFixture(const json& fixture) {
  ControlParityFixture parsedFixture{
    requireString(requireField(fixture, "presetId"), "fixture.presetId"),
    requireNumber<double>(requireField(fixture, "waveformDurationMs"), "fixture.waveformDurationMs"),
    requireNumber<int>(requireField(fixture, "waveformSampleCount"), "fixture.waveformSampleCount"),
    {},
    {}
  };

  const auto& metrics = requireField(fixture, "expectedMetrics");
  if (!metrics.is_array()) {
    throw std::invalid_argument("fixture.expectedMetrics must be an array.");
  }

  parsedFixture.expectedMetrics.reserve(metrics.size());
  for (const auto& metric : metrics) {
    parsedFixture.expectedMetrics.push_back(parseMetricFixture(metric));
  }

  const auto& checkpoints = requireField(fixture, "waveformCheckpoints");
  if (!checkpoints.is_array()) {
    throw std::invalid_argument("fixture.waveformCheckpoints must be an array.");
  }

  parsedFixture.waveformCheckpoints.reserve(checkpoints.size());
  for (const auto& checkpoint : checkpoints) {
    parsedFixture.waveformCheckpoints.push_back(parseWaveformCheckpoint(checkpoint));
  }

  return parsedFixture;
}

ControlSystemsParityPack parseParityPackJson(const json& root) {
  ControlSystemsParityPack parityPack{
    requireString(requireField(root, "formatVersion"), "formatVersion"),
    requireString(requireField(root, "domain"), "domain"),
    requireString(requireField(root, "generatedAt"), "generatedAt"),
    {},
    {}
  };

  const auto& presets = requireField(root, "presets");
  if (!presets.is_array()) {
    throw std::invalid_argument("presets must be an array.");
  }

  parityPack.presets.reserve(presets.size());
  for (const auto& preset : presets) {
    parityPack.presets.push_back(parsePreset(preset));
  }

  const auto& fixtures = requireField(root, "fixtures");
  if (!fixtures.is_array()) {
    throw std::invalid_argument("fixtures must be an array.");
  }

  parityPack.fixtures.reserve(fixtures.size());
  for (const auto& fixture : fixtures) {
    parityPack.fixtures.push_back(parseFixture(fixture));
  }

  return parityPack;
}

json serializeMetric(const ControlMetricFixture& metric) {
  return json{{"label", metric.label}, {"value", metric.value}, {"unit", metric.unit}};
}

json serializeWaveformCheckpoint(const ControlWaveformCheckpoint& checkpoint) {
  return json{{"sampleIndex", checkpoint.sampleIndex}, {"expectedSignals", checkpoint.expectedSignals}};
}

json serializeFixture(const ControlParityFixture& fixture) {
  json serializedFixture = {
    {"presetId", fixture.presetId},
    {"waveformDurationMs", fixture.waveformDurationMs},
    {"waveformSampleCount", fixture.waveformSampleCount}
  };
  serializedFixture["expectedMetrics"] = json::array();
  for (const auto& metric : fixture.expectedMetrics) {
    serializedFixture["expectedMetrics"].push_back(serializeMetric(metric));
  }
  serializedFixture["waveformCheckpoints"] = json::array();
  for (const auto& checkpoint : fixture.waveformCheckpoints) {
    serializedFixture["waveformCheckpoints"].push_back(serializeWaveformCheckpoint(checkpoint));
  }
  return serializedFixture;
}

json serializeComponent(const ControlComponentSpec& component) {
  return json{
    {"id", component.id},
    {"label", component.label},
    {"kind", component.kind},
    {"value", component.value},
    {"unit", component.unit}
  };
}

json serializePrimitive(const ControlScenePrimitive& primitive) {
  json serializedPrimitive = {
    {"id", primitive.id},
    {"kind", primitive.kind},
    {"x", primitive.x},
    {"y", primitive.y}
  };
  if (!primitive.label.empty()) {
    serializedPrimitive["label"] = primitive.label;
  }
  if (!primitive.componentId.empty()) {
    serializedPrimitive["componentId"] = primitive.componentId;
  }
  return serializedPrimitive;
}

json serializeWaveform(const ControlWaveformProfile& waveform) {
  return json{{"type", waveform.type}, {"signalOrder", waveform.signalOrder}, {"sampleRateHz", waveform.sampleRateHz}};
}

json serializePreset(const ControlSystemsPreset& preset) {
  json serializedPreset = {
    {"id", preset.id},
    {"title", preset.title},
    {"summary", preset.summary},
    {"usageFrequency", preset.usageFrequency},
    {"analysisFocus", preset.analysisFocus},
    {"learningGoals", preset.learningGoals},
    {"waveform", serializeWaveform(preset.waveform)}
  };
  serializedPreset["components"] = json::array();
  for (const auto& component : preset.components) {
    serializedPreset["components"].push_back(serializeComponent(component));
  }
  serializedPreset["scene"] = json::array();
  for (const auto& primitive : preset.scene) {
    serializedPreset["scene"].push_back(serializePrimitive(primitive));
  }
  return serializedPreset;
}

json serializeParityPackJson(const ControlSystemsParityPack& parityPack) {
  json serializedParityPack = {
    {"formatVersion", parityPack.formatVersion},
    {"domain", parityPack.domain},
    {"generatedAt", parityPack.generatedAt}
  };

  serializedParityPack["presets"] = json::array();
  for (const auto& preset : parityPack.presets) {
    serializedParityPack["presets"].push_back(serializePreset(preset));
  }

  serializedParityPack["fixtures"] = json::array();
  for (const auto& fixture : parityPack.fixtures) {
    serializedParityPack["fixtures"].push_back(serializeFixture(fixture));
  }

  return serializedParityPack;
}

double getComponentValue(const ControlSystemsPreset& preset, const std::string& componentId) {
  const auto iterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [&componentId](const ControlComponentSpec& component) { return component.id == componentId; }
  );

  return iterator == preset.components.end() ? 0.0 : iterator->value;
}

ControlMetric buildMetric(const std::string& label, const double value, const std::string& unit) {
  return {label, roundValue(value), unit};
}

std::string describeComponent(const ControlComponentSpec& component) {
  std::ostringstream stream;
  stream << component.label << ' ' << std::fixed << std::setprecision(2) << component.value;
  if (component.unit != "gain") {
    stream << ' ' << component.unit;
  }
  return stream.str();
}

ControlShapeParameters computeShapeParameters(const ControlSystemsPreset& preset) {
  const auto kp = getComponentValue(preset, "kp");
  const auto ki = getComponentValue(preset, "ki");
  const auto kd = getComponentValue(preset, "kd");
  const auto plantGain = getComponentValue(preset, "plantGain");
  const auto plantTau = std::max(0.2, getComponentValue(preset, "plantTau"));
  const auto setpoint = getComponentValue(preset, "setpoint");
  const auto disturbance = getComponentValue(preset, "disturbance");
  const auto limit = std::max(0.5, getComponentValue(preset, "limit"));
  const auto controllerStrength = std::max(0.2, kp + 0.45 * ki + 0.25 * kd);
  const auto damping = clampValue(0.48 + 0.09 * kd + 0.02 * kp, 0.32, 0.95);
  const auto speed = clampValue((controllerStrength * plantGain) / plantTau, 0.25, 5.0);
  const auto target = std::max(0.1, setpoint * plantGain);
  const auto disturbanceRatio = disturbance / std::max(0.1, target);
  const auto overshootRatio = clampValue((0.62 - damping) * 0.58 + 0.12 * disturbanceRatio, 0.0, 0.4);
  const auto steadyStateError = clampValue((target * (1.0 / (1.0 + ki + kp * 0.2))) + disturbance * 0.08, 0.0, target * 0.8);
  const auto riseTimeMs = clampValue(1250.0 / speed, 260.0, kDefaultWaveformDurationMs * 0.72);
  const auto settlingTimeMs = clampValue(riseTimeMs * (1.45 + (1.0 - damping)), riseTimeMs + 120.0, kDefaultWaveformDurationMs * 0.92);
  const auto overshoot = target * overshootRatio;
  const auto saturated = target + overshoot > limit;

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
    damping
  };
}

std::pair<double, double> signalBounds(
  const std::vector<ControlWaveformSample>& samples,
  const std::string& signalId
) {
  double minValue = samples.front().signals.contains(signalId) ? samples.front().signals.at(signalId) : 0.0;
  double maxValue = minValue;
  for (const auto& sample : samples) {
    const auto iterator = sample.signals.find(signalId);
    const auto signalValue = iterator == sample.signals.end() ? 0.0 : iterator->second;
    minValue = std::min(minValue, signalValue);
    maxValue = std::max(maxValue, signalValue);
  }
  return {minValue, maxValue};
}

double mapValue(const double value, const double minValue, const double maxValue, const double lowY, const double highY) {
  if (std::abs(maxValue - minValue) < 1e-6) {
    return (lowY + highY) * 0.5;
  }

  const auto normalized = (value - minValue) / (maxValue - minValue);
  return lowY - normalized * (lowY - highY);
}

}  // namespace

ControlSystemsParityPack parseControlSystemsParityPack(const std::string& serializedParityPack) {
  const auto root = json::parse(serializedParityPack);
  const auto parityPack = parseParityPackJson(root);
  validateControlSystemsParityPack(parityPack);
  return parityPack;
}

ControlSystemsParityPack loadControlSystemsParityPack(const std::filesystem::path& parityPackPath) {
  std::ifstream parityPackFile(parityPackPath);
  if (!parityPackFile) {
    throw std::runtime_error("Unable to open control-systems parity pack at " + parityPackPath.string());
  }

  std::ostringstream buffer;
  buffer << parityPackFile.rdbuf();
  return parseControlSystemsParityPack(buffer.str());
}

std::string serializeControlSystemsParityPack(const ControlSystemsParityPack& parityPack) {
  validateControlSystemsParityPack(parityPack);
  return serializeParityPackJson(parityPack).dump(2) + '\n';
}

void saveControlSystemsParityPack(
  const ControlSystemsParityPack& parityPack,
  const std::filesystem::path& parityPackPath
) {
  std::ofstream parityPackFile(parityPackPath);
  if (!parityPackFile) {
    throw std::runtime_error("Unable to write control-systems parity pack to " + parityPackPath.string());
  }

  parityPackFile << serializeControlSystemsParityPack(parityPack);
}

IndexedControlSystemsParityPack indexControlSystemsParityPack(ControlSystemsParityPack parityPack) {
  validateControlSystemsParityPack(parityPack);

  IndexedControlSystemsParityPack indexedParityPack{std::move(parityPack), {}, {}};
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

void validateControlSystemsParityPack(const ControlSystemsParityPack& parityPack) {
  if (parityPack.formatVersion != "phase-13-control-systems-v1") {
    throw std::invalid_argument("Control-systems parity pack formatVersion must be phase-13-control-systems-v1.");
  }

  if (parityPack.domain != "control-systems") {
    throw std::invalid_argument("Control-systems parity pack domain must be control-systems.");
  }

  if (parityPack.generatedAt.empty()) {
    throw std::invalid_argument("Control-systems parity pack generatedAt must be present.");
  }

  if (parityPack.presets.empty()) {
    throw std::invalid_argument("Control-systems parity pack must include at least one preset.");
  }

  if (parityPack.fixtures.empty()) {
    throw std::invalid_argument("Control-systems parity pack must include at least one fixture.");
  }

  std::map<std::string, bool> presetIds;
  for (const auto& preset : parityPack.presets) {
    if (preset.id.empty()) {
      throw std::invalid_argument("Control-systems preset id must not be empty.");
    }

    presetIds.emplace(preset.id, true);
  }

  for (const auto& fixture : parityPack.fixtures) {
    if (fixture.presetId.empty()) {
      throw std::invalid_argument("Control-systems parity fixture presetId must not be empty.");
    }

    if (!presetIds.contains(fixture.presetId)) {
      throw std::invalid_argument("Parity fixture presetId " + fixture.presetId + " is missing from presets.");
    }

    if (fixture.waveformSampleCount <= 0) {
      throw std::invalid_argument("Each control-systems parity fixture must include a positive waveformSampleCount.");
    }

    if (fixture.waveformDurationMs <= 0.0) {
      throw std::invalid_argument("Each control-systems parity fixture must include a positive waveformDurationMs.");
    }

    if (fixture.expectedMetrics.empty()) {
      throw std::invalid_argument("Each control-systems parity fixture must include expected metrics.");
    }

    if (fixture.waveformCheckpoints.empty()) {
      throw std::invalid_argument("Each control-systems parity fixture must include waveform checkpoints.");
    }
  }
}

SceneGeometry buildControlSystemsSceneGeometry(
  const double width,
  const double height,
  const std::vector<ControlScenePrimitive>& primitives
) {
  GeometryBuilder builder{width, height, {}};

  for (const auto& primitive : primitives) {
    if (primitive.kind == "label") {
      builder.addLabelStub(primitive.label, primitive.x, primitive.y, kLabelColor);
      continue;
    }

    const auto blockWidth = primitive.kind == "actuator" ? 92.0 : 82.0;
    const auto blockHeight = primitive.kind == "sum" ? 34.0 : 30.0;
    const auto fillColor = primitive.kind == "signal" || primitive.kind == "actuator" ? kAccentColor : kFillColor;
    builder.addFilledRect(primitive.x, primitive.y, blockWidth, blockHeight, fillColor);
    builder.addRectOutline(primitive.x, primitive.y, blockWidth, blockHeight, kStrokeColor);
    builder.addLabelStub(primitive.label, primitive.x + 6.0, primitive.y + 12.0, kLabelColor);
  }

  return builder.geometry;
}

SceneGeometry buildControlSystemsWaveformGeometry(
  const double width,
  const double height,
  const ControlWaveformProfile& waveform,
  const std::vector<ControlWaveformSample>& samples
) {
  GeometryBuilder builder{width, height, {}};
  if (samples.size() < 2 || waveform.signalOrder.empty()) {
    return builder.geometry;
  }

  const auto panelX = width * 0.54;
  const auto panelY = height * 0.08;
  const auto panelWidth = width * 0.40;
  const auto panelHeight = height * 0.80;
  builder.addFilledRect(panelX, panelY, panelWidth, panelHeight, RgbaColor{0.047058824F, 0.08627451F, 0.10980392F, 0.84F});
  builder.addRectOutline(panelX, panelY, panelWidth, panelHeight, kStrokeColor);
  builder.addLabelStub("Waveforms", panelX + 10.0, panelY - 10.0, kLabelColor);

  const auto laneCount = static_cast<double>(waveform.signalOrder.size());
  const auto laneHeight = panelHeight / laneCount;
  const auto firstTime = samples.front().timeMs;
  const auto lastTime = samples.back().timeMs;
  const auto timeSpan = std::max(lastTime - firstTime, 1.0);

  for (std::size_t signalIndex = 0; signalIndex < waveform.signalOrder.size(); ++signalIndex) {
    const auto& signalId = waveform.signalOrder[signalIndex];
    const auto [minValue, maxValue] = signalBounds(samples, signalId);
    const auto laneTop = panelY + static_cast<double>(signalIndex) * laneHeight;
    const auto laneBottom = laneTop + laneHeight;
    const auto laneMid = (laneTop + laneBottom) * 0.5;
    const auto color = kWaveformSignalColors[signalIndex % kWaveformSignalColors.size()];

    builder.addLine(panelX + 8.0, laneMid, panelX + panelWidth - 8.0, laneMid, RgbaColor{0.18039216F, 0.27058825F, 0.31764707F, 1.0F});
    builder.addLabelStub(signalId, panelX + 10.0, laneTop + 16.0, color);

    std::vector<std::pair<double, double>> polyline;
    polyline.reserve(samples.size());
    for (const auto& sample : samples) {
      const auto iterator = sample.signals.find(signalId);
      const auto signalValue = iterator == sample.signals.end() ? 0.0 : iterator->second;
      const auto normalizedTime = (sample.timeMs - firstTime) / timeSpan;
      const auto x = panelX + 16.0 + normalizedTime * (panelWidth - 28.0);
      const auto y = mapValue(signalValue, minValue, maxValue, laneBottom - 10.0, laneTop + 8.0);
      polyline.emplace_back(x, y);
    }

    builder.addPolyline(polyline, color);
  }

  return builder.geometry;
}

std::vector<ControlMetric> calculateMetrics(const ControlSystemsPreset& preset) {
  const auto shape = computeShapeParameters(preset);
  const auto overshootPercent = shape.target == 0.0 ? 0.0 : (shape.overshoot / shape.target) * 100.0;
  const auto quality = shape.saturated
    ? 74.0 - overshootPercent * 0.25
    : 92.0 - overshootPercent * 0.18 - shape.steadyStateError * 9.0;

  return {
    buildMetric("Rise Time", shape.riseTimeMs, "ms"),
    buildMetric("Settling Time", shape.settlingTimeMs, "ms"),
    buildMetric("Overshoot", overshootPercent, "%"),
    buildMetric("Steady-State Error", shape.steadyStateError, "unit"),
    buildMetric("Control Quality", clampValue(quality, 0.0, 100.0), "%")
  };
}

std::vector<ControlWaveformSample> generateWaveformSamples(
  const ControlSystemsPreset& preset,
  const double durationMs,
  const std::size_t sampleCount
) {
  const auto boundedSampleCount = std::max<std::size_t>(2U, sampleCount);
  const auto shape = computeShapeParameters(preset);

  std::vector<ControlWaveformSample> samples;
  samples.reserve(boundedSampleCount);

  for (std::size_t index = 0; index < boundedSampleCount; ++index) {
    const auto phase = boundedSampleCount == 1U ? 1.0 : static_cast<double>(index) / static_cast<double>(boundedSampleCount - 1U);
    const auto timeMs = roundValue(durationMs * phase);
    const auto normalizedTime = timeMs / std::max(1.0, shape.settlingTimeMs);
    const auto decay = std::exp(-shape.damping * 3.6 * normalizedTime);
    const auto oscillation = std::sin(std::numbers::pi * std::min(1.0, normalizedTime));
    const auto rawOutput = shape.target * (1.0 - decay) + shape.overshoot * decay * oscillation;
    const auto disturbedOutput = rawOutput - shape.disturbance * std::exp(-normalizedTime * 2.2);
    const auto output = roundValue(clampValue(disturbedOutput, 0.0, shape.limit));
    const auto error = roundValue(shape.target - output + shape.steadyStateError * (1.0 - std::min(1.0, normalizedTime)));
    const auto control = roundValue(clampValue(shape.kp * error + shape.ki * phase + shape.kd * (oscillation * 0.3), -shape.limit, shape.limit));

    samples.push_back({
      timeMs,
      {
        {"setpoint", roundValue(shape.target)},
        {"output", output},
        {"error", error},
        {"control", control}
      }
    });
  }

  return samples;
}

ControlSystemsPreset buildWorkingCircuit(
  const ControlSystemsPreset& preset,
  const std::map<std::string, double>& componentValues
) {
  ControlSystemsPreset workingCircuit = preset;

  for (auto& component : workingCircuit.components) {
    const auto iterator = componentValues.find(component.id);
    if (iterator == componentValues.end()) {
      continue;
    }

    component.value = iterator->second;
  }

  std::map<std::string, const ControlComponentSpec*> componentMap;
  for (const auto& component : workingCircuit.components) {
    componentMap.emplace(component.id, &component);
  }

  for (auto& primitive : workingCircuit.scene) {
    if (primitive.componentId.empty()) {
      continue;
    }

    const auto iterator = componentMap.find(primitive.componentId);
    if (iterator == componentMap.end()) {
      continue;
    }

    primitive.label = describeComponent(*iterator->second);
  }

  return workingCircuit;
}

}  // namespace visual_electronics_vulkan