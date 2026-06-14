#include "visual_electronics_vulkan/semiconductor_microelectronics_parity.hpp"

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

struct DiodeParameters {
  double sourceVoltage;
  double seriesResistance;
  double junctionDrop;
  double forwardCurrentMa;
  double powerMw;
  double dynamicResistance;
  double voltageHeadroomMv;
  double conductionRatio;
};

struct BjtParameters {
  double sourceVoltage;
  double baseBias;
  double collectorResistance;
  double emitterResistance;
  double emitterVoltage;
  double collectorCurrentMa;
  double collectorVoltage;
  double stageGain;
  double headroom;
};

struct MosfetParameters {
  double busVoltage;
  double gateDrive;
  double threshold;
  double loadCurrent;
  double rdsOn;
  double gateMargin;
  double drainDrop;
  double conductionLoss;
  double channelUtilization;
  double efficiency;
};

struct AmplifierParameters {
  double sourceVoltage;
  double inputAmplitude;
  double gainMagnitude;
  double collectorBias;
};

constexpr double kDefaultWaveformDurationMs = 6000.0;
constexpr RgbaColor kStrokeColor{0.25882354F, 0.22745098F, 0.14901961F, 1.0F};
constexpr RgbaColor kFillColor{0.92156863F, 0.8039216F, 0.5411765F, 1.0F};
constexpr RgbaColor kProbeColor{0.972549F, 0.6862745F, 0.33333334F, 1.0F};
constexpr RgbaColor kLabelColor{0.30588236F, 0.2F, 0.11372549F, 1.0F};
constexpr std::array<RgbaColor, 4> kWaveformSignalColors{{
  RgbaColor{0.9372549F, 0.6117647F, 0.22745098F, 1.0F},
  RgbaColor{0.7607843F, 0.32941177F, 0.20784314F, 1.0F},
  RgbaColor{0.25882354F, 0.49803922F, 0.43137255F, 1.0F},
  RgbaColor{0.40392157F, 0.2784314F, 0.16862746F, 1.0F},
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
  const auto rounded = std::round(value * 1000.0) / 1000.0;
  return rounded == 0.0 ? 0.0 : rounded;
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

SemiconductorComponentSpec parseComponent(const json& component) {
  return {
    requireString(requireField(component, "id"), "component.id"),
    requireString(requireField(component, "label"), "component.label"),
    requireString(requireField(component, "kind"), "component.kind"),
    requireNumber<double>(requireField(component, "value"), "component.value"),
    requireString(requireField(component, "unit"), "component.unit")
  };
}

SemiconductorScenePrimitive parsePrimitive(const json& primitive) {
  SemiconductorScenePrimitive parsedPrimitive{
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

SemiconductorWaveformProfile parseWaveform(const json& waveform) {
  return {
    requireString(requireField(waveform, "type"), "waveform.type"),
    parseStringArray(requireField(waveform, "signalOrder"), "waveform.signalOrder"),
    requireNumber<double>(requireField(waveform, "sampleRateHz"), "waveform.sampleRateHz")
  };
}

SemiconductorMicroelectronicsPreset parsePreset(const json& preset) {
  SemiconductorMicroelectronicsPreset parsedPreset{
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

SemiconductorMetricFixture parseMetricFixture(const json& metric) {
  return {
    requireString(requireField(metric, "label"), "metric.label"),
    requireNumber<double>(requireField(metric, "value"), "metric.value"),
    requireString(requireField(metric, "unit"), "metric.unit")
  };
}

SemiconductorWaveformCheckpoint parseWaveformCheckpoint(const json& checkpoint) {
  SemiconductorWaveformCheckpoint parsedCheckpoint{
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

SemiconductorParityFixture parseFixture(const json& fixture) {
  SemiconductorParityFixture parsedFixture{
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

SemiconductorMicroelectronicsParityPack parseParityPackJson(const json& root) {
  SemiconductorMicroelectronicsParityPack parityPack{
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

json serializeMetric(const SemiconductorMetricFixture& metric) {
  return json{{"label", metric.label}, {"value", metric.value}, {"unit", metric.unit}};
}

json serializeWaveformCheckpoint(const SemiconductorWaveformCheckpoint& checkpoint) {
  return json{{"sampleIndex", checkpoint.sampleIndex}, {"expectedSignals", checkpoint.expectedSignals}};
}

json serializeFixture(const SemiconductorParityFixture& fixture) {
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

json serializeComponent(const SemiconductorComponentSpec& component) {
  return json{
    {"id", component.id},
    {"label", component.label},
    {"kind", component.kind},
    {"value", component.value},
    {"unit", component.unit}
  };
}

json serializePrimitive(const SemiconductorScenePrimitive& primitive) {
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

json serializeWaveform(const SemiconductorWaveformProfile& waveform) {
  return json{{"type", waveform.type}, {"signalOrder", waveform.signalOrder}, {"sampleRateHz", waveform.sampleRateHz}};
}

json serializePreset(const SemiconductorMicroelectronicsPreset& preset) {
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

json serializeParityPackJson(const SemiconductorMicroelectronicsParityPack& parityPack) {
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

double getComponentValue(const SemiconductorMicroelectronicsPreset& preset, const std::string& componentId) {
  const auto iterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [&componentId](const SemiconductorComponentSpec& component) { return component.id == componentId; }
  );

  return iterator == preset.components.end() ? 0.0 : iterator->value;
}

SemiconductorMetric buildMetric(const std::string& label, const double value, const std::string& unit) {
  return {label, roundValue(value), unit};
}

std::string formatComponentValue(const SemiconductorComponentSpec& component) {
  std::ostringstream stream;
  const auto decimals = std::abs(component.value) >= 10.0 ? 1 : 2;
  stream << component.label << ' ' << std::fixed << std::setprecision(decimals) << component.value;
  if (component.unit != "ratio") {
    stream << ' ' << component.unit;
  }
  return stream.str();
}

DiodeParameters buildDiodeParameters(const SemiconductorMicroelectronicsPreset& preset) {
  const auto sourceVoltage = getComponentValue(preset, "sourceVoltage");
  const auto seriesResistance = std::max(0.05, getComponentValue(preset, "seriesResistance"));
  const auto junctionDrop = getComponentValue(preset, "junctionDrop");
  const auto thermalSlope = std::max(12.0, getComponentValue(preset, "thermalSlope"));
  const auto forwardCurrentMa = clampValue((sourceVoltage - junctionDrop) / seriesResistance, 0.0, 80.0);
  const auto powerMw = sourceVoltage * forwardCurrentMa;
  const auto dynamicResistance = thermalSlope / std::max(forwardCurrentMa, 0.2);
  const auto voltageHeadroomMv = std::max(0.0, (sourceVoltage - junctionDrop) * 1000.0);
  const auto conductionRatio = clampValue(
    (forwardCurrentMa / std::max(sourceVoltage / seriesResistance, 0.1)) * 100.0,
    0.0,
    100.0
  );

  return {
    sourceVoltage,
    seriesResistance,
    junctionDrop,
    forwardCurrentMa,
    powerMw,
    dynamicResistance,
    voltageHeadroomMv,
    conductionRatio
  };
}

BjtParameters buildBjtParameters(const SemiconductorMicroelectronicsPreset& preset) {
  const auto sourceVoltage = getComponentValue(preset, "sourceVoltage");
  const auto baseBias = getComponentValue(preset, "baseBias");
  const auto beta = std::max(20.0, getComponentValue(preset, "beta"));
  const auto collectorResistance = std::max(0.2, getComponentValue(preset, "collectorResistance"));
  const auto emitterResistance = std::max(0.1, getComponentValue(preset, "emitterResistance"));
  const auto emitterVoltage = clampValue(baseBias - 0.68, 0.0, sourceVoltage);
  const auto collectorCurrentMa = clampValue((emitterVoltage / emitterResistance) * (1.0 - 1.0 / beta), 0.0, 30.0);
  const auto collectorVoltage = clampValue(sourceVoltage - collectorCurrentMa * collectorResistance, 0.0, sourceVoltage);
  const auto stageGain = collectorResistance / emitterResistance;
  const auto headroom = clampValue((collectorVoltage / std::max(sourceVoltage, 0.1)) * 100.0, 0.0, 100.0);

  return {
    sourceVoltage,
    baseBias,
    collectorResistance,
    emitterResistance,
    emitterVoltage,
    collectorCurrentMa,
    collectorVoltage,
    stageGain,
    headroom
  };
}

MosfetParameters buildMosfetParameters(const SemiconductorMicroelectronicsPreset& preset) {
  const auto busVoltage = getComponentValue(preset, "busVoltage");
  const auto gateDrive = getComponentValue(preset, "gateDrive");
  const auto threshold = getComponentValue(preset, "threshold");
  const auto loadCurrent = std::max(0.0, getComponentValue(preset, "loadCurrent"));
  const auto rdsOn = std::max(0.001, getComponentValue(preset, "rdsOn"));
  const auto gateMargin = std::max(0.0, gateDrive - threshold);
  const auto drainDrop = loadCurrent * rdsOn;
  const auto conductionLoss = loadCurrent * drainDrop;
  const auto channelUtilization = clampValue((gateMargin / std::max(gateDrive, 0.1)) * 100.0, 0.0, 100.0);
  const auto efficiency = clampValue(
    (1.0 - conductionLoss / std::max(busVoltage * loadCurrent, 0.1)) * 100.0,
    0.0,
    100.0
  );

  return {
    busVoltage,
    gateDrive,
    threshold,
    loadCurrent,
    rdsOn,
    gateMargin,
    drainDrop,
    conductionLoss,
    channelUtilization,
    efficiency
  };
}

AmplifierParameters buildAmplifierParameters(const SemiconductorMicroelectronicsPreset& preset) {
  const auto sourceVoltage = getComponentValue(preset, "sourceVoltage");
  const auto inputAmplitude = getComponentValue(preset, "inputAmplitude");
  const auto transconductance = std::max(1.0, getComponentValue(preset, "transconductance"));
  const auto collectorResistance = std::max(0.1, getComponentValue(preset, "collectorResistance"));
  const auto quiescentCurrent = std::max(0.1, getComponentValue(preset, "quiescentCurrent"));
  const auto couplingCap = std::max(0.05, getComponentValue(preset, "couplingCap"));
  const auto gainMagnitude = transconductance * collectorResistance;
  const auto outputSwing = inputAmplitude * gainMagnitude;
  const auto collectorBias = clampValue(sourceVoltage - quiescentCurrent * collectorResistance, 0.0, sourceVoltage);
  const auto bandwidthKhz = clampValue(180.0 / (collectorResistance * couplingCap), 8.0, 240.0);
  const auto linearity = clampValue((collectorBias / std::max(sourceVoltage, 0.1)) * 100.0 - outputSwing * 4.0, 0.0, 100.0);

  (void)quiescentCurrent;
  (void)couplingCap;
  (void)bandwidthKhz;
  (void)linearity;

  return {sourceVoltage, inputAmplitude, gainMagnitude, collectorBias};
}

std::pair<double, double> signalBounds(
  const std::vector<SemiconductorWaveformSample>& samples,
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

SemiconductorMicroelectronicsParityPack parseSemiconductorMicroelectronicsParityPack(const std::string& serializedParityPack) {
  const auto root = json::parse(serializedParityPack);
  const auto parityPack = parseParityPackJson(root);
  validateSemiconductorMicroelectronicsParityPack(parityPack);
  return parityPack;
}

SemiconductorMicroelectronicsParityPack loadSemiconductorMicroelectronicsParityPack(const std::filesystem::path& parityPackPath) {
  std::ifstream parityPackFile(parityPackPath);
  if (!parityPackFile) {
    throw std::runtime_error("Unable to open semiconductor parity pack at " + parityPackPath.string());
  }

  std::ostringstream buffer;
  buffer << parityPackFile.rdbuf();
  return parseSemiconductorMicroelectronicsParityPack(buffer.str());
}

std::string serializeSemiconductorMicroelectronicsParityPack(const SemiconductorMicroelectronicsParityPack& parityPack) {
  validateSemiconductorMicroelectronicsParityPack(parityPack);
  return serializeParityPackJson(parityPack).dump(2) + '\n';
}

void saveSemiconductorMicroelectronicsParityPack(
  const SemiconductorMicroelectronicsParityPack& parityPack,
  const std::filesystem::path& parityPackPath
) {
  std::ofstream parityPackFile(parityPackPath);
  if (!parityPackFile) {
    throw std::runtime_error("Unable to write semiconductor parity pack to " + parityPackPath.string());
  }

  parityPackFile << serializeSemiconductorMicroelectronicsParityPack(parityPack);
}

IndexedSemiconductorMicroelectronicsParityPack indexSemiconductorMicroelectronicsParityPack(
  SemiconductorMicroelectronicsParityPack parityPack
) {
  validateSemiconductorMicroelectronicsParityPack(parityPack);

  IndexedSemiconductorMicroelectronicsParityPack indexedParityPack{std::move(parityPack), {}, {}};
  for (const auto& preset : indexedParityPack.parityPack.presets) {
    indexedParityPack.presetsById.emplace(preset.id, &preset);
  }

  for (const auto& fixture : indexedParityPack.parityPack.fixtures) {
    if (!indexedParityPack.presetsById.contains(fixture.presetId)) {
      throw std::invalid_argument("Parity fixture presetId " + fixture.presetId + " is missing from presets.");
    }

    const auto [_, inserted] = indexedParityPack.fixturesByPresetId.emplace(fixture.presetId, &fixture);
    if (!inserted) {
      throw std::invalid_argument("Semiconductor parity pack fixtures must be unique per presetId.");
    }
  }

  return indexedParityPack;
}

void validateSemiconductorMicroelectronicsParityPack(const SemiconductorMicroelectronicsParityPack& parityPack) {
  if (parityPack.formatVersion != "phase-15-semiconductor-microelectronics-v1") {
    throw std::invalid_argument(
      "Semiconductor parity pack formatVersion must be phase-15-semiconductor-microelectronics-v1."
    );
  }

  if (parityPack.domain != "semiconductor-microelectronics") {
    throw std::invalid_argument("Semiconductor parity pack domain must be semiconductor-microelectronics.");
  }

  if (parityPack.generatedAt.empty()) {
    throw std::invalid_argument("Semiconductor parity pack generatedAt must be present.");
  }

  if (parityPack.presets.empty()) {
    throw std::invalid_argument("Semiconductor parity pack must include at least one preset.");
  }

  if (parityPack.fixtures.empty()) {
    throw std::invalid_argument("Semiconductor parity pack must include at least one fixture.");
  }

  if (parityPack.presets.size() != parityPack.fixtures.size()) {
    throw std::invalid_argument("Semiconductor parity pack must include exactly one fixture per preset.");
  }

  std::map<std::string, bool> presetIds;
  for (const auto& preset : parityPack.presets) {
    if (preset.id.empty()) {
      throw std::invalid_argument("Semiconductor preset id must not be empty.");
    }

    const auto [_, inserted] = presetIds.emplace(preset.id, true);
    if (!inserted) {
      throw std::invalid_argument("Semiconductor parity pack preset ids must be unique.");
    }
  }

  std::map<std::string, bool> fixtureIds;
  for (const auto& fixture : parityPack.fixtures) {
    if (fixture.presetId.empty()) {
      throw std::invalid_argument("Semiconductor parity fixture presetId must not be empty.");
    }

    if (!presetIds.contains(fixture.presetId)) {
      throw std::invalid_argument("Parity fixture presetId " + fixture.presetId + " is missing from presets.");
    }

    const auto [_, inserted] = fixtureIds.emplace(fixture.presetId, true);
    if (!inserted) {
      throw std::invalid_argument("Semiconductor parity pack fixtures must be unique per presetId.");
    }

    if (fixture.waveformSampleCount <= 0) {
      throw std::invalid_argument("Each semiconductor parity fixture must include a positive waveformSampleCount.");
    }

    if (fixture.waveformDurationMs <= 0.0) {
      throw std::invalid_argument("Each semiconductor parity fixture must include a positive waveformDurationMs.");
    }

    if (fixture.expectedMetrics.empty()) {
      throw std::invalid_argument("Each semiconductor parity fixture must include expected metrics.");
    }

    if (fixture.waveformCheckpoints.empty()) {
      throw std::invalid_argument("Each semiconductor parity fixture must include waveform checkpoints.");
    }
  }
}

SceneGeometry buildSemiconductorMicroelectronicsSceneGeometry(
  const double width,
  const double height,
  const std::vector<SemiconductorScenePrimitive>& primitives
) {
  GeometryBuilder builder{width, height, {}};

  for (const auto& primitive : primitives) {
    if (primitive.kind == "label") {
      builder.addLabelStub(primitive.label, primitive.x, primitive.y, kLabelColor);
      continue;
    }

    const auto isProbe = primitive.kind == "probe";
    const auto blockWidth = isProbe ? 78.0 : 88.0;
    const auto blockHeight = isProbe ? 24.0 : 30.0;
    const auto fillColor = isProbe ? kProbeColor : kFillColor;
    builder.addFilledRect(primitive.x, primitive.y, blockWidth, blockHeight, fillColor);
    builder.addRectOutline(primitive.x, primitive.y, blockWidth, blockHeight, kStrokeColor);
    builder.addLabelStub(primitive.label, primitive.x + 6.0, primitive.y + 12.0, kLabelColor);
  }

  return builder.geometry;
}

SceneGeometry buildSemiconductorMicroelectronicsWaveformGeometry(
  const double width,
  const double height,
  const SemiconductorWaveformProfile& waveform,
  const std::vector<SemiconductorWaveformSample>& samples
) {
  GeometryBuilder builder{width, height, {}};
  if (samples.size() < 2 || waveform.signalOrder.empty()) {
    return builder.geometry;
  }

  const auto panelX = width * 0.54;
  const auto panelY = height * 0.08;
  const auto panelWidth = width * 0.40;
  const auto panelHeight = height * 0.80;
  builder.addFilledRect(panelX, panelY, panelWidth, panelHeight, RgbaColor{0.15686275F, 0.11764706F, 0.07058824F, 0.9F});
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

    builder.addLine(panelX + 8.0, laneMid, panelX + panelWidth - 8.0, laneMid, RgbaColor{0.32941177F, 0.26666668F, 0.17254902F, 1.0F});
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

std::vector<SemiconductorMetric> calculateMetrics(const SemiconductorMicroelectronicsPreset& preset) {
  if (preset.waveform.type == "diode-curve") {
    const auto diode = buildDiodeParameters(preset);
    return {
      buildMetric("Forward Current", diode.forwardCurrentMa, "mA"),
      buildMetric("Junction Power", diode.powerMw, "mW"),
      buildMetric("Dynamic Resistance", diode.dynamicResistance, "Ohm"),
      buildMetric("Conduction Ratio", diode.conductionRatio, "%"),
      buildMetric("Voltage Headroom", diode.voltageHeadroomMv, "mV")
    };
  }

  if (preset.waveform.type == "bjt-bias") {
    const auto bjt = buildBjtParameters(preset);
    return {
      buildMetric("Emitter Bias", bjt.emitterVoltage, "V"),
      buildMetric("Collector Current", bjt.collectorCurrentMa, "mA"),
      buildMetric("Collector Voltage", bjt.collectorVoltage, "V"),
      buildMetric("Stage Gain", bjt.stageGain, "V/V"),
      buildMetric("Headroom", bjt.headroom, "%")
    };
  }

  if (preset.waveform.type == "mosfet-switch") {
    const auto mosfet = buildMosfetParameters(preset);
    return {
      buildMetric("Gate Margin", mosfet.gateMargin, "V"),
      buildMetric("Drain Drop", mosfet.drainDrop, "V"),
      buildMetric("Conduction Loss", mosfet.conductionLoss, "W"),
      buildMetric("Channel Utilization", mosfet.channelUtilization, "%"),
      buildMetric("Efficiency", mosfet.efficiency, "%")
    };
  }

  const auto sourceVoltage = getComponentValue(preset, "sourceVoltage");
  const auto inputAmplitude = getComponentValue(preset, "inputAmplitude");
  const auto transconductance = std::max(1.0, getComponentValue(preset, "transconductance"));
  const auto collectorResistance = std::max(0.1, getComponentValue(preset, "collectorResistance"));
  const auto quiescentCurrent = std::max(0.1, getComponentValue(preset, "quiescentCurrent"));
  const auto couplingCap = std::max(0.05, getComponentValue(preset, "couplingCap"));
  const auto gainMagnitude = transconductance * collectorResistance;
  const auto outputSwing = inputAmplitude * gainMagnitude;
  const auto collectorBias = clampValue(sourceVoltage - quiescentCurrent * collectorResistance, 0.0, sourceVoltage);
  const auto bandwidthKhz = clampValue(180.0 / (collectorResistance * couplingCap), 8.0, 240.0);
  const auto linearity = clampValue((collectorBias / std::max(sourceVoltage, 0.1)) * 100.0 - outputSwing * 4.0, 0.0, 100.0);

  return {
    buildMetric("Gain Magnitude", gainMagnitude, "V/V"),
    buildMetric("Output Swing", outputSwing, "V"),
    buildMetric("Collector Bias", collectorBias, "V"),
    buildMetric("Bandwidth Proxy", bandwidthKhz, "kHz"),
    buildMetric("Linearity", linearity, "%")
  };
}

std::vector<SemiconductorWaveformSample> generateWaveformSamples(
  const SemiconductorMicroelectronicsPreset& preset,
  const double durationMs,
  const std::size_t sampleCount
) {
  const auto boundedSampleCount = std::max<std::size_t>(2U, sampleCount);

  std::vector<SemiconductorWaveformSample> samples;
  samples.reserve(boundedSampleCount);

  for (std::size_t index = 0; index < boundedSampleCount; ++index) {
    const auto phase = boundedSampleCount == 1U ? 1.0 : static_cast<double>(index) / static_cast<double>(boundedSampleCount - 1U);
    const auto timeMs = roundValue(durationMs * phase);

    if (preset.waveform.type == "diode-curve") {
      const auto diode = buildDiodeParameters(preset);
      const auto voltage = roundValue(diode.sourceVoltage * phase);
      const auto current = roundValue(clampValue((voltage - diode.junctionDrop) / diode.seriesResistance, 0.0, 80.0));
      const auto power = roundValue(voltage * current);
      const auto conduction = roundValue(
        clampValue((current / std::max(diode.forwardCurrentMa, 0.1)) * 100.0, 0.0, 100.0)
      );
      samples.push_back({timeMs, {{"voltage", voltage}, {"current", current}, {"power", power}, {"conduction", conduction}}});
      continue;
    }

    if (preset.waveform.type == "bjt-bias") {
      const auto bjt = buildBjtParameters(preset);
      const auto base = roundValue(bjt.baseBias * (0.78 + 0.22 * std::sin(std::numbers::pi * phase)));
      const auto emitter = roundValue(clampValue(base - 0.68, 0.0, bjt.sourceVoltage));
      const auto collectorCurrent = roundValue(
        clampValue((emitter / std::max(bjt.emitterResistance, 0.1)) * (0.94 + phase * 0.06), 0.0, 30.0)
      );
      const auto collector = roundValue(
        clampValue(bjt.sourceVoltage - collectorCurrent * bjt.collectorResistance, 0.0, bjt.sourceVoltage)
      );
      samples.push_back({
        timeMs,
        {{"base", base}, {"emitter", emitter}, {"collector", collector}, {"collectorCurrent", collectorCurrent}}
      });
      continue;
    }

    if (preset.waveform.type == "mosfet-switch") {
      const auto mosfet = buildMosfetParameters(preset);
      const auto gate = roundValue(mosfet.gateDrive * std::min(1.0, phase * 1.25));
      const auto margin = roundValue(std::max(0.0, gate - mosfet.threshold));
      const auto drainCurrent = roundValue(
        clampValue(
          mosfet.loadCurrent * (1.0 - std::exp(-(margin + phase) / 2.2)),
          0.0,
          mosfet.loadCurrent
        )
      );
      const auto loss = roundValue(drainCurrent * drainCurrent * mosfet.rdsOn);
      samples.push_back({timeMs, {{"gate", gate}, {"drainCurrent", drainCurrent}, {"loss", loss}, {"margin", margin}}});
      continue;
    }

    const auto amplifier = buildAmplifierParameters(preset);
    const auto input = roundValue(amplifier.inputAmplitude * std::sin(phase * std::numbers::pi * 2.0));
    const auto unclampedOutput = input * amplifier.gainMagnitude;
    const auto output = roundValue(
      clampValue(unclampedOutput, -amplifier.sourceVoltage * 0.45, amplifier.sourceVoltage * 0.45)
    );
    const auto collector = roundValue(
      clampValue(amplifier.collectorBias - output, 0.0, amplifier.sourceVoltage)
    );
    const auto gain = roundValue(amplifier.gainMagnitude);
    samples.push_back({timeMs, {{"input", input}, {"output", output}, {"collector", collector}, {"gain", gain}}});
  }

  return samples;
}

SemiconductorMicroelectronicsPreset buildWorkingCircuit(
  const SemiconductorMicroelectronicsPreset& preset,
  const std::map<std::string, double>& componentValues
) {
  SemiconductorMicroelectronicsPreset workingCircuit = preset;

  for (auto& component : workingCircuit.components) {
    const auto iterator = componentValues.find(component.id);
    if (iterator == componentValues.end()) {
      continue;
    }

    component.value = iterator->second;
  }

  std::map<std::string, const SemiconductorComponentSpec*> componentMap;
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

    primitive.label = formatComponentValue(*iterator->second);
  }

  return workingCircuit;
}

}  // namespace visual_electronics_vulkan