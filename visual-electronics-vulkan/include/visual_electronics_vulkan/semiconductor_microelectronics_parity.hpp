#pragma once

#include <cstddef>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "visual_electronics_vulkan/analog_parity.hpp"

namespace visual_electronics_vulkan {

struct SemiconductorMetricFixture {
  std::string label;
  double value;
  std::string unit;
};

struct SemiconductorWaveformCheckpoint {
  int sampleIndex;
  std::map<std::string, double> expectedSignals;
};

struct SemiconductorParityFixture {
  std::string presetId;
  double waveformDurationMs;
  int waveformSampleCount;
  std::vector<SemiconductorMetricFixture> expectedMetrics;
  std::vector<SemiconductorWaveformCheckpoint> waveformCheckpoints;
};

struct SemiconductorComponentSpec {
  std::string id;
  std::string label;
  std::string kind;
  double value;
  std::string unit;
};

struct SemiconductorScenePrimitive {
  std::string id;
  std::string kind;
  double x;
  double y;
  std::string label;
  std::string componentId;
};

struct SemiconductorWaveformProfile {
  std::string type;
  std::vector<std::string> signalOrder;
  double sampleRateHz;
};

struct SemiconductorMicroelectronicsPreset {
  std::string id;
  std::string title;
  std::string summary;
  std::string usageFrequency;
  std::string analysisFocus;
  std::vector<SemiconductorComponentSpec> components;
  std::vector<SemiconductorScenePrimitive> scene;
  std::vector<std::string> learningGoals;
  SemiconductorWaveformProfile waveform;
};

struct SemiconductorMicroelectronicsParityPack {
  std::string formatVersion;
  std::string domain;
  std::string generatedAt;
  std::vector<SemiconductorMicroelectronicsPreset> presets;
  std::vector<SemiconductorParityFixture> fixtures;
};

struct IndexedSemiconductorMicroelectronicsParityPack {
  SemiconductorMicroelectronicsParityPack parityPack;
  std::map<std::string, const SemiconductorMicroelectronicsPreset*> presetsById;
  std::map<std::string, const SemiconductorParityFixture*> fixturesByPresetId;
};

struct SemiconductorMetric {
  std::string label;
  double value;
  std::string unit;
};

struct SemiconductorWaveformSample {
  double timeMs;
  std::map<std::string, double> signals;
};

SemiconductorMicroelectronicsParityPack parseSemiconductorMicroelectronicsParityPack(const std::string& serializedParityPack);
SemiconductorMicroelectronicsParityPack loadSemiconductorMicroelectronicsParityPack(const std::filesystem::path& parityPackPath);
std::string serializeSemiconductorMicroelectronicsParityPack(const SemiconductorMicroelectronicsParityPack& parityPack);
void saveSemiconductorMicroelectronicsParityPack(
  const SemiconductorMicroelectronicsParityPack& parityPack,
  const std::filesystem::path& parityPackPath
);
IndexedSemiconductorMicroelectronicsParityPack indexSemiconductorMicroelectronicsParityPack(
  SemiconductorMicroelectronicsParityPack parityPack
);
void validateSemiconductorMicroelectronicsParityPack(const SemiconductorMicroelectronicsParityPack& parityPack);
SceneGeometry buildSemiconductorMicroelectronicsSceneGeometry(
  double width,
  double height,
  const std::vector<SemiconductorScenePrimitive>& primitives
);
SceneGeometry buildSemiconductorMicroelectronicsWaveformGeometry(
  double width,
  double height,
  const SemiconductorWaveformProfile& waveform,
  const std::vector<SemiconductorWaveformSample>& samples
);
std::vector<SemiconductorMetric> calculateMetrics(const SemiconductorMicroelectronicsPreset& preset);
std::vector<SemiconductorWaveformSample> generateWaveformSamples(
  const SemiconductorMicroelectronicsPreset& preset,
  double durationMs,
  std::size_t sampleCount
);
SemiconductorMicroelectronicsPreset buildWorkingCircuit(
  const SemiconductorMicroelectronicsPreset& preset,
  const std::map<std::string, double>& componentValues
);

}  // namespace visual_electronics_vulkan