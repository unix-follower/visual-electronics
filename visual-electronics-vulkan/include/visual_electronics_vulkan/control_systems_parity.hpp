#pragma once

#include <cstddef>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "visual_electronics_vulkan/analog_parity.hpp"

namespace visual_electronics_vulkan {

struct ControlMetricFixture {
  std::string label;
  double value;
  std::string unit;
};

struct ControlWaveformCheckpoint {
  int sampleIndex;
  std::map<std::string, double> expectedSignals;
};

struct ControlParityFixture {
  std::string presetId;
  double waveformDurationMs;
  int waveformSampleCount;
  std::vector<ControlMetricFixture> expectedMetrics;
  std::vector<ControlWaveformCheckpoint> waveformCheckpoints;
};

struct ControlComponentSpec {
  std::string id;
  std::string label;
  std::string kind;
  double value;
  std::string unit;
};

struct ControlScenePrimitive {
  std::string id;
  std::string kind;
  double x;
  double y;
  std::string label;
  std::string componentId;
};

struct ControlWaveformProfile {
  std::string type;
  std::vector<std::string> signalOrder;
  double sampleRateHz;
};

struct ControlSystemsPreset {
  std::string id;
  std::string title;
  std::string summary;
  std::string usageFrequency;
  std::string analysisFocus;
  std::vector<ControlComponentSpec> components;
  std::vector<ControlScenePrimitive> scene;
  std::vector<std::string> learningGoals;
  ControlWaveformProfile waveform;
};

struct ControlSystemsParityPack {
  std::string formatVersion;
  std::string domain;
  std::string generatedAt;
  std::vector<ControlSystemsPreset> presets;
  std::vector<ControlParityFixture> fixtures;
};

struct IndexedControlSystemsParityPack {
  ControlSystemsParityPack parityPack;
  std::map<std::string, const ControlSystemsPreset*> presetsById;
  std::map<std::string, const ControlParityFixture*> fixturesByPresetId;
};

struct ControlMetric {
  std::string label;
  double value;
  std::string unit;
};

struct ControlWaveformSample {
  double timeMs;
  std::map<std::string, double> signals;
};

ControlSystemsParityPack parseControlSystemsParityPack(const std::string& serializedParityPack);
ControlSystemsParityPack loadControlSystemsParityPack(const std::filesystem::path& parityPackPath);
std::string serializeControlSystemsParityPack(const ControlSystemsParityPack& parityPack);
void saveControlSystemsParityPack(
  const ControlSystemsParityPack& parityPack,
  const std::filesystem::path& parityPackPath
);
IndexedControlSystemsParityPack indexControlSystemsParityPack(ControlSystemsParityPack parityPack);
void validateControlSystemsParityPack(const ControlSystemsParityPack& parityPack);
SceneGeometry buildControlSystemsSceneGeometry(
  double width,
  double height,
  const std::vector<ControlScenePrimitive>& primitives
);
SceneGeometry buildControlSystemsWaveformGeometry(
  double width,
  double height,
  const ControlWaveformProfile& waveform,
  const std::vector<ControlWaveformSample>& samples
);
std::vector<ControlMetric> calculateMetrics(const ControlSystemsPreset& preset);
std::vector<ControlWaveformSample> generateWaveformSamples(
  const ControlSystemsPreset& preset,
  double durationMs,
  std::size_t sampleCount
);
ControlSystemsPreset buildWorkingCircuit(
  const ControlSystemsPreset& preset,
  const std::map<std::string, double>& componentValues
);

}  // namespace visual_electronics_vulkan