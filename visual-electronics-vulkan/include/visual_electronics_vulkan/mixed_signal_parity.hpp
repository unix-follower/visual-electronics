#pragma once

#include <filesystem>
#include <map>
#include <cstddef>
#include <string>
#include <vector>

#include "visual_electronics_vulkan/analog_parity.hpp"

namespace visual_electronics_vulkan {

struct MixedSignalMetricFixture {
  std::string label;
  double value;
  std::string unit;
};

struct MixedSignalWaveformCheckpoint {
  int sampleIndex;
  std::map<std::string, double> expectedSignals;
};

struct MixedSignalParityFixture {
  std::string presetId;
  std::vector<MixedSignalMetricFixture> expectedMetrics;
  int waveformSampleCount;
  double waveformDurationUs;
  std::vector<MixedSignalWaveformCheckpoint> waveformCheckpoints;
};

struct MixedSignalComponentSpec {
  std::string id;
  std::string label;
  std::string kind;
  double value;
  std::string unit;
};

struct MixedSignalScenePrimitive {
  std::string id;
  std::string kind;
  double x;
  double y;
  double x2;
  double y2;
  std::string label;
  std::string componentId;
};

struct MixedSignalWaveformProfile {
  std::string type;
  std::vector<std::string> signalOrder;
  double propagationDelayUs;
};

struct MixedSignalCircuitPreset {
  std::string id;
  std::string title;
  std::string summary;
  std::string usageFrequency;
  std::string analysisFocus;
  std::vector<MixedSignalComponentSpec> components;
  std::vector<MixedSignalScenePrimitive> scene;
  std::vector<std::string> learningGoals;
  MixedSignalWaveformProfile waveform;
};

struct MixedSignalParityPack {
  std::string formatVersion;
  std::string domain;
  std::string generatedAt;
  std::vector<MixedSignalCircuitPreset> presets;
  std::vector<MixedSignalParityFixture> fixtures;
};

struct IndexedMixedSignalParityPack {
  MixedSignalParityPack parityPack;
  std::map<std::string, const MixedSignalCircuitPreset*> presetsById;
  std::map<std::string, const MixedSignalParityFixture*> fixturesByPresetId;
};

struct MixedSignalMetric {
  std::string label;
  double value;
  std::string unit;
};

struct MixedSignalWaveformSample {
  double timeUs;
  std::map<std::string, double> signals;
};

MixedSignalParityPack parseMixedSignalParityPack(const std::string& serializedParityPack);
MixedSignalParityPack loadMixedSignalParityPack(const std::filesystem::path& parityPackPath);
std::string serializeMixedSignalParityPack(const MixedSignalParityPack& parityPack);
void saveMixedSignalParityPack(const MixedSignalParityPack& parityPack, const std::filesystem::path& parityPackPath);
IndexedMixedSignalParityPack indexMixedSignalParityPack(MixedSignalParityPack parityPack);
void validateMixedSignalParityPack(const MixedSignalParityPack& parityPack);
std::vector<MixedSignalMetric> calculateMetrics(const MixedSignalCircuitPreset& preset);
std::vector<MixedSignalWaveformSample> generateWaveformSamples(
  const MixedSignalCircuitPreset& preset,
  double durationUs,
  std::size_t sampleCount
);
MixedSignalCircuitPreset buildWorkingCircuit(
  const MixedSignalCircuitPreset& preset,
  const std::map<std::string, double>& componentValues
);
SceneGeometry buildSceneGeometry(
  double width,
  double height,
  const std::vector<MixedSignalScenePrimitive>& primitives
);
SceneGeometry buildWaveformGeometry(
  double width,
  double height,
  const MixedSignalWaveformProfile& waveform,
  const std::vector<MixedSignalWaveformSample>& samples
);

}  // namespace visual_electronics_vulkan