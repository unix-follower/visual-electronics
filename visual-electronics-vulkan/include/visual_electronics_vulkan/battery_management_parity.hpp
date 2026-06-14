#pragma once

#include <cstddef>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "visual_electronics_vulkan/analog_parity.hpp"

namespace visual_electronics_vulkan {

struct BatteryMetricFixture {
  std::string label;
  double value;
  std::string unit;
};

struct BatteryWaveformCheckpoint {
  int sampleIndex;
  std::map<std::string, double> expectedSignals;
};

struct BatteryParityFixture {
  std::string presetId;
  std::vector<BatteryMetricFixture> expectedMetrics;
  int waveformSampleCount;
  double waveformDurationMs;
  std::vector<BatteryWaveformCheckpoint> waveformCheckpoints;
};

struct BatteryComponentSpec {
  std::string id;
  std::string label;
  std::string kind;
  double value;
  std::string unit;
};

struct BatteryScenePrimitive {
  std::string id;
  std::string kind;
  double x;
  double y;
  double x2;
  double y2;
  std::string label;
  std::string componentId;
};

struct BatteryWaveformProfile {
  std::string type;
  std::vector<std::string> signalOrder;
  double sampleRateHz;
};

struct BatteryManagementPreset {
  std::string id;
  std::string title;
  std::string summary;
  std::string usageFrequency;
  std::string analysisFocus;
  std::vector<BatteryComponentSpec> components;
  std::vector<BatteryScenePrimitive> scene;
  std::vector<std::string> learningGoals;
  BatteryWaveformProfile waveform;
};

struct BatteryParityPack {
  std::string formatVersion;
  std::string domain;
  std::string generatedAt;
  std::vector<BatteryManagementPreset> presets;
  std::vector<BatteryParityFixture> fixtures;
};

struct IndexedBatteryParityPack {
  BatteryParityPack parityPack;
  std::map<std::string, const BatteryManagementPreset*> presetsById;
  std::map<std::string, const BatteryParityFixture*> fixturesByPresetId;
};

struct BatteryMetric {
  std::string label;
  double value;
  std::string unit;
};

struct BatteryWaveformSample {
  double timeMs;
  std::map<std::string, double> signals;
};

BatteryParityPack parseBatteryParityPack(const std::string& serializedParityPack);
BatteryParityPack loadBatteryParityPack(const std::filesystem::path& parityPackPath);
std::string serializeBatteryParityPack(const BatteryParityPack& parityPack);
void saveBatteryParityPack(const BatteryParityPack& parityPack, const std::filesystem::path& parityPackPath);
IndexedBatteryParityPack indexBatteryParityPack(BatteryParityPack parityPack);
void validateBatteryParityPack(const BatteryParityPack& parityPack);
SceneGeometry buildBatterySceneGeometry(
  double width,
  double height,
  const std::vector<BatteryScenePrimitive>& primitives
);
SceneGeometry buildBatteryWaveformGeometry(
  double width,
  double height,
  const BatteryWaveformProfile& waveform,
  const std::vector<BatteryWaveformSample>& samples
);
std::vector<BatteryMetric> calculateMetrics(const BatteryManagementPreset& preset);
std::vector<BatteryWaveformSample> generateWaveformSamples(
  const BatteryManagementPreset& preset,
  double durationMs,
  std::size_t sampleCount
);
BatteryManagementPreset buildWorkingCircuit(
  const BatteryManagementPreset& preset,
  const std::map<std::string, double>& componentValues
);

}  // namespace visual_electronics_vulkan