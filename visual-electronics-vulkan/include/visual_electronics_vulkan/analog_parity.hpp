#pragma once

#include <filesystem>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace visual_electronics_vulkan {

struct AnalogMetricFixture {
  std::string label;
  double value;
  std::string unit;
};

struct AnalogWaveformCheckpoint {
  int sampleIndex;
  double expectedValue;
};

struct AnalogParityFixture {
  std::string presetId;
  std::vector<AnalogMetricFixture> expectedMetrics;
  int waveformSampleCount;
  double waveformDurationMs;
  std::vector<AnalogWaveformCheckpoint> waveformCheckpoints;
};

struct AnalogComponentSpec {
  std::string id;
  std::string label;
  std::string kind;
  double value;
  std::string unit;
};

struct AnalogScenePrimitive {
  std::string id;
  std::string kind;
  double x;
  double y;
  double x2;
  double y2;
  std::string label;
  std::string componentId;
};

struct AnalogWaveformProfile {
  std::string type;
  double amplitude;
  double frequencyHz;
};

struct AnalogCircuitPreset {
  std::string id;
  std::string title;
  std::string summary;
  std::string usageFrequency;
  std::string analysisFocus;
  std::vector<AnalogComponentSpec> components;
  std::vector<AnalogScenePrimitive> scene;
  std::vector<std::string> learningGoals;
  AnalogWaveformProfile waveform;
};

struct AnalogParityPack {
  std::string formatVersion;
  std::string domain;
  std::string generatedAt;
  std::vector<AnalogCircuitPreset> presets;
  std::vector<AnalogParityFixture> fixtures;
};

struct IndexedAnalogParityPack {
  AnalogParityPack parityPack;
  std::map<std::string, const AnalogCircuitPreset*> presetsById;
  std::map<std::string, const AnalogParityFixture*> fixturesByPresetId;
};

struct AnalogMetric {
  std::string label;
  double value;
  std::string unit;
};

struct WaveformSample {
  double timeMs;
  double value;
};

struct SceneGeometry {
  std::vector<float> lineVertices;
  std::vector<float> triangleVertices;
};

AnalogParityPack parseAnalogParityPack(const std::string& serializedParityPack);
AnalogParityPack loadAnalogParityPack(const std::filesystem::path& parityPackPath);
std::string serializeAnalogParityPack(const AnalogParityPack& parityPack);
void saveAnalogParityPack(const AnalogParityPack& parityPack, const std::filesystem::path& parityPackPath);
IndexedAnalogParityPack indexAnalogParityPack(AnalogParityPack parityPack);
void validateAnalogParityPack(const AnalogParityPack& parityPack);
std::vector<AnalogMetric> calculateMetrics(const AnalogCircuitPreset& preset);
std::vector<WaveformSample> generateWaveformSamples(
  const AnalogCircuitPreset& preset,
  double durationMs,
  std::size_t sampleCount
);
SceneGeometry buildSceneGeometry(
  double width,
  double height,
  const std::vector<AnalogScenePrimitive>& primitives
);

}  // namespace visual_electronics_vulkan