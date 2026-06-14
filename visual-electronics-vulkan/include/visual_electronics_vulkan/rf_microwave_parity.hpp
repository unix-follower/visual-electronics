#pragma once

#include <cstddef>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "visual_electronics_vulkan/analog_parity.hpp"

namespace visual_electronics_vulkan {

struct RfMetricFixture {
  std::string label;
  double value;
  std::string unit;
};

struct RfWaveformCheckpoint {
  int sampleIndex;
  std::map<std::string, double> expectedSignals;
};

struct RfSweepCheckpoint {
  int sampleIndex;
  std::map<std::string, double> expectedTraces;
};

struct RfParityFixture {
  std::string presetId;
  std::vector<RfMetricFixture> expectedMetrics;
  int waveformSampleCount;
  double waveformDurationNs;
  std::vector<RfWaveformCheckpoint> waveformCheckpoints;
  int sweepSampleCount;
  std::vector<RfSweepCheckpoint> sweepCheckpoints;
};

struct RfComponentSpec {
  std::string id;
  std::string label;
  std::string kind;
  double value;
  std::string unit;
};

struct RfScenePrimitive {
  std::string id;
  std::string kind;
  double x;
  double y;
  double x2;
  double y2;
  std::string label;
  std::string componentId;
};

struct RfWaveformProfile {
  std::string type;
  std::vector<std::string> signalOrder;
  double propagationDelayNs;
};

struct RfSweepProfile {
  std::string type;
  double startMHz;
  double stopMHz;
  int sampleCount;
  std::vector<std::string> traceOrder;
};

struct RfCircuitPreset {
  std::string id;
  std::string title;
  std::string summary;
  std::string usageFrequency;
  std::string analysisFocus;
  std::vector<RfComponentSpec> components;
  std::vector<RfScenePrimitive> scene;
  std::vector<std::string> learningGoals;
  RfWaveformProfile waveform;
  RfSweepProfile sweep;
};

struct RfParityPack {
  std::string formatVersion;
  std::string domain;
  std::string generatedAt;
  std::vector<RfCircuitPreset> presets;
  std::vector<RfParityFixture> fixtures;
};

struct IndexedRfParityPack {
  RfParityPack parityPack;
  std::map<std::string, const RfCircuitPreset*> presetsById;
  std::map<std::string, const RfParityFixture*> fixturesByPresetId;
};

struct RfMetric {
  std::string label;
  double value;
  std::string unit;
};

struct RfWaveformSample {
  double timeNs;
  std::map<std::string, double> signals;
};

struct RfSweepSample {
  double frequencyMHz;
  std::map<std::string, double> traces;
};

RfParityPack parseRfParityPack(const std::string& serializedParityPack);
RfParityPack loadRfParityPack(const std::filesystem::path& parityPackPath);
std::string serializeRfParityPack(const RfParityPack& parityPack);
void saveRfParityPack(const RfParityPack& parityPack, const std::filesystem::path& parityPackPath);
IndexedRfParityPack indexRfParityPack(RfParityPack parityPack);
void validateRfParityPack(const RfParityPack& parityPack);
SceneGeometry buildSceneGeometry(
  double width,
  double height,
  const std::vector<RfScenePrimitive>& primitives
);
std::vector<RfMetric> calculateMetrics(const RfCircuitPreset& preset);
std::vector<RfWaveformSample> generateWaveformSamples(
  const RfCircuitPreset& preset,
  double durationNs,
  std::size_t sampleCount
);
std::vector<RfSweepSample> generateSweepSamples(
  const RfCircuitPreset& preset,
  std::size_t sampleCount = 0
);
RfCircuitPreset buildWorkingCircuit(
  const RfCircuitPreset& preset,
  const std::map<std::string, double>& componentValues
);

}  // namespace visual_electronics_vulkan