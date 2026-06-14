#include "visual_electronics_vulkan/optoelectronics_photonics_parity.hpp"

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

struct LedParameters {
  double sourceVoltage;
  double driveCurrent;
  double luminousEfficiency;
  double junctionDrop;
  double opticalPowerMw;
  double electricalPowerMw;
  double wallPlugEfficiency;
  double thermalLoadMw;
  double headroom;
};

struct PhotodiodeParameters {
  double reverseBias;
  double opticalPowerMw;
  double responsivity;
  double transimpedance;
  double darkCurrent;
  double photoCurrentMa;
  double outputVoltage;
  double noiseMargin;
  double sensingGain;
};

struct LaserDriverParameters {
  double supplyVoltage;
  double biasCurrent;
  double thresholdCurrent;
  double slopeEfficiency;
  double modulationDepth;
  double marginCurrent;
  double opticalOutputMw;
  double driverStress;
  double modulationSwingMa;
  double complianceHeadroom;
};

struct OpticalLinkParameters {
  double launchPowerMw;
  double fiberLengthKm;
  double attenuationDbPerKm;
  double receiverSensitivity;
  double extinctionRatio;
  double pathLossDb;
  double receivedPowerMw;
  double linkMarginDb;
  double eyeOpening;
  double deliveryRatio;
};

