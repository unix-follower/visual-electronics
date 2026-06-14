#pragma once

#include <cstddef>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "visual_electronics_vulkan/analog_parity.hpp"

namespace visual_electronics_vulkan {

struct PowerMetricFixture {
  std::string label;
  double value;
  std::string unit;
};

struct PowerWaveformCheckpoint {
  int sampleIndex;
  std::map<std::string, double> expectedSignals;
};

struct PowerParityFixture {
  std::string presetId;
  std::vector<PowerMetricFixture> expectedMetrics;
  int waveformSampleCount;
  double waveformDurationUs;
  std::vector<PowerWaveformCheckpoint> waveformCheckpoints;
};

struct PowerComponentSpec {
  std::string id;
  std::string label;
  std::string kind;
  double value;
  std::string unit;
};

struct PowerScenePrimitive {
  std::string id;
  std::string kind;
  double x;
  double y;
  double x2;
  double y2;
  std::string label;
  std::string componentId;
};

struct PowerWaveformProfile {
  std::string type;
  std::vector<std::string> signalOrder;
  double switchingFrequencyHz;
};

struct PowerCircuitPreset {
  std::string id;
  std::string title;
  std::string summary;
  std::string usageFrequency;
  std::string analysisFocus;
  std::vector<PowerComponentSpec> components;
  std::vector<PowerScenePrimitive> scene;
  std::vector<std::string> learningGoals;
  PowerWaveformProfile waveform;
};

struct PowerParityPack {
  std::string formatVersion;
  std::string domain;
  std::string generatedAt;
  std::vector<PowerCircuitPreset> presets;
  std::vector<PowerParityFixture> fixtures;
};

struct IndexedPowerParityPack {
  PowerParityPack parityPack;
  std::map<std::string, const PowerCircuitPreset*> presetsById;
  std::map<std::string, const PowerParityFixture*> fixturesByPresetId;
};

struct PowerMetric {
  std::string label;
  double value;
  std::string unit;
};

struct PowerWaveformSample {
  double timeUs;
  std::map<std::string, double> signals;
};

PowerParityPack parsePowerParityPack(const std::string& serializedParityPack);
PowerParityPack loadPowerParityPack(const std::filesystem::path& parityPackPath);
std::string serializePowerParityPack(const PowerParityPack& parityPack);
void savePowerParityPack(const PowerParityPack& parityPack, const std::filesystem::path& parityPackPath);
IndexedPowerParityPack indexPowerParityPack(PowerParityPack parityPack);
void validatePowerParityPack(const PowerParityPack& parityPack);
SceneGeometry buildSceneGeometry(
  double width,
  double height,
  const std::vector<PowerScenePrimitive>& primitives
);
SceneGeometry buildWaveformGeometry(
  double width,
  double height,
  const PowerWaveformProfile& waveform,
  const std::vector<PowerWaveformSample>& samples
);
std::vector<PowerMetric> calculateMetrics(const PowerCircuitPreset& preset);
std::vector<PowerWaveformSample> generateWaveformSamples(
  const PowerCircuitPreset& preset,
  double durationUs,
  std::size_t sampleCount
);
PowerCircuitPreset buildWorkingCircuit(
  const PowerCircuitPreset& preset,
  const std::map<std::string, double>& componentValues
);

}  // namespace visual_electronics_vulkan