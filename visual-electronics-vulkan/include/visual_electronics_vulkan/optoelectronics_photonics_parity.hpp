#pragma once

#include <cstddef>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "visual_electronics_vulkan/analog_parity.hpp"

namespace visual_electronics_vulkan {

struct OptoelectronicsMetricFixture {
  std::string label;
  double value;
  std::string unit;
};

struct OptoelectronicsWaveformCheckpoint {
  int sampleIndex;
  std::map<std::string, double> expectedSignals;
};

struct OptoelectronicsParityFixture {
  std::string presetId;
  double waveformDurationMs;
  int waveformSampleCount;
  std::vector<OptoelectronicsMetricFixture> expectedMetrics;
  std::vector<OptoelectronicsWaveformCheckpoint> waveformCheckpoints;
};

struct OptoelectronicsComponentSpec {
  std::string id;
  std::string label;
  std::string kind;
  double value;
  std::string unit;
};

struct OptoelectronicsScenePrimitive {
  std::string id;
  std::string kind;
  double x;
  double y;
  std::string label;
  std::string componentId;
};

struct OptoelectronicsWaveformProfile {
  std::string type;
  std::vector<std::string> signalOrder;
  double sampleRateHz;
};

struct OptoelectronicsPhotonicsPreset {
  std::string id;
  std::string title;
  std::string summary;
  std::string usageFrequency;
  std::string analysisFocus;
  std::vector<OptoelectronicsComponentSpec> components;
  std::vector<OptoelectronicsScenePrimitive> scene;
  std::vector<std::string> learningGoals;
  OptoelectronicsWaveformProfile waveform;
};

struct OptoelectronicsPhotonicsParityPack {
  std::string formatVersion;
  std::string domain;
  std::string generatedAt;
  std::vector<OptoelectronicsPhotonicsPreset> presets;
  std::vector<OptoelectronicsParityFixture> fixtures;
};

struct IndexedOptoelectronicsPhotonicsParityPack {
  OptoelectronicsPhotonicsParityPack parityPack;
  std::map<std::string, const OptoelectronicsPhotonicsPreset*> presetsById;
  std::map<std::string, const OptoelectronicsParityFixture*> fixturesByPresetId;
};

struct OptoelectronicsMetric {
  std::string label;
  double value;
  std::string unit;
};

struct OptoelectronicsWaveformSample {
  double timeMs;
  std::map<std::string, double> signals;
};

OptoelectronicsPhotonicsParityPack parseOptoelectronicsPhotonicsParityPack(const std::string& serializedParityPack);
OptoelectronicsPhotonicsParityPack loadOptoelectronicsPhotonicsParityPack(const std::filesystem::path& parityPackPath);
std::string serializeOptoelectronicsPhotonicsParityPack(const OptoelectronicsPhotonicsParityPack& parityPack);
void saveOptoelectronicsPhotonicsParityPack(
  const OptoelectronicsPhotonicsParityPack& parityPack,
  const std::filesystem::path& parityPackPath
);
IndexedOptoelectronicsPhotonicsParityPack indexOptoelectronicsPhotonicsParityPack(
  OptoelectronicsPhotonicsParityPack parityPack
);
void validateOptoelectronicsPhotonicsParityPack(const OptoelectronicsPhotonicsParityPack& parityPack);
SceneGeometry buildOptoelectronicsPhotonicsSceneGeometry(
  double width,
  double height,
  const std::vector<OptoelectronicsScenePrimitive>& primitives
);
SceneGeometry buildOptoelectronicsPhotonicsWaveformGeometry(
  double width,
  double height,
  const OptoelectronicsWaveformProfile& waveform,
  const std::vector<OptoelectronicsWaveformSample>& samples
);
std::vector<OptoelectronicsMetric> calculateMetrics(const OptoelectronicsPhotonicsPreset& preset);
std::vector<OptoelectronicsWaveformSample> generateWaveformSamples(
  const OptoelectronicsPhotonicsPreset& preset,
  double durationMs,
  std::size_t sampleCount
);
OptoelectronicsPhotonicsPreset buildWorkingCircuit(
  const OptoelectronicsPhotonicsPreset& preset,
  const std::map<std::string, double>& componentValues
);

}  // namespace visual_electronics_vulkan