constexpr RgbaColor kStrokeColor{0.11764706F, 0.3372549F, 0.38431373F, 1.0F};
constexpr RgbaColor kFillColor{0.47058824F, 0.90588236F, 0.9490196F, 1.0F};
constexpr RgbaColor kAccentColor{1.0F, 0.70980394F, 0.36862746F, 1.0F};
constexpr RgbaColor kLabelColor{0.08627451F, 0.22745098F, 0.27058825F, 1.0F};
constexpr std::array<RgbaColor, 4> kWaveformSignalColors{{
  RgbaColor{1.0F, 0.70980394F, 0.36862746F, 1.0F},
  RgbaColor{0.47058824F, 0.90588236F, 0.9490196F, 1.0F},
  RgbaColor{0.6117647F, 0.89411765F, 0.6784314F, 1.0F},
  RgbaColor{0.98039216F, 0.52156866F, 0.3529412F, 1.0F},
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

OptoelectronicsComponentSpec parseComponent(const json& component) {
  return {
    requireString(requireField(component, "id"), "component.id"),
    requireString(requireField(component, "label"), "component.label"),
    requireString(requireField(component, "kind"), "component.kind"),
    requireNumber<double>(requireField(component, "value"), "component.value"),
    requireString(requireField(component, "unit"), "component.unit")
  };
}

OptoelectronicsScenePrimitive parsePrimitive(const json& primitive) {
  OptoelectronicsScenePrimitive parsedPrimitive{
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

OptoelectronicsWaveformProfile parseWaveform(const json& waveform) {
  return {
    requireString(requireField(waveform, "type"), "waveform.type"),
    parseStringArray(requireField(waveform, "signalOrder"), "waveform.signalOrder"),
    requireNumber<double>(requireField(waveform, "sampleRateHz"), "waveform.sampleRateHz")
  };
}

OptoelectronicsPhotonicsPreset parsePreset(const json& preset) {
  OptoelectronicsPhotonicsPreset parsedPreset{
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

OptoelectronicsMetricFixture parseMetricFixture(const json& metric) {
  return {
    requireString(requireField(metric, "label"), "metric.label"),
    requireNumber<double>(requireField(metric, "value"), "metric.value"),
    requireString(requireField(metric, "unit"), "metric.unit")
  };
}

OptoelectronicsWaveformCheckpoint parseWaveformCheckpoint(const json& checkpoint) {
  OptoelectronicsWaveformCheckpoint parsedCheckpoint{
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

OptoelectronicsParityFixture parseFixture(const json& fixture) {
  OptoelectronicsParityFixture parsedFixture{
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

OptoelectronicsPhotonicsParityPack parseParityPackJson(const json& root) {
  OptoelectronicsPhotonicsParityPack parityPack{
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

json serializeMetric(const OptoelectronicsMetricFixture& metric) {
  return json{{"label", metric.label}, {"value", metric.value}, {"unit", metric.unit}};
}

json serializeWaveformCheckpoint(const OptoelectronicsWaveformCheckpoint& checkpoint) {
  return json{{"sampleIndex", checkpoint.sampleIndex}, {"expectedSignals", checkpoint.expectedSignals}};
}

json serializeFixture(const OptoelectronicsParityFixture& fixture) {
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

json serializeComponent(const OptoelectronicsComponentSpec& component) {
  return json{
    {"id", component.id},
    {"label", component.label},
    {"kind", component.kind},
    {"value", component.value},
    {"unit", component.unit}
  };
}

json serializePrimitive(const OptoelectronicsScenePrimitive& primitive) {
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

json serializeWaveform(const OptoelectronicsWaveformProfile& waveform) {
  return json{{"type", waveform.type}, {"signalOrder", waveform.signalOrder}, {"sampleRateHz", waveform.sampleRateHz}};
}

json serializePreset(const OptoelectronicsPhotonicsPreset& preset) {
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

json serializeParityPackJson(const OptoelectronicsPhotonicsParityPack& parityPack) {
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

double getComponentValue(const OptoelectronicsPhotonicsPreset& preset, const std::string& componentId) {
  const auto iterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [&componentId](const OptoelectronicsComponentSpec& component) { return component.id == componentId; }
  );

  return iterator == preset.components.end() ? 0.0 : iterator->value;
}

OptoelectronicsMetric buildMetric(const std::string& label, const double value, const std::string& unit) {
  return {label, roundValue(value), unit};
}

std::string formatComponentValue(const OptoelectronicsComponentSpec& component) {
  std::ostringstream stream;
  const auto decimals = std::abs(component.value) >= 10.0 ? 1 : 2;
  stream << component.label << ' ' << std::fixed << std::setprecision(decimals) << component.value;
  if (component.unit != "ratio") {
    stream << ' ' << component.unit;
  }
  return stream.str();
}

LedParameters buildLedParameters(const OptoelectronicsPhotonicsPreset& preset) {
  const auto sourceVoltage = getComponentValue(preset, "sourceVoltage");
  const auto driveCurrent = std::max(0.0, getComponentValue(preset, "driveCurrent"));
  const auto luminousEfficiency = clampValue(getComponentValue(preset, "luminousEfficiency"), 5.0, 95.0);
  const auto junctionDrop = getComponentValue(preset, "junctionDrop");
  const auto opticalPowerMw = driveCurrent * luminousEfficiency * 0.12;
  const auto electricalPowerMw = sourceVoltage * driveCurrent;
  const auto wallPlugEfficiency = clampValue((opticalPowerMw / std::max(electricalPowerMw, 0.1)) * 100.0, 0.0, 100.0);
  const auto thermalLoadMw = std::max(0.0, electricalPowerMw - opticalPowerMw);
  const auto headroom = std::max(0.0, sourceVoltage - junctionDrop);

  return {
    sourceVoltage,
    driveCurrent,
    luminousEfficiency,
    junctionDrop,
    opticalPowerMw,
    electricalPowerMw,
    wallPlugEfficiency,
    thermalLoadMw,
    headroom
  };
}

PhotodiodeParameters buildPhotodiodeParameters(const OptoelectronicsPhotonicsPreset& preset) {
  const auto reverseBias = getComponentValue(preset, "reverseBias");
  const auto opticalPowerMw = std::max(0.0, getComponentValue(preset, "opticalPowerMw"));
  const auto responsivity = std::max(0.1, getComponentValue(preset, "responsivity"));
  const auto transimpedance = std::max(0.1, getComponentValue(preset, "transimpedance"));
  const auto darkCurrent = std::max(0.0, getComponentValue(preset, "darkCurrent"));
  const auto photoCurrentMa = opticalPowerMw * responsivity + darkCurrent;
  const auto outputVoltage = photoCurrentMa * transimpedance;
  const auto noiseMargin = clampValue(reverseBias * 14.0 - darkCurrent * 120.0 - outputVoltage * 2.5, 0.0, 100.0);
  const auto sensingGain = responsivity * transimpedance;

  return {
    reverseBias,
    opticalPowerMw,
    responsivity,
    transimpedance,
    darkCurrent,
    photoCurrentMa,
    outputVoltage,
    noiseMargin,
    sensingGain
  };
}

LaserDriverParameters buildLaserDriverParameters(const OptoelectronicsPhotonicsPreset& preset) {
  const auto supplyVoltage = getComponentValue(preset, "supplyVoltage");
  const auto biasCurrent = std::max(0.0, getComponentValue(preset, "biasCurrent"));
  const auto thresholdCurrent = std::max(0.1, getComponentValue(preset, "thresholdCurrent"));
  const auto slopeEfficiency = std::max(0.1, getComponentValue(preset, "slopeEfficiency"));
  const auto modulationDepth = clampValue(getComponentValue(preset, "modulationDepth"), 5.0, 95.0);
  const auto marginCurrent = std::max(0.0, biasCurrent - thresholdCurrent);
  const auto opticalOutputMw = marginCurrent * slopeEfficiency;
  const auto driverStress = clampValue((biasCurrent / std::max(thresholdCurrent, 0.1)) * 100.0, 0.0, 220.0);
  const auto modulationSwingMa = biasCurrent * (modulationDepth / 100.0) * 0.5;
  const auto complianceHeadroom = clampValue(supplyVoltage - 1.8 - biasCurrent * 0.06, 0.0, supplyVoltage);

  return {
    supplyVoltage,
    biasCurrent,
    thresholdCurrent,
    slopeEfficiency,
    modulationDepth,
    marginCurrent,
    opticalOutputMw,
    driverStress,
    modulationSwingMa,
    complianceHeadroom
  };
}

OpticalLinkParameters buildOpticalLinkParameters(const OptoelectronicsPhotonicsPreset& preset) {
  const auto launchPowerMw = std::max(0.1, getComponentValue(preset, "launchPowerMw"));
  const auto fiberLengthKm = std::max(0.1, getComponentValue(preset, "fiberLengthKm"));
  const auto attenuationDbPerKm = std::max(0.01, getComponentValue(preset, "attenuationDbPerKm"));
  const auto receiverSensitivity = std::max(0.01, getComponentValue(preset, "receiverSensitivity"));
  const auto extinctionRatio = std::max(1.0, getComponentValue(preset, "extinctionRatio"));
  const auto pathLossDb = fiberLengthKm * attenuationDbPerKm;
  const auto receivedPowerMw = launchPowerMw / std::pow(10.0, pathLossDb / 10.0);
  const auto linkMarginDb = 10.0 * std::log10(std::max(receivedPowerMw / receiverSensitivity, 0.01));
  const auto eyeOpening = clampValue(extinctionRatio * 9.0 - pathLossDb * 1.8, 0.0, 100.0);
  const auto deliveryRatio = clampValue((receivedPowerMw / launchPowerMw) * 100.0, 0.0, 100.0);

  return {
    launchPowerMw,
    fiberLengthKm,
    attenuationDbPerKm,
    receiverSensitivity,
    extinctionRatio,
    pathLossDb,
    receivedPowerMw,
    linkMarginDb,
    eyeOpening,
    deliveryRatio
  };
}

std::pair<double, double> signalBounds(
  const std::vector<OptoelectronicsWaveformSample>& samples,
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

OptoelectronicsPhotonicsParityPack parseOptoelectronicsPhotonicsParityPack(const std::string& serializedParityPack) {
  const auto root = json::parse(serializedParityPack);
  const auto parityPack = parseParityPackJson(root);
  validateOptoelectronicsPhotonicsParityPack(parityPack);
  return parityPack;
}

OptoelectronicsPhotonicsParityPack loadOptoelectronicsPhotonicsParityPack(const std::filesystem::path& parityPackPath) {
  std::ifstream parityPackFile(parityPackPath);
  if (!parityPackFile) {
    throw std::runtime_error("Unable to open optoelectronics parity pack at " + parityPackPath.string());
  }

  std::ostringstream buffer;
  buffer << parityPackFile.rdbuf();
  return parseOptoelectronicsPhotonicsParityPack(buffer.str());
}

std::string serializeOptoelectronicsPhotonicsParityPack(const OptoelectronicsPhotonicsParityPack& parityPack) {
  validateOptoelectronicsPhotonicsParityPack(parityPack);
  return serializeParityPackJson(parityPack).dump(2) + '\n';
}

void saveOptoelectronicsPhotonicsParityPack(
  const OptoelectronicsPhotonicsParityPack& parityPack,
  const std::filesystem::path& parityPackPath
) {
  std::ofstream parityPackFile(parityPackPath);
  if (!parityPackFile) {
    throw std::runtime_error("Unable to write optoelectronics parity pack to " + parityPackPath.string());
  }

  parityPackFile << serializeOptoelectronicsPhotonicsParityPack(parityPack);
}

IndexedOptoelectronicsPhotonicsParityPack indexOptoelectronicsPhotonicsParityPack(
  OptoelectronicsPhotonicsParityPack parityPack
) {
  validateOptoelectronicsPhotonicsParityPack(parityPack);

  IndexedOptoelectronicsPhotonicsParityPack indexedParityPack{std::move(parityPack), {}, {}};
  for (const auto& preset : indexedParityPack.parityPack.presets) {
    indexedParityPack.presetsById.emplace(preset.id, &preset);
  }

  for (const auto& fixture : indexedParityPack.parityPack.fixtures) {
    if (!indexedParityPack.presetsById.contains(fixture.presetId)) {
      throw std::invalid_argument("Parity fixture presetId " + fixture.presetId + " is missing from presets.");
    }

    const auto [_, inserted] = indexedParityPack.fixturesByPresetId.emplace(fixture.presetId, &fixture);
    if (!inserted) {
      throw std::invalid_argument("Optoelectronics parity pack fixtures must be unique per presetId.");
    }
  }

  return indexedParityPack;
}

void validateOptoelectronicsPhotonicsParityPack(const OptoelectronicsPhotonicsParityPack& parityPack) {
  if (parityPack.formatVersion != "phase-17-optoelectronics-photonics-v1") {
    throw std::invalid_argument(
      "Optoelectronics parity pack formatVersion must be phase-17-optoelectronics-photonics-v1."
    );
  }

  if (parityPack.domain != "optoelectronics-photonics") {
    throw std::invalid_argument("Optoelectronics parity pack domain must be optoelectronics-photonics.");
  }

  if (parityPack.generatedAt.empty()) {
    throw std::invalid_argument("Optoelectronics parity pack generatedAt must be present.");
  }

  if (parityPack.presets.empty()) {
    throw std::invalid_argument("Optoelectronics parity pack must include at least one preset.");
  }

  if (parityPack.fixtures.empty()) {
    throw std::invalid_argument("Optoelectronics parity pack must include at least one fixture.");
  }

  if (parityPack.presets.size() != parityPack.fixtures.size()) {
    throw std::invalid_argument("Optoelectronics parity pack must include exactly one fixture per preset.");
  }

  std::map<std::string, bool> presetIds;
  for (const auto& preset : parityPack.presets) {
    if (preset.id.empty()) {
      throw std::invalid_argument("Optoelectronics preset id must not be empty.");
    }

    const auto [_, inserted] = presetIds.emplace(preset.id, true);
    if (!inserted) {
      throw std::invalid_argument("Optoelectronics parity pack preset ids must be unique.");
    }
  }

  std::map<std::string, bool> fixtureIds;
  for (const auto& fixture : parityPack.fixtures) {
    if (fixture.presetId.empty()) {
      throw std::invalid_argument("Optoelectronics parity fixture presetId must not be empty.");
    }

    if (!presetIds.contains(fixture.presetId)) {
      throw std::invalid_argument("Parity fixture presetId " + fixture.presetId + " is missing from presets.");
    }

    const auto [_, inserted] = fixtureIds.emplace(fixture.presetId, true);
    if (!inserted) {
      throw std::invalid_argument("Optoelectronics parity pack fixtures must be unique per presetId.");
    }

    if (fixture.waveformSampleCount <= 0) {
      throw std::invalid_argument("Each optoelectronics parity fixture must include a positive waveformSampleCount.");
    }

    if (fixture.waveformDurationMs <= 0.0) {
      throw std::invalid_argument("Each optoelectronics parity fixture must include a positive waveformDurationMs.");
    }

    if (fixture.expectedMetrics.empty()) {
      throw std::invalid_argument("Each optoelectronics parity fixture must include expected metrics.");
    }

    if (fixture.waveformCheckpoints.empty()) {
      throw std::invalid_argument("Each optoelectronics parity fixture must include waveform checkpoints.");
    }
  }
}

SceneGeometry buildOptoelectronicsPhotonicsSceneGeometry(
  const double width,
  const double height,
  const std::vector<OptoelectronicsScenePrimitive>& primitives
) {
  GeometryBuilder builder{width, height, {}};

  for (const auto& primitive : primitives) {
    if (primitive.kind == "label") {
      builder.addLabelStub(primitive.label, primitive.x, primitive.y, kLabelColor);
      continue;
    }

    const auto isProbe = primitive.kind == "probe";
    const auto isLink = primitive.kind == "link";
    const auto blockWidth = isProbe ? 78.0 : 88.0;
    const auto blockHeight = isLink ? 24.0 : 30.0;
    const auto fillColor = isProbe ? kAccentColor : kFillColor;
    builder.addFilledRect(primitive.x, primitive.y, blockWidth, blockHeight, fillColor);
    builder.addRectOutline(primitive.x, primitive.y, blockWidth, blockHeight, kStrokeColor);
    builder.addLabelStub(primitive.label, primitive.x + 6.0, primitive.y + 12.0, kLabelColor);
  }

  return builder.geometry;
}

SceneGeometry buildOptoelectronicsPhotonicsWaveformGeometry(
  const double width,
  const double height,
  const OptoelectronicsWaveformProfile& waveform,
  const std::vector<OptoelectronicsWaveformSample>& samples
) {
  GeometryBuilder builder{width, height, {}};
  if (samples.size() < 2 || waveform.signalOrder.empty()) {
    return builder.geometry;
  }

  const auto panelX = width * 0.54;
  const auto panelY = height * 0.08;
  const auto panelWidth = width * 0.40;
  const auto panelHeight = height * 0.80;
  builder.addFilledRect(panelX, panelY, panelWidth, panelHeight, RgbaColor{0.047058824F, 0.13725491F, 0.15686275F, 0.9F});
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

    builder.addLine(panelX + 8.0, laneMid, panelX + panelWidth - 8.0, laneMid, RgbaColor{0.12941177F, 0.2784314F, 0.30588236F, 1.0F});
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

std::vector<OptoelectronicsMetric> calculateMetrics(const OptoelectronicsPhotonicsPreset& preset) {
  if (preset.waveform.type == "led-output") {
    const auto led = buildLedParameters(preset);
    return {
      buildMetric("Optical Output", led.opticalPowerMw, "mW"),
      buildMetric("Electrical Power", led.electricalPowerMw, "mW"),
      buildMetric("Wall-Plug Efficiency", led.wallPlugEfficiency, "%"),
      buildMetric("Thermal Load", led.thermalLoadMw, "mW"),
      buildMetric("Headroom", led.headroom, "V")
    };
  }

  if (preset.waveform.type == "photodiode-sense") {
    const auto photodiode = buildPhotodiodeParameters(preset);
    return {
      buildMetric("Photo Current", photodiode.photoCurrentMa, "mA"),
      buildMetric("Output Voltage", photodiode.outputVoltage, "V"),
      buildMetric("Noise Margin", photodiode.noiseMargin, "%"),
      buildMetric("Sensing Gain", photodiode.sensingGain, "V/W"),
      buildMetric("Dark Current", photodiode.darkCurrent, "mA")
    };
  }

  if (preset.waveform.type == "laser-driver") {
    const auto laser = buildLaserDriverParameters(preset);
    return {
      buildMetric("Margin Current", laser.marginCurrent, "mA"),
      buildMetric("Optical Output", laser.opticalOutputMw, "mW"),
      buildMetric("Driver Stress", laser.driverStress, "%"),
      buildMetric("Modulation Swing", laser.modulationSwingMa, "mA"),
      buildMetric("Compliance Headroom", laser.complianceHeadroom, "V")
    };
  }

  const auto link = buildOpticalLinkParameters(preset);
  return {
    buildMetric("Path Loss", link.pathLossDb, "dB"),
    buildMetric("Received Power", link.receivedPowerMw, "mW"),
    buildMetric("Link Margin", link.linkMarginDb, "dB"),
    buildMetric("Eye Opening", link.eyeOpening, "%"),
    buildMetric("Delivery Ratio", link.deliveryRatio, "%")
  };
}

std::vector<OptoelectronicsWaveformSample> generateWaveformSamples(
  const OptoelectronicsPhotonicsPreset& preset,
  const double durationMs,
  const std::size_t sampleCount
) {
  const auto boundedSampleCount = std::max<std::size_t>(2U, sampleCount);

  std::vector<OptoelectronicsWaveformSample> samples;
  samples.reserve(boundedSampleCount);

  for (std::size_t index = 0; index < boundedSampleCount; ++index) {
    const auto phase = boundedSampleCount == 1U ? 1.0 : static_cast<double>(index) / static_cast<double>(boundedSampleCount - 1U);
    const auto timeMs = roundValue(durationMs * phase);

    if (preset.waveform.type == "led-output") {
      const auto led = buildLedParameters(preset);
      const auto current = roundValue(led.driveCurrent * (0.72 + 0.28 * phase));
      const auto opticalPower = roundValue(current * led.luminousEfficiency * 0.12);
      const auto thermalLoad = roundValue(std::max(0.0, led.sourceVoltage * current - opticalPower));
      const auto efficiency = roundValue(
        clampValue((opticalPower / std::max(led.sourceVoltage * current, 0.1)) * 100.0, 0.0, 100.0)
      );
      samples.push_back({timeMs, {{"current", current}, {"opticalPower", opticalPower}, {"thermalLoad", thermalLoad}, {"efficiency", efficiency}}});
      continue;
    }

    if (preset.waveform.type == "photodiode-sense") {
      const auto photodiode = buildPhotodiodeParameters(preset);
      const auto opticalPower = roundValue(photodiode.opticalPowerMw * (0.58 + 0.42 * std::sin(std::numbers::pi * phase)));
      const auto photoCurrent = roundValue(opticalPower * photodiode.responsivity + photodiode.darkCurrent);
      const auto outputVoltage = roundValue(photoCurrent * photodiode.transimpedance);
      const auto noiseMargin = roundValue(
        clampValue(photodiode.reverseBias * 14.0 - photodiode.darkCurrent * 120.0 - outputVoltage * 2.5, 0.0, 100.0)
      );
      samples.push_back({timeMs, {{"opticalPower", opticalPower}, {"photoCurrent", photoCurrent}, {"outputVoltage", outputVoltage}, {"noiseMargin", noiseMargin}}});
      continue;
    }

    if (preset.waveform.type == "laser-driver") {
      const auto laser = buildLaserDriverParameters(preset);
      const auto biasCurrent = roundValue(laser.biasCurrent * (0.84 + 0.16 * std::sin(std::numbers::pi * phase)));
      const auto opticalOutput = roundValue(std::max(0.0, biasCurrent - laser.thresholdCurrent) * laser.slopeEfficiency);
      const auto modulationSwing = roundValue(biasCurrent * (laser.modulationDepth / 100.0) * 0.5);
      const auto compliance = roundValue(clampValue(laser.supplyVoltage - 1.8 - biasCurrent * 0.06, 0.0, laser.supplyVoltage));
      samples.push_back({timeMs, {{"biasCurrent", biasCurrent}, {"opticalOutput", opticalOutput}, {"modulationSwing", modulationSwing}, {"compliance", compliance}}});
      continue;
    }

    const auto link = buildOpticalLinkParameters(preset);
    const auto launchPower = roundValue(link.launchPowerMw * (0.88 + 0.12 * std::cos(std::numbers::pi * phase)));
    const auto receivedPower = roundValue(launchPower / std::pow(10.0, link.pathLossDb / 10.0));
    const auto linkMargin = roundValue(10.0 * std::log10(std::max(receivedPower / link.receiverSensitivity, 0.01)));
    const auto eyeOpening = roundValue(clampValue(link.extinctionRatio * 9.0 - link.pathLossDb * 1.8 - phase * 4.0, 0.0, 100.0));
    samples.push_back({timeMs, {{"launchPower", launchPower}, {"receivedPower", receivedPower}, {"linkMargin", linkMargin}, {"eyeOpening", eyeOpening}}});
  }

  return samples;
}

OptoelectronicsPhotonicsPreset buildWorkingCircuit(
  const OptoelectronicsPhotonicsPreset& preset,
  const std::map<std::string, double>& componentValues
) {
  OptoelectronicsPhotonicsPreset workingCircuit = preset;

  for (auto& component : workingCircuit.components) {
    const auto iterator = componentValues.find(component.id);
    if (iterator == componentValues.end()) {
      continue;
    }

    component.value = iterator->second;
  }

  std::map<std::string, const OptoelectronicsComponentSpec*> componentMap;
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
