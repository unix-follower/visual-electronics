#pragma once

#include <cstddef>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "visual_electronics_vulkan/analog_parity.hpp"

namespace visual_electronics_vulkan {

struct PcbDesignMetricFixture {
  std::string label;
  double value;
  std::string unit;
};

struct PcbDesignWaveformCheckpoint {
  int sampleIndex;
  std::map<std::string, double> expectedSignals;
};

struct PcbDesignParityFixture {
  std::string presetId;
  double waveformDurationMs;
  int waveformSampleCount;
  std::vector<PcbDesignMetricFixture> expectedMetrics;
  std::vector<PcbDesignWaveformCheckpoint> waveformCheckpoints;
};

struct PcbDesignComponentSpec {
  std::string id;
  std::string label;
  std::string kind;
  double value;
  std::string unit;
};

struct PcbDesignScenePrimitive {
  std::string id;
  std::string kind;
  double x;
  double y;
  std::string label;
  std::string componentId;
};

struct PcbDesignWaveformProfile {
  std::string type;
  std::vector<std::string> signalOrder;
  double sampleRateHz;
};

struct PcbDesignPreset {
  std::string id;
  std::string title;
  std::string summary;
  std::string usageFrequency;
  std::string analysisFocus;
  std::vector<PcbDesignComponentSpec> components;
  std::vector<PcbDesignScenePrimitive> scene;
  std::vector<std::string> learningGoals;
  PcbDesignWaveformProfile waveform;
};

struct PcbDesignParityPack {
  std::string formatVersion;
  std::string domain;
  std::string generatedAt;
  std::vector<PcbDesignPreset> presets;
  std::vector<PcbDesignParityFixture> fixtures;
};

struct IndexedPcbDesignParityPack {
  PcbDesignParityPack parityPack;
  std::map<std::string, const PcbDesignPreset*> presetsById;
  std::map<std::string, const PcbDesignParityFixture*> fixturesByPresetId;
};

struct PcbDesignMetric {
  std::string label;
  double value;
  std::string unit;
};

struct PcbDesignWaveformSample {
  double timeMs;
  std::map<std::string, double> signals;
};

PcbDesignParityPack parsePcbDesignParityPack(const std::string& serializedParityPack);
PcbDesignParityPack loadPcbDesignParityPack(const std::filesystem::path& parityPackPath);
std::string serializePcbDesignParityPack(const PcbDesignParityPack& parityPack);
void savePcbDesignParityPack(const PcbDesignParityPack& parityPack, const std::filesystem::path& parityPackPath);
IndexedPcbDesignParityPack indexPcbDesignParityPack(PcbDesignParityPack parityPack);
void validatePcbDesignParityPack(const PcbDesignParityPack& parityPack);
SceneGeometry buildPcbDesignSceneGeometry(
  double width,
  double height,
  const std::vector<PcbDesignScenePrimitive>& primitives
);
SceneGeometry buildPcbDesignWaveformGeometry(
  double width,
  double height,
  const PcbDesignWaveformProfile& waveform,
  const std::vector<PcbDesignWaveformSample>& samples
);
std::vector<PcbDesignMetric> calculatePcbDesignMetrics(const PcbDesignPreset& preset);
std::vector<PcbDesignWaveformSample> generatePcbDesignWaveformSamples(
  const PcbDesignPreset& preset,
  double durationMs,
  std::size_t sampleCount
);
PcbDesignPreset buildWorkingBoard(const PcbDesignPreset& preset, const std::map<std::string, double>& componentValues);

}  // namespace visual_electronics_vulkan