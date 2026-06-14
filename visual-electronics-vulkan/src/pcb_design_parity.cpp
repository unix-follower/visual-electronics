#include "visual_electronics_vulkan/pcb_design_parity.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <numbers>
#include <sstream>
#include <stdexcept>
#include <string_view>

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

constexpr RgbaColor kStrokeColor{0.22352941F, 0.35686275F, 0.23529412F, 1.0F};
constexpr RgbaColor kFillColor{0.70980394F, 0.85490197F, 0.5254902F, 1.0F};
constexpr RgbaColor kAccentColor{0.98039216F, 0.70980394F, 0.22745098F, 1.0F};
constexpr RgbaColor kLabelColor{0.13725491F, 0.23921569F, 0.14117648F, 1.0F};
constexpr std::array<RgbaColor, 4> kWaveformSignalColors{{
  RgbaColor{0.98039216F, 0.70980394F, 0.22745098F, 1.0F},
  RgbaColor{0.3019608F, 0.64705884F, 0.9411765F, 1.0F},
  RgbaColor{0.87058824F, 0.37254903F, 0.32156864F, 1.0F},
  RgbaColor{0.40784314F, 0.75686276F, 0.41960785F, 1.0F},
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

PcbDesignComponentSpec parseComponent(const json& component) {
  return {
    requireString(requireField(component, "id"), "component.id"),
    requireString(requireField(component, "label"), "component.label"),
    requireString(requireField(component, "kind"), "component.kind"),
    requireNumber<double>(requireField(component, "value"), "component.value"),
    requireString(requireField(component, "unit"), "component.unit")
  };
}

PcbDesignScenePrimitive parsePrimitive(const json& primitive) {
  PcbDesignScenePrimitive parsedPrimitive{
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

PcbDesignWaveformProfile parseWaveform(const json& waveform) {
  return {
    requireString(requireField(waveform, "type"), "waveform.type"),
    parseStringArray(requireField(waveform, "signalOrder"), "waveform.signalOrder"),
    requireNumber<double>(requireField(waveform, "sampleRateHz"), "waveform.sampleRateHz")
  };
}

PcbDesignPreset parsePreset(const json& preset) {
  PcbDesignPreset parsedPreset{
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

PcbDesignMetricFixture parseMetricFixture(const json& metric) {
  return {
    requireString(requireField(metric, "label"), "metric.label"),
    requireNumber<double>(requireField(metric, "value"), "metric.value"),
    requireString(requireField(metric, "unit"), "metric.unit")
  };
}

PcbDesignWaveformCheckpoint parseWaveformCheckpoint(const json& checkpoint) {
  PcbDesignWaveformCheckpoint parsedCheckpoint{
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

PcbDesignParityFixture parseFixture(const json& fixture) {
  PcbDesignParityFixture parsedFixture{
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

PcbDesignParityPack parseParityPackJson(const json& root) {
  PcbDesignParityPack parityPack{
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

json serializeMetric(const PcbDesignMetricFixture& metric) {
  return json{{"label", metric.label}, {"value", metric.value}, {"unit", metric.unit}};
}

json serializeWaveformCheckpoint(const PcbDesignWaveformCheckpoint& checkpoint) {
  return json{{"sampleIndex", checkpoint.sampleIndex}, {"expectedSignals", checkpoint.expectedSignals}};
}

json serializeFixture(const PcbDesignParityFixture& fixture) {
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

json serializeComponent(const PcbDesignComponentSpec& component) {
  return json{
    {"id", component.id},
    {"label", component.label},
    {"kind", component.kind},
    {"value", component.value},
    {"unit", component.unit}
  };
}

json serializePrimitive(const PcbDesignScenePrimitive& primitive) {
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

json serializeWaveform(const PcbDesignWaveformProfile& waveform) {
  return json{{"type", waveform.type}, {"signalOrder", waveform.signalOrder}, {"sampleRateHz", waveform.sampleRateHz}};
}

json serializePreset(const PcbDesignPreset& preset) {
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

json serializeParityPackJson(const PcbDesignParityPack& parityPack) {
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

double getComponentValue(const PcbDesignPreset& preset, const std::string& componentId) {
  const auto iterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [&componentId](const PcbDesignComponentSpec& component) { return component.id == componentId; }
  );

  return iterator == preset.components.end() ? 0.0 : iterator->value;
}

PcbDesignMetric buildMetric(const std::string& label, const double value, const std::string& unit) {
  return {label, roundValue(value), unit};
}

std::string formatComponentValue(const PcbDesignComponentSpec& component) {
  std::ostringstream stream;
  const auto decimals = std::abs(component.value) >= 10.0 ? 1 : 2;
  stream << component.label << ' ' << std::fixed << std::setprecision(decimals) << component.value;
  if (component.unit != "ratio") {
    stream << ' ' << component.unit;
  }
  return stream.str();
}

std::pair<double, double> signalBounds(
  const std::vector<PcbDesignWaveformSample>& samples,
  const std::string& signalId
) {
  double minValue = 0.0;
  double maxValue = 0.0;
  bool hasValue = false;
  for (const auto& sample : samples) {
    const auto iterator = sample.signals.find(signalId);
    if (iterator == sample.signals.end()) {
      continue;
    }

    if (!hasValue) {
      minValue = iterator->second;
      maxValue = iterator->second;
      hasValue = true;
      continue;
    }

    minValue = std::min(minValue, iterator->second);
    maxValue = std::max(maxValue, iterator->second);
  }

  if (!hasValue || std::abs(maxValue - minValue) < 1e-9) {
    return {minValue - 1.0, maxValue + 1.0};
  }

  return {minValue, maxValue};
}

double mapValue(const double value, const double minValue, const double maxValue, const double lowY, const double highY) {
  if (std::abs(maxValue - minValue) < 1e-9) {
    return (lowY + highY) * 0.5;
  }

  const auto normalized = (value - minValue) / (maxValue - minValue);
  return lowY + (highY - lowY) * normalized;
}

struct DifferentialPairParameters {
  double traceWidth;
  double pairSpacing;
  double dielectricHeight;
  double routeLength;
  double targetImpedance;
  double impedance;
  double skewBudget;
  double margin;
  double coupling;
};

struct DecouplingParameters {
  double decouplingCapacitance;
  double viaCount;
  double loadCurrent;
  double pathLength;
  double loopInductance;
  double rippleSuppression;
  double returnIntegrity;
  double droopMargin;
};

struct ThermalParameters {
  double copperWeight;
  double viaCount;
  double powerDissipation;
  double ambientTemperature;
  double thermalResistance;
  double junctionRise;
  double hotspotTemperature;
  double spreadingEfficiency;
};

struct EmiGuardParameters {
  double clearance;
  double guardTraceWidth;
  double aggressorLength;
  double returnPathQuality;
  double crosstalk;
  double shieldingScore;
  double emissionsMargin;
  double returnContinuity;
};

DifferentialPairParameters buildDifferentialPairParameters(const PcbDesignPreset& preset) {
  const auto traceWidth = std::max(0.05, getComponentValue(preset, "traceWidth"));
  const auto pairSpacing = std::max(0.05, getComponentValue(preset, "pairSpacing"));
  const auto dielectricHeight = std::max(0.05, getComponentValue(preset, "dielectricHeight"));
  const auto routeLength = std::max(1.0, getComponentValue(preset, "routeLength"));
  const auto targetImpedance = std::max(40.0, getComponentValue(preset, "targetImpedance"));
  const auto impedance = 55.0 + dielectricHeight * 8.0 - traceWidth * 12.0 + pairSpacing * 4.0;
  const auto skewBudget = clampValue(routeLength * 0.85 - pairSpacing * 1.8, 2.0, 80.0);
  const auto margin = clampValue(100.0 - std::abs(impedance - targetImpedance) * 5.0, 0.0, 100.0);
  const auto coupling = clampValue(42.0 - pairSpacing * 8.0 + traceWidth * 2.0, 0.0, 100.0);

  return {
    traceWidth,
    pairSpacing,
    dielectricHeight,
    routeLength,
    targetImpedance,
    impedance,
    skewBudget,
    margin,
    coupling
  };
}

DecouplingParameters buildDecouplingParameters(const PcbDesignPreset& preset) {
  const auto decouplingCapacitance = std::max(1.0, getComponentValue(preset, "decouplingCapacitance"));
  const auto viaCount = std::max(1.0, getComponentValue(preset, "viaCount"));
  const auto loadCurrent = std::max(0.1, getComponentValue(preset, "loadCurrent"));
  const auto pathLength = std::max(0.1, getComponentValue(preset, "pathLength"));
  const auto loopInductance = pathLength * 0.42 + loadCurrent * 0.18 - viaCount * 0.12;
  const auto rippleSuppression = clampValue(decouplingCapacitance * 1.4 + viaCount * 7.0 - pathLength * 5.0, 0.0, 100.0);
  const auto returnIntegrity = clampValue(58.0 + viaCount * 6.0 - pathLength * 4.0, 0.0, 100.0);
  const auto droopMargin = clampValue(rippleSuppression - loadCurrent * 6.0 + 25.0, 0.0, 100.0);

  return {
    decouplingCapacitance,
    viaCount,
    loadCurrent,
    pathLength,
    loopInductance,
    rippleSuppression,
    returnIntegrity,
    droopMargin
  };
}

ThermalParameters buildThermalParameters(const PcbDesignPreset& preset) {
  const auto copperWeight = std::max(0.25, getComponentValue(preset, "copperWeight"));
  const auto viaCount = std::max(1.0, getComponentValue(preset, "thermalViaCount"));
  const auto powerDissipation = std::max(0.1, getComponentValue(preset, "powerDissipation"));
  const auto ambientTemperature = getComponentValue(preset, "ambientTemperature");
  const auto thermalResistance = clampValue(24.0 - copperWeight * 3.6 - viaCount * 0.75, 4.0, 40.0);
  const auto junctionRise = powerDissipation * thermalResistance;
  const auto hotspotTemperature = ambientTemperature + junctionRise;
  const auto spreadingEfficiency = clampValue(copperWeight * 18.0 + viaCount * 4.5 - powerDissipation * 2.5, 0.0, 100.0);

  return {
    copperWeight,
    viaCount,
    powerDissipation,
    ambientTemperature,
    thermalResistance,
    junctionRise,
    hotspotTemperature,
    spreadingEfficiency
  };
}

EmiGuardParameters buildEmiGuardParameters(const PcbDesignPreset& preset) {
  const auto clearance = std::max(0.1, getComponentValue(preset, "clearance"));
  const auto guardTraceWidth = std::max(0.1, getComponentValue(preset, "guardTraceWidth"));
  const auto aggressorLength = std::max(1.0, getComponentValue(preset, "aggressorLength"));
  const auto returnPathQuality = clampValue(getComponentValue(preset, "returnPathQuality"), 5.0, 95.0);
  const auto crosstalk = clampValue(26.0 + aggressorLength * 0.45 - clearance * 7.0 - guardTraceWidth * 2.2, 0.0, 60.0);
  const auto shieldingScore = clampValue(returnPathQuality + guardTraceWidth * 6.0 - aggressorLength * 0.3, 0.0, 100.0);
  const auto emissionsMargin = clampValue(100.0 - crosstalk * 2.0 + returnPathQuality * 0.25, 0.0, 100.0);
  const auto returnContinuity = clampValue(returnPathQuality - clearance * 4.0 + 18.0, 0.0, 100.0);

  return {
    clearance,
    guardTraceWidth,
    aggressorLength,
    returnPathQuality,
    crosstalk,
    shieldingScore,
    emissionsMargin,
    returnContinuity
  };
}

void appendPcbPrimitiveGeometry(GeometryBuilder& builder, const PcbDesignScenePrimitive& primitive) {
  if (primitive.kind == "label") {
    builder.addLabelStub(primitive.label, primitive.x, primitive.y, kLabelColor);
    return;
  }

  double blockWidth = 124.0;
  double blockHeight = 42.0;
  auto fillColor = kFillColor;

  if (primitive.kind == "board") {
    blockWidth = 520.0;
    blockHeight = 140.0;
    fillColor = RgbaColor{0.8745098F, 0.92941177F, 0.81960785F, 1.0F};
  } else if (primitive.kind == "trace") {
    blockWidth = 112.0;
    blockHeight = 18.0;
    fillColor = RgbaColor{0.98039216F, 0.70980394F, 0.22745098F, 1.0F};
  } else if (primitive.kind == "probe") {
    blockWidth = 78.0;
    blockHeight = 52.0;
    fillColor = kAccentColor;
  } else if (primitive.kind == "via") {
    blockWidth = 44.0;
    blockHeight = 44.0;
    fillColor = RgbaColor{0.3019608F, 0.64705884F, 0.9411765F, 1.0F};
  } else if (primitive.kind == "zone") {
    blockWidth = 116.0;
    blockHeight = 54.0;
    fillColor = RgbaColor{0.5647059F, 0.78431374F, 0.5176471F, 1.0F};
  } else if (primitive.kind == "component") {
    blockWidth = 108.0;
    blockHeight = 56.0;
    fillColor = RgbaColor{0.98039216F, 0.56078434F, 0.3019608F, 1.0F};
  }

  builder.addFilledRect(primitive.x, primitive.y, blockWidth, blockHeight, fillColor);
  builder.addRectOutline(primitive.x, primitive.y, blockWidth, blockHeight, kStrokeColor);
  builder.addLabelStub(primitive.label, primitive.x + 6.0, primitive.y + 12.0, kLabelColor);
}

}  // namespace

PcbDesignParityPack parsePcbDesignParityPack(const std::string& serializedParityPack) {
  const auto root = json::parse(serializedParityPack);
  const auto parityPack = parseParityPackJson(root);
  validatePcbDesignParityPack(parityPack);
  return parityPack;
}

PcbDesignParityPack loadPcbDesignParityPack(const std::filesystem::path& parityPackPath) {
  std::ifstream parityPackFile(parityPackPath);
  if (!parityPackFile) {
    throw std::runtime_error("Unable to open PCB parity pack at " + parityPackPath.string());
  }

  std::ostringstream buffer;
  buffer << parityPackFile.rdbuf();
  return parsePcbDesignParityPack(buffer.str());
}

std::string serializePcbDesignParityPack(const PcbDesignParityPack& parityPack) {
  validatePcbDesignParityPack(parityPack);
  return serializeParityPackJson(parityPack).dump(2) + '\n';
}

void savePcbDesignParityPack(const PcbDesignParityPack& parityPack, const std::filesystem::path& parityPackPath) {
  std::ofstream parityPackFile(parityPackPath);
  if (!parityPackFile) {
    throw std::runtime_error("Unable to write PCB parity pack to " + parityPackPath.string());
  }

  parityPackFile << serializePcbDesignParityPack(parityPack);
}

IndexedPcbDesignParityPack indexPcbDesignParityPack(PcbDesignParityPack parityPack) {
  validatePcbDesignParityPack(parityPack);

  IndexedPcbDesignParityPack indexedParityPack{std::move(parityPack), {}, {}};
  for (const auto& preset : indexedParityPack.parityPack.presets) {
    indexedParityPack.presetsById.emplace(preset.id, &preset);
  }

  for (const auto& fixture : indexedParityPack.parityPack.fixtures) {
    if (!indexedParityPack.presetsById.contains(fixture.presetId)) {
      throw std::invalid_argument("Parity fixture presetId " + fixture.presetId + " is missing from presets.");
    }

    const auto [_, inserted] = indexedParityPack.fixturesByPresetId.emplace(fixture.presetId, &fixture);
    if (!inserted) {
      throw std::invalid_argument("PCB parity pack fixtures must be unique per presetId.");
    }
  }

  return indexedParityPack;
}

void validatePcbDesignParityPack(const PcbDesignParityPack& parityPack) {
  if (parityPack.formatVersion != "phase-19-pcb-design-v1") {
    throw std::invalid_argument("PCB parity pack formatVersion must be phase-19-pcb-design-v1.");
  }

  if (parityPack.domain != "pcb-design") {
    throw std::invalid_argument("PCB parity pack domain must be pcb-design.");
  }

  if (parityPack.generatedAt.empty()) {
    throw std::invalid_argument("PCB parity pack generatedAt must be present.");
  }

  if (parityPack.presets.empty()) {
    throw std::invalid_argument("PCB parity pack must include at least one preset.");
  }

  if (parityPack.fixtures.empty()) {
    throw std::invalid_argument("PCB parity pack must include at least one fixture.");
  }

  if (parityPack.presets.size() != parityPack.fixtures.size()) {
    throw std::invalid_argument("PCB parity pack must include exactly one fixture per preset.");
  }

  std::map<std::string, bool> presetIds;
  for (const auto& preset : parityPack.presets) {
    if (preset.id.empty()) {
      throw std::invalid_argument("PCB preset id must not be empty.");
    }

    const auto [_, inserted] = presetIds.emplace(preset.id, true);
    if (!inserted) {
      throw std::invalid_argument("PCB parity pack preset ids must be unique.");
    }
  }

  std::map<std::string, bool> fixtureIds;
  for (const auto& fixture : parityPack.fixtures) {
    if (fixture.presetId.empty()) {
      throw std::invalid_argument("PCB parity fixture presetId must not be empty.");
    }

    if (!presetIds.contains(fixture.presetId)) {
      throw std::invalid_argument("Parity fixture presetId " + fixture.presetId + " is missing from presets.");
    }

    const auto [_, inserted] = fixtureIds.emplace(fixture.presetId, true);
    if (!inserted) {
      throw std::invalid_argument("PCB parity pack fixtures must be unique per presetId.");
    }

    if (fixture.waveformSampleCount <= 0) {
      throw std::invalid_argument("Each PCB parity fixture must include a positive waveformSampleCount.");
    }

    if (fixture.waveformDurationMs <= 0.0) {
      throw std::invalid_argument("Each PCB parity fixture must include a positive waveformDurationMs.");
    }

    if (fixture.expectedMetrics.empty()) {
      throw std::invalid_argument("Each PCB parity fixture must include expected metrics.");
    }

    if (fixture.waveformCheckpoints.empty()) {
      throw std::invalid_argument("Each PCB parity fixture must include waveform checkpoints.");
    }
  }
}

SceneGeometry buildPcbDesignSceneGeometry(
  const double width,
  const double height,
  const std::vector<PcbDesignScenePrimitive>& primitives
) {
  GeometryBuilder builder{width, height, {}};

  for (const auto& primitive : primitives) {
    appendPcbPrimitiveGeometry(builder, primitive);
  }

  return builder.geometry;
}

SceneGeometry buildPcbDesignWaveformGeometry(
  const double width,
  const double height,
  const PcbDesignWaveformProfile& waveform,
  const std::vector<PcbDesignWaveformSample>& samples
) {
  GeometryBuilder builder{width, height, {}};
  if (samples.size() < 2 || waveform.signalOrder.empty()) {
    return builder.geometry;
  }

  const auto panelX = width * 0.54;
  const auto panelY = height * 0.08;
  const auto panelWidth = width * 0.40;
  const auto panelHeight = height * 0.80;
  builder.addFilledRect(panelX, panelY, panelWidth, panelHeight, RgbaColor{0.10980392F, 0.1882353F, 0.11372549F, 0.92F});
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

    builder.addLine(panelX + 8.0, laneMid, panelX + panelWidth - 8.0, laneMid, RgbaColor{0.20784314F, 0.29803923F, 0.21176471F, 1.0F});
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

std::vector<PcbDesignMetric> calculatePcbDesignMetrics(const PcbDesignPreset& preset) {
  if (preset.waveform.type == "differential-pair") {
    const auto pair = buildDifferentialPairParameters(preset);
    return {
      buildMetric("Differential Impedance", pair.impedance, "Ohm"),
      buildMetric("Margin", pair.margin, "%"),
      buildMetric("Skew Budget", pair.skewBudget, "%"),
      buildMetric("Coupling", pair.coupling, "%"),
      buildMetric("Target Impedance", pair.targetImpedance, "Ohm")
    };
  }

  if (preset.waveform.type == "decoupling-path") {
    const auto pdn = buildDecouplingParameters(preset);
    return {
      buildMetric("Loop Inductance", pdn.loopInductance, "ratio"),
      buildMetric("Ripple Suppression", pdn.rippleSuppression, "%"),
      buildMetric("Return Integrity", pdn.returnIntegrity, "%"),
      buildMetric("Droop Margin", pdn.droopMargin, "%")
    };
  }

  if (preset.waveform.type == "thermal-spread") {
    const auto thermal = buildThermalParameters(preset);
    return {
      buildMetric("Thermal Resistance", thermal.thermalResistance, "C/W"),
      buildMetric("Junction Rise", thermal.junctionRise, "C"),
      buildMetric("Hotspot Temperature", thermal.hotspotTemperature, "C"),
      buildMetric("Spreading Efficiency", thermal.spreadingEfficiency, "%")
    };
  }

  const auto emi = buildEmiGuardParameters(preset);
  return {
    buildMetric("Crosstalk", emi.crosstalk, "dB"),
    buildMetric("Shielding Score", emi.shieldingScore, "%"),
    buildMetric("Emissions Margin", emi.emissionsMargin, "%"),
    buildMetric("Return Continuity", emi.returnContinuity, "%")
  };
}

std::vector<PcbDesignWaveformSample> generatePcbDesignWaveformSamples(
  const PcbDesignPreset& preset,
  const double durationMs,
  const std::size_t sampleCount
) {
  const auto boundedSampleCount = std::max<std::size_t>(2U, sampleCount);

  std::vector<PcbDesignWaveformSample> samples;
  samples.reserve(boundedSampleCount);

  for (std::size_t index = 0; index < boundedSampleCount; ++index) {
    const auto phase = boundedSampleCount == 1U ? 1.0 : static_cast<double>(index) / static_cast<double>(boundedSampleCount - 1U);
    const auto timeMs = roundValue(durationMs * phase);

    if (preset.waveform.type == "differential-pair") {
      const auto pair = buildDifferentialPairParameters(preset);
      const auto impedance = roundValue(pair.impedance + std::sin(std::numbers::pi * phase) * 1.4 - phase * 0.8);
      const auto margin = roundValue(clampValue(pair.margin - phase * 8.0 + pair.pairSpacing * 10.0, 0.0, 100.0));
      const auto skewBudget = roundValue(clampValue(pair.skewBudget - phase * 5.0, 0.0, 100.0));
      const auto coupling = roundValue(clampValue(pair.coupling + std::cos(std::numbers::pi * phase) * 3.0, 0.0, 100.0));
      samples.push_back({timeMs, {{"impedance", impedance}, {"margin", margin}, {"skewBudget", skewBudget}, {"coupling", coupling}}});
      continue;
    }

    if (preset.waveform.type == "decoupling-path") {
      const auto pdn = buildDecouplingParameters(preset);
      const auto loopInductance = roundValue(std::max(0.0, pdn.loopInductance + phase * 0.6 - pdn.viaCount * 0.02));
      const auto rippleSuppression = roundValue(clampValue(pdn.rippleSuppression - phase * 6.0 + std::sin(std::numbers::pi * phase) * 4.0, 0.0, 100.0));
      const auto returnIntegrity = roundValue(clampValue(pdn.returnIntegrity - phase * 4.0 + pdn.viaCount * 0.4, 0.0, 100.0));
      const auto droopMargin = roundValue(clampValue(pdn.droopMargin - phase * 7.0 + pdn.decouplingCapacitance * 0.2, 0.0, 100.0));
      samples.push_back({timeMs, {{"loopInductance", loopInductance}, {"rippleSuppression", rippleSuppression}, {"returnIntegrity", returnIntegrity}, {"droopMargin", droopMargin}}});
      continue;
    }

    if (preset.waveform.type == "thermal-spread") {
      const auto thermal = buildThermalParameters(preset);
      const auto thermalResistance = roundValue(thermal.thermalResistance);
      const auto junctionRise = roundValue(thermal.junctionRise * (0.48 + 0.52 * phase));
      const auto hotspotTemperature = roundValue(thermal.ambientTemperature + junctionRise);
      const auto spreadingEfficiency = roundValue(clampValue(thermal.spreadingEfficiency - phase * 5.0 + thermal.viaCount * 0.15, 0.0, 100.0));
      samples.push_back({timeMs, {{"thermalResistance", thermalResistance}, {"junctionRise", junctionRise}, {"hotspotTemperature", hotspotTemperature}, {"spreadingEfficiency", spreadingEfficiency}}});
      continue;
    }

    const auto emi = buildEmiGuardParameters(preset);
    const auto crosstalk = roundValue(clampValue(emi.crosstalk + phase * 2.5 - emi.guardTraceWidth * 1.2, 0.0, 60.0));
    const auto shieldingScore = roundValue(clampValue(emi.shieldingScore - phase * 4.0 + emi.returnPathQuality * 0.08, 0.0, 100.0));
    const auto emissionsMargin = roundValue(clampValue(emi.emissionsMargin - phase * 6.0 + std::cos(std::numbers::pi * phase) * 2.0, 0.0, 100.0));
    const auto returnContinuity = roundValue(clampValue(emi.returnContinuity - phase * 3.0, 0.0, 100.0));
    samples.push_back({timeMs, {{"crosstalk", crosstalk}, {"shieldingScore", shieldingScore}, {"emissionsMargin", emissionsMargin}, {"returnContinuity", returnContinuity}}});
  }

  return samples;
}

PcbDesignPreset buildWorkingBoard(const PcbDesignPreset& preset, const std::map<std::string, double>& componentValues) {
  PcbDesignPreset workingBoard = preset;

  for (auto& component : workingBoard.components) {
    const auto iterator = componentValues.find(component.id);
    if (iterator != componentValues.end()) {
      component.value = iterator->second;
    }
  }

  for (auto& primitive : workingBoard.scene) {
    if (primitive.componentId.empty()) {
      continue;
    }

    const auto componentIterator = std::find_if(
      workingBoard.components.begin(),
      workingBoard.components.end(),
      [&primitive](const PcbDesignComponentSpec& component) { return component.id == primitive.componentId; }
    );

    if (componentIterator != workingBoard.components.end()) {
      primitive.label = formatComponentValue(*componentIterator);
    }
  }

  return workingBoard;
}

}  // namespace visual_electronics_vulkan