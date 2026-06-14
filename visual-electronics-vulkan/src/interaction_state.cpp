#include "visual_electronics_vulkan/interaction_state.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>

namespace visual_electronics_vulkan {

namespace {

constexpr double kMinimumWaveformDurationMs = 4.0;
constexpr double kMaximumWaveformDurationMs = 200.0;
constexpr std::size_t kMinimumWaveformSampleCount = 64;
constexpr std::size_t kMaximumWaveformSampleCount = 400;
constexpr double kMinimumPassiveComponentValue = 0.000001;
constexpr double kMinimumMixedSignalWaveformDurationUs = 10.0;
constexpr double kMaximumMixedSignalWaveformDurationUs = 8000.0;
constexpr std::size_t kMinimumMixedSignalWaveformSampleCount = 12;
constexpr std::size_t kMaximumMixedSignalWaveformSampleCount = 320;
constexpr double kMinimumRfWaveformDurationNs = 2.0;
constexpr double kMaximumRfWaveformDurationNs = 2000.0;
constexpr std::size_t kMinimumRfWaveformSampleCount = 8;
constexpr std::size_t kMaximumRfWaveformSampleCount = 320;
constexpr std::size_t kMinimumRfSweepSampleCount = 3;
constexpr std::size_t kMaximumRfSweepSampleCount = 241;
constexpr double kMinimumPowerWaveformDurationUs = 0.1;
constexpr double kMaximumPowerWaveformDurationUs = 20000.0;
constexpr std::size_t kMinimumPowerWaveformSampleCount = 8;
constexpr std::size_t kMaximumPowerWaveformSampleCount = 320;
constexpr double kMinimumBatteryWaveformDurationMs = 1.0;
constexpr double kMaximumBatteryWaveformDurationMs = 120000.0;
constexpr std::size_t kMinimumBatteryWaveformSampleCount = 8;
constexpr std::size_t kMaximumBatteryWaveformSampleCount = 320;
constexpr double kMinimumControlWaveformDurationMs = 1000.0;
constexpr double kMaximumControlWaveformDurationMs = 12000.0;
constexpr std::size_t kMinimumControlWaveformSampleCount = 8;
constexpr std::size_t kMaximumControlWaveformSampleCount = 320;
constexpr double kMinimumSemiconductorWaveformDurationMs = 1000.0;
constexpr double kMaximumSemiconductorWaveformDurationMs = 12000.0;
constexpr std::size_t kMinimumSemiconductorWaveformSampleCount = 8;
constexpr std::size_t kMaximumSemiconductorWaveformSampleCount = 320;
constexpr double kMinimumPcbWaveformDurationMs = 500.0;
constexpr double kMaximumPcbWaveformDurationMs = 20000.0;
constexpr std::size_t kMinimumPcbWaveformSampleCount = 5;
constexpr std::size_t kMaximumPcbWaveformSampleCount = 65;

const AnalogCircuitPreset& findPreset(const AnalogParityPack& parityPack, const std::string_view presetId) {
  const auto presetIterator = std::find_if(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [&](const AnalogCircuitPreset& preset) {
      return preset.id == presetId;
    }
  );

  if (presetIterator == parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + std::string(presetId));
  }

  return *presetIterator;
}

const MixedSignalCircuitPreset& findMixedSignalPreset(const MixedSignalParityPack& parityPack, const std::string_view presetId) {
  const auto presetIterator = std::find_if(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [&](const MixedSignalCircuitPreset& preset) {
      return preset.id == presetId;
    }
  );

  if (presetIterator == parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + std::string(presetId));
  }

  return *presetIterator;
}

const RfCircuitPreset& findRfPreset(const RfParityPack& parityPack, const std::string_view presetId) {
  const auto presetIterator = std::find_if(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [&](const RfCircuitPreset& preset) {
      return preset.id == presetId;
    }
  );

  if (presetIterator == parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + std::string(presetId));
  }

  return *presetIterator;
}

const PowerCircuitPreset& findPowerPreset(const PowerParityPack& parityPack, const std::string_view presetId) {
  const auto presetIterator = std::find_if(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [&](const PowerCircuitPreset& preset) {
      return preset.id == presetId;
    }
  );

  if (presetIterator == parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + std::string(presetId));
  }

  return *presetIterator;
}

const BatteryManagementPreset& findBatteryPreset(const BatteryParityPack& parityPack, const std::string_view presetId) {
  const auto presetIterator = std::find_if(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [&](const BatteryManagementPreset& preset) {
      return preset.id == presetId;
    }
  );

  if (presetIterator == parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + std::string(presetId));
  }

  return *presetIterator;
}

const ControlSystemsPreset& findControlPreset(const ControlSystemsParityPack& parityPack, const std::string_view presetId) {
  const auto presetIterator = std::find_if(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [&](const ControlSystemsPreset& preset) {
      return preset.id == presetId;
    }
  );

  if (presetIterator == parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + std::string(presetId));
  }

  return *presetIterator;
}

const SemiconductorMicroelectronicsPreset& findSemiconductorPreset(
  const SemiconductorMicroelectronicsParityPack& parityPack,
  const std::string_view presetId
) {
  const auto presetIterator = std::find_if(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [&](const SemiconductorMicroelectronicsPreset& preset) {
      return preset.id == presetId;
    }
  );

  if (presetIterator == parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + std::string(presetId));
  }

  return *presetIterator;
}

const PcbDesignPreset& findPcbPreset(const PcbDesignParityPack& parityPack, const std::string_view presetId) {
  const auto presetIterator = std::find_if(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [&](const PcbDesignPreset& preset) {
      return preset.id == presetId;
    }
  );

  if (presetIterator == parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + std::string(presetId));
  }

  return *presetIterator;
}

double sanitizeComponentValue(const std::string_view kind, const double value) {
  if (kind == "op-amp") {
    return value;
  }

  return std::max(value, kMinimumPassiveComponentValue);
}

std::string formatEngineeringValue(const double value, const std::string_view unit) {
  const double magnitude = std::abs(value);

  if (unit == "Ohm") {
    if (magnitude >= 1'000'000.0) {
      return std::to_string(value / 1'000'000.0).substr(0, std::to_string(value / 1'000'000.0).find('.') + 3) + " MOhm";
    }

    if (magnitude >= 1000.0) {
      return std::to_string(value / 1000.0).substr(0, std::to_string(value / 1000.0).find('.') + 3) + " kOhm";
    }

    return std::to_string(static_cast<int>(std::round(value))) + " Ohm";
  }

  if (unit == "F") {
    if (magnitude < 0.000001) {
      return std::to_string(value * 1'000'000'000.0).substr(0, std::to_string(value * 1'000'000'000.0).find('.') + 3) + " nF";
    }

    if (magnitude < 0.001) {
      return std::to_string(value * 1'000'000.0).substr(0, std::to_string(value * 1'000'000.0).find('.') + 3) + " uF";
    }

    return std::to_string(value).substr(0, std::to_string(value).find('.') + 4) + " F";
  }

  if (unit == "H") {
    if (magnitude < 1.0) {
      return std::to_string(value * 1000.0).substr(0, std::to_string(value * 1000.0).find('.') + 3) + " mH";
    }

    return std::to_string(value).substr(0, std::to_string(value).find('.') + 4) + " H";
  }

  return std::to_string(value).substr(0, std::to_string(value).find('.') + 4) + " " + std::string(unit);
}

std::string describeComponent(const AnalogComponentSpec& component) {
  if (component.kind == "op-amp" || component.unit == "stage") {
    return component.label;
  }

  return component.label + " " + formatEngineeringValue(component.value, component.unit);
}

bool hasPreset(const AnalogParityPack& parityPack, const std::string_view presetId) {
  return std::any_of(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [presetId](const AnalogCircuitPreset& preset) {
      return preset.id == presetId;
    }
  );
}

bool hasMixedSignalPreset(const MixedSignalParityPack& parityPack, const std::string_view presetId) {
  return std::any_of(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [presetId](const MixedSignalCircuitPreset& preset) {
      return preset.id == presetId;
    }
  );
}

bool hasRfPreset(const RfParityPack& parityPack, const std::string_view presetId) {
  return std::any_of(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [presetId](const RfCircuitPreset& preset) {
      return preset.id == presetId;
    }
  );
}

bool hasPowerPreset(const PowerParityPack& parityPack, const std::string_view presetId) {
  return std::any_of(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [presetId](const PowerCircuitPreset& preset) {
      return preset.id == presetId;
    }
  );
}

bool hasBatteryPreset(const BatteryParityPack& parityPack, const std::string_view presetId) {
  return std::any_of(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [presetId](const BatteryManagementPreset& preset) {
      return preset.id == presetId;
    }
  );
}

bool hasControlPreset(const ControlSystemsParityPack& parityPack, const std::string_view presetId) {
  return std::any_of(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [presetId](const ControlSystemsPreset& preset) {
      return preset.id == presetId;
    }
  );
}

bool hasSemiconductorPreset(const SemiconductorMicroelectronicsParityPack& parityPack, const std::string_view presetId) {
  return std::any_of(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [presetId](const SemiconductorMicroelectronicsPreset& preset) {
      return preset.id == presetId;
    }
  );
}

bool hasPcbPreset(const PcbDesignParityPack& parityPack, const std::string_view presetId) {
  return std::any_of(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [presetId](const PcbDesignPreset& preset) {
      return preset.id == presetId;
    }
  );
}

bool hasComponent(const AnalogCircuitPreset& preset, const std::string_view componentId) {
  return std::any_of(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const AnalogComponentSpec& component) {
      return component.id == componentId;
    }
  );
}

bool hasMixedSignalComponent(const MixedSignalCircuitPreset& preset, const std::string_view componentId) {
  return std::any_of(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const MixedSignalComponentSpec& component) {
      return component.id == componentId;
    }
  );
}

bool hasRfComponent(const RfCircuitPreset& preset, const std::string_view componentId) {
  return std::any_of(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const RfComponentSpec& component) {
      return component.id == componentId;
    }
  );
}

bool hasPowerComponent(const PowerCircuitPreset& preset, const std::string_view componentId) {
  return std::any_of(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const PowerComponentSpec& component) {
      return component.id == componentId;
    }
  );
}

bool hasBatteryComponent(const BatteryManagementPreset& preset, const std::string_view componentId) {
  return std::any_of(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const BatteryComponentSpec& component) {
      return component.id == componentId;
    }
  );
}

bool hasControlComponent(const ControlSystemsPreset& preset, const std::string_view componentId) {
  return std::any_of(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const ControlComponentSpec& component) {
      return component.id == componentId;
    }
  );
}

bool hasSemiconductorComponent(const SemiconductorMicroelectronicsPreset& preset, const std::string_view componentId) {
  return std::any_of(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const SemiconductorComponentSpec& component) {
      return component.id == componentId;
    }
  );
}

bool hasPcbComponent(const PcbDesignPreset& preset, const std::string_view componentId) {
  return std::any_of(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const PcbDesignComponentSpec& component) {
      return component.id == componentId;
    }
  );
}

std::vector<AnalogWaveformCheckpoint> buildWaveformCheckpoints(
  const std::vector<WaveformSample>& waveformSamples,
  const AnalogParityFixture* existingFixture
) {
  if (waveformSamples.empty()) {
    return {};
  }

  std::vector<int> checkpointIndices;
  checkpointIndices.reserve(existingFixture != nullptr && !existingFixture->waveformCheckpoints.empty()
    ? existingFixture->waveformCheckpoints.size()
    : 4U);

  if (existingFixture != nullptr && !existingFixture->waveformCheckpoints.empty()) {
    const auto existingSampleSpan = std::max(existingFixture->waveformSampleCount - 1, 1);
    const auto nextSampleSpan = std::max(static_cast<int>(waveformSamples.size()) - 1, 1);
    for (const auto& checkpoint : existingFixture->waveformCheckpoints) {
      const double normalizedIndex = static_cast<double>(checkpoint.sampleIndex) / static_cast<double>(existingSampleSpan);
      const int scaledIndex = static_cast<int>(std::round(normalizedIndex * static_cast<double>(nextSampleSpan)));
      checkpointIndices.push_back(std::clamp(scaledIndex, 0, static_cast<int>(waveformSamples.size()) - 1));
    }
  } else {
    checkpointIndices = {
      0,
      static_cast<int>(waveformSamples.size() / 4),
      static_cast<int>(waveformSamples.size() / 2),
      static_cast<int>(waveformSamples.size() - 1),
    };
  }

  std::sort(checkpointIndices.begin(), checkpointIndices.end());
  checkpointIndices.erase(std::unique(checkpointIndices.begin(), checkpointIndices.end()), checkpointIndices.end());

  std::vector<AnalogWaveformCheckpoint> checkpoints;
  checkpoints.reserve(checkpointIndices.size());
  for (const int sampleIndex : checkpointIndices) {
    checkpoints.push_back(AnalogWaveformCheckpoint{
      .sampleIndex = sampleIndex,
      .expectedValue = waveformSamples[static_cast<std::size_t>(sampleIndex)].value,
    });
  }

  return checkpoints;
}

AnalogParityFixture buildExportFixture(const InteractionState& state, const AnalogCircuitPreset& workingCircuit) {
  const auto fixtureIterator = std::find_if(
    state.parityPack.fixtures.begin(),
    state.parityPack.fixtures.end(),
    [&state](const AnalogParityFixture& fixture) {
      return fixture.presetId == state.activePresetId;
    }
  );

  const auto waveformSamples = generateWaveformSamples(workingCircuit, state.settings.durationMs, state.settings.sampleCount);
  return AnalogParityFixture{
    .presetId = workingCircuit.id,
    .expectedMetrics = [&workingCircuit]() {
      std::vector<AnalogMetricFixture> metrics;
      for (const auto& metric : calculateMetrics(workingCircuit)) {
        metrics.push_back(AnalogMetricFixture{
          .label = metric.label,
          .value = metric.value,
          .unit = metric.unit,
        });
      }
      return metrics;
    }(),
    .waveformSampleCount = static_cast<int>(state.settings.sampleCount),
    .waveformDurationMs = state.settings.durationMs,
    .waveformCheckpoints = buildWaveformCheckpoints(
      waveformSamples,
      fixtureIterator == state.parityPack.fixtures.end() ? nullptr : &(*fixtureIterator)
    ),
  };
}

std::vector<MixedSignalWaveformCheckpoint> buildMixedSignalWaveformCheckpoints(
  const std::vector<MixedSignalWaveformSample>& waveformSamples,
  const MixedSignalParityFixture* existingFixture
) {
  if (waveformSamples.empty()) {
    return {};
  }

  std::vector<int> checkpointIndices;
  checkpointIndices.reserve(existingFixture != nullptr && !existingFixture->waveformCheckpoints.empty()
    ? existingFixture->waveformCheckpoints.size()
    : 4U);

  if (existingFixture != nullptr && !existingFixture->waveformCheckpoints.empty()) {
    const auto existingSampleSpan = std::max(existingFixture->waveformSampleCount - 1, 1);
    const auto nextSampleSpan = std::max(static_cast<int>(waveformSamples.size()) - 1, 1);
    for (const auto& checkpoint : existingFixture->waveformCheckpoints) {
      const auto normalizedIndex = static_cast<double>(checkpoint.sampleIndex) / static_cast<double>(existingSampleSpan);
      const auto scaledIndex = static_cast<int>(std::round(normalizedIndex * static_cast<double>(nextSampleSpan)));
      checkpointIndices.push_back(std::clamp(scaledIndex, 0, static_cast<int>(waveformSamples.size()) - 1));
    }
  } else {
    checkpointIndices = {
      0,
      static_cast<int>(waveformSamples.size() / 4),
      static_cast<int>(waveformSamples.size() / 2),
      static_cast<int>(waveformSamples.size() - 1),
    };
  }

  std::sort(checkpointIndices.begin(), checkpointIndices.end());
  checkpointIndices.erase(std::unique(checkpointIndices.begin(), checkpointIndices.end()), checkpointIndices.end());

  std::vector<MixedSignalWaveformCheckpoint> checkpoints;
  checkpoints.reserve(checkpointIndices.size());
  for (const auto sampleIndex : checkpointIndices) {
    checkpoints.push_back(MixedSignalWaveformCheckpoint{
      .sampleIndex = sampleIndex,
      .expectedSignals = waveformSamples[static_cast<std::size_t>(sampleIndex)].signals,
    });
  }

  return checkpoints;
}

MixedSignalParityFixture buildMixedSignalExportFixture(
  const MixedSignalInteractionState& state,
  const MixedSignalCircuitPreset& workingCircuit
) {
  const auto fixtureIterator = std::find_if(
    state.parityPack.fixtures.begin(),
    state.parityPack.fixtures.end(),
    [&state](const MixedSignalParityFixture& fixture) {
      return fixture.presetId == state.activePresetId;
    }
  );

  const auto waveformSamples = generateWaveformSamples(workingCircuit, state.settings.durationUs, state.settings.sampleCount);
  return MixedSignalParityFixture{
    .presetId = workingCircuit.id,
    .expectedMetrics = [&workingCircuit]() {
      std::vector<MixedSignalMetricFixture> metrics;
      for (const auto& metric : calculateMetrics(workingCircuit)) {
        metrics.push_back(MixedSignalMetricFixture{
          .label = metric.label,
          .value = metric.value,
          .unit = metric.unit,
        });
      }
      return metrics;
    }(),
    .waveformSampleCount = static_cast<int>(state.settings.sampleCount),
    .waveformDurationUs = state.settings.durationUs,
    .waveformCheckpoints = buildMixedSignalWaveformCheckpoints(
      waveformSamples,
      fixtureIterator == state.parityPack.fixtures.end() ? nullptr : &(*fixtureIterator)
    ),
  };
}

std::vector<RfWaveformCheckpoint> buildRfWaveformCheckpoints(
  const std::vector<RfWaveformSample>& waveformSamples,
  const RfParityFixture* existingFixture
) {
  if (waveformSamples.empty()) {
    return {};
  }

  std::vector<int> checkpointIndices;
  checkpointIndices.reserve(existingFixture != nullptr && !existingFixture->waveformCheckpoints.empty()
    ? existingFixture->waveformCheckpoints.size()
    : 4U);

  if (existingFixture != nullptr && !existingFixture->waveformCheckpoints.empty()) {
    const auto existingSampleSpan = std::max(existingFixture->waveformSampleCount - 1, 1);
    const auto nextSampleSpan = std::max(static_cast<int>(waveformSamples.size()) - 1, 1);
    for (const auto& checkpoint : existingFixture->waveformCheckpoints) {
      const auto normalizedIndex = static_cast<double>(checkpoint.sampleIndex) / static_cast<double>(existingSampleSpan);
      const auto scaledIndex = static_cast<int>(std::round(normalizedIndex * static_cast<double>(nextSampleSpan)));
      checkpointIndices.push_back(std::clamp(scaledIndex, 0, static_cast<int>(waveformSamples.size()) - 1));
    }
  } else {
    checkpointIndices = {
      0,
      static_cast<int>(waveformSamples.size() / 4),
      static_cast<int>(waveformSamples.size() / 2),
      static_cast<int>(waveformSamples.size() - 1),
    };
  }

  std::sort(checkpointIndices.begin(), checkpointIndices.end());
  checkpointIndices.erase(std::unique(checkpointIndices.begin(), checkpointIndices.end()), checkpointIndices.end());

  std::vector<RfWaveformCheckpoint> checkpoints;
  checkpoints.reserve(checkpointIndices.size());
  for (const auto sampleIndex : checkpointIndices) {
    checkpoints.push_back(RfWaveformCheckpoint{
      .sampleIndex = sampleIndex,
      .expectedSignals = waveformSamples[static_cast<std::size_t>(sampleIndex)].signals,
    });
  }

  return checkpoints;
}

std::vector<RfSweepCheckpoint> buildRfSweepCheckpoints(
  const std::vector<RfSweepSample>& sweepSamples,
  const RfParityFixture* existingFixture
) {
  if (sweepSamples.empty()) {
    return {};
  }

  std::vector<int> checkpointIndices;
  checkpointIndices.reserve(existingFixture != nullptr && !existingFixture->sweepCheckpoints.empty()
    ? existingFixture->sweepCheckpoints.size()
    : 4U);

  if (existingFixture != nullptr && !existingFixture->sweepCheckpoints.empty()) {
    const auto existingSampleSpan = std::max(existingFixture->sweepSampleCount - 1, 1);
    const auto nextSampleSpan = std::max(static_cast<int>(sweepSamples.size()) - 1, 1);
    for (const auto& checkpoint : existingFixture->sweepCheckpoints) {
      const auto normalizedIndex = static_cast<double>(checkpoint.sampleIndex) / static_cast<double>(existingSampleSpan);
      const auto scaledIndex = static_cast<int>(std::round(normalizedIndex * static_cast<double>(nextSampleSpan)));
      checkpointIndices.push_back(std::clamp(scaledIndex, 0, static_cast<int>(sweepSamples.size()) - 1));
    }
  } else {
    checkpointIndices = {
      0,
      static_cast<int>(sweepSamples.size() / 4),
      static_cast<int>(sweepSamples.size() / 2),
      static_cast<int>(sweepSamples.size() - 1),
    };
  }

  std::sort(checkpointIndices.begin(), checkpointIndices.end());
  checkpointIndices.erase(std::unique(checkpointIndices.begin(), checkpointIndices.end()), checkpointIndices.end());

  std::vector<RfSweepCheckpoint> checkpoints;
  checkpoints.reserve(checkpointIndices.size());
  for (const auto sampleIndex : checkpointIndices) {
    checkpoints.push_back(RfSweepCheckpoint{
      .sampleIndex = sampleIndex,
      .expectedTraces = sweepSamples[static_cast<std::size_t>(sampleIndex)].traces,
    });
  }

  return checkpoints;
}

RfParityFixture buildRfExportFixture(const RfInteractionState& state, const RfCircuitPreset& workingCircuit) {
  const auto fixtureIterator = std::find_if(
    state.parityPack.fixtures.begin(),
    state.parityPack.fixtures.end(),
    [&state](const RfParityFixture& fixture) {
      return fixture.presetId == state.activePresetId;
    }
  );

  const auto waveformSamples = generateWaveformSamples(workingCircuit, state.settings.durationNs, state.settings.waveformSampleCount);
  const auto sweepSamples = generateSweepSamples(workingCircuit, state.settings.sweepSampleCount);
  return RfParityFixture{
    .presetId = workingCircuit.id,
    .expectedMetrics = [&workingCircuit]() {
      std::vector<RfMetricFixture> metrics;
      for (const auto& metric : calculateMetrics(workingCircuit)) {
        metrics.push_back(RfMetricFixture{
          .label = metric.label,
          .value = metric.value,
          .unit = metric.unit,
        });
      }
      return metrics;
    }(),
    .waveformSampleCount = static_cast<int>(state.settings.waveformSampleCount),
    .waveformDurationNs = state.settings.durationNs,
    .waveformCheckpoints = buildRfWaveformCheckpoints(
      waveformSamples,
      fixtureIterator == state.parityPack.fixtures.end() ? nullptr : &(*fixtureIterator)
    ),
    .sweepSampleCount = static_cast<int>(state.settings.sweepSampleCount),
    .sweepCheckpoints = buildRfSweepCheckpoints(
      sweepSamples,
      fixtureIterator == state.parityPack.fixtures.end() ? nullptr : &(*fixtureIterator)
    ),
  };
}

PowerParityFixture buildPowerExportFixture(const PowerInteractionState& state, const PowerCircuitPreset& workingCircuit) {
  const auto fixtureIterator = std::find_if(
    state.parityPack.fixtures.begin(),
    state.parityPack.fixtures.end(),
    [&state](const PowerParityFixture& fixture) {
      return fixture.presetId == state.activePresetId;
    }
  );

  const auto waveformSamples = generateWaveformSamples(workingCircuit, state.settings.durationUs, state.settings.sampleCount);
  std::vector<int> checkpointIndices;
  checkpointIndices.reserve(
    fixtureIterator != state.parityPack.fixtures.end() && !fixtureIterator->waveformCheckpoints.empty()
      ? fixtureIterator->waveformCheckpoints.size()
      : 4U
  );

  if (fixtureIterator != state.parityPack.fixtures.end() && !fixtureIterator->waveformCheckpoints.empty()) {
    const auto existingSampleSpan = std::max(fixtureIterator->waveformSampleCount - 1, 1);
    const auto nextSampleSpan = std::max(static_cast<int>(waveformSamples.size()) - 1, 1);
    for (const auto& checkpoint : fixtureIterator->waveformCheckpoints) {
      const auto normalizedIndex = static_cast<double>(checkpoint.sampleIndex) / static_cast<double>(existingSampleSpan);
      const auto scaledIndex = static_cast<int>(std::round(normalizedIndex * static_cast<double>(nextSampleSpan)));
      checkpointIndices.push_back(std::clamp(scaledIndex, 0, static_cast<int>(waveformSamples.size()) - 1));
    }
  } else {
    checkpointIndices = {
      0,
      static_cast<int>(waveformSamples.size() / 4),
      static_cast<int>(waveformSamples.size() / 2),
      static_cast<int>(waveformSamples.size() - 1),
    };
  }

  std::sort(checkpointIndices.begin(), checkpointIndices.end());
  checkpointIndices.erase(std::unique(checkpointIndices.begin(), checkpointIndices.end()), checkpointIndices.end());

  std::vector<PowerWaveformCheckpoint> checkpoints;
  checkpoints.reserve(checkpointIndices.size());
  for (const auto sampleIndex : checkpointIndices) {
    checkpoints.push_back(PowerWaveformCheckpoint{
      .sampleIndex = sampleIndex,
      .expectedSignals = waveformSamples[static_cast<std::size_t>(sampleIndex)].signals,
    });
  }

  return PowerParityFixture{
    .presetId = workingCircuit.id,
    .expectedMetrics = [&workingCircuit]() {
      std::vector<PowerMetricFixture> metrics;
      for (const auto& metric : calculateMetrics(workingCircuit)) {
        metrics.push_back(PowerMetricFixture{
          .label = metric.label,
          .value = metric.value,
          .unit = metric.unit,
        });
      }
      return metrics;
    }(),
    .waveformSampleCount = static_cast<int>(state.settings.sampleCount),
    .waveformDurationUs = state.settings.durationUs,
    .waveformCheckpoints = std::move(checkpoints),
  };
}

BatteryParityFixture buildBatteryExportFixture(const BatteryInteractionState& state, const BatteryManagementPreset& workingCircuit) {
  const auto fixtureIterator = std::find_if(
    state.parityPack.fixtures.begin(),
    state.parityPack.fixtures.end(),
    [&state](const BatteryParityFixture& fixture) {
      return fixture.presetId == state.activePresetId;
    }
  );

  const auto waveformSamples = generateWaveformSamples(workingCircuit, state.settings.durationMs, state.settings.sampleCount);
  std::vector<int> checkpointIndices;
  checkpointIndices.reserve(
    fixtureIterator != state.parityPack.fixtures.end() && !fixtureIterator->waveformCheckpoints.empty()
      ? fixtureIterator->waveformCheckpoints.size()
      : 4U
  );

  if (fixtureIterator != state.parityPack.fixtures.end() && !fixtureIterator->waveformCheckpoints.empty()) {
    const auto existingSampleSpan = std::max(fixtureIterator->waveformSampleCount - 1, 1);
    const auto nextSampleSpan = std::max(static_cast<int>(waveformSamples.size()) - 1, 1);
    for (const auto& checkpoint : fixtureIterator->waveformCheckpoints) {
      const auto normalizedIndex = static_cast<double>(checkpoint.sampleIndex) / static_cast<double>(existingSampleSpan);
      const auto scaledIndex = static_cast<int>(std::round(normalizedIndex * static_cast<double>(nextSampleSpan)));
      checkpointIndices.push_back(std::clamp(scaledIndex, 0, static_cast<int>(waveformSamples.size()) - 1));
    }
  } else {
    checkpointIndices = {
      0,
      static_cast<int>(waveformSamples.size() / 4),
      static_cast<int>(waveformSamples.size() / 2),
      static_cast<int>(waveformSamples.size() - 1),
    };
  }

  std::sort(checkpointIndices.begin(), checkpointIndices.end());
  checkpointIndices.erase(std::unique(checkpointIndices.begin(), checkpointIndices.end()), checkpointIndices.end());

  std::vector<BatteryWaveformCheckpoint> checkpoints;
  checkpoints.reserve(checkpointIndices.size());
  for (const auto sampleIndex : checkpointIndices) {
    checkpoints.push_back(BatteryWaveformCheckpoint{
      .sampleIndex = sampleIndex,
      .expectedSignals = waveformSamples[static_cast<std::size_t>(sampleIndex)].signals,
    });
  }

  return BatteryParityFixture{
    .presetId = workingCircuit.id,
    .expectedMetrics = [&workingCircuit]() {
      std::vector<BatteryMetricFixture> metrics;
      for (const auto& metric : calculateMetrics(workingCircuit)) {
        metrics.push_back(BatteryMetricFixture{
          .label = metric.label,
          .value = metric.value,
          .unit = metric.unit,
        });
      }
      return metrics;
    }(),
    .waveformSampleCount = static_cast<int>(state.settings.sampleCount),
    .waveformDurationMs = state.settings.durationMs,
    .waveformCheckpoints = std::move(checkpoints),
  };
}

ControlSystemsParityPack mergeControlSceneGeometry(
  const ControlSystemsParityPack& parityPack,
  const SceneGeometry& sceneGeometry,
  const SceneGeometry& waveformGeometry
) = delete;

ControlParityFixture buildControlExportFixture(const ControlInteractionState& state, const ControlSystemsPreset& workingCircuit) {
  const auto fixtureIterator = std::find_if(
    state.parityPack.fixtures.begin(),
    state.parityPack.fixtures.end(),
    [&state](const ControlParityFixture& fixture) {
      return fixture.presetId == state.activePresetId;
    }
  );

  const auto waveformSamples = generateWaveformSamples(workingCircuit, state.settings.durationMs, state.settings.sampleCount);
  std::vector<int> checkpointIndices;
  checkpointIndices.reserve(
    fixtureIterator != state.parityPack.fixtures.end() && !fixtureIterator->waveformCheckpoints.empty()
      ? fixtureIterator->waveformCheckpoints.size()
      : 4U
  );

  if (fixtureIterator != state.parityPack.fixtures.end() && !fixtureIterator->waveformCheckpoints.empty()) {
    const auto existingSampleSpan = std::max(fixtureIterator->waveformSampleCount - 1, 1);
    const auto nextSampleSpan = std::max(static_cast<int>(waveformSamples.size()) - 1, 1);
    for (const auto& checkpoint : fixtureIterator->waveformCheckpoints) {
      const auto normalizedIndex = static_cast<double>(checkpoint.sampleIndex) / static_cast<double>(existingSampleSpan);
      const auto scaledIndex = static_cast<int>(std::round(normalizedIndex * static_cast<double>(nextSampleSpan)));
      checkpointIndices.push_back(std::clamp(scaledIndex, 0, static_cast<int>(waveformSamples.size()) - 1));
    }
  } else {
    checkpointIndices = {
      0,
      static_cast<int>(waveformSamples.size() / 4),
      static_cast<int>(waveformSamples.size() / 2),
      static_cast<int>(waveformSamples.size() - 1),
    };
  }

  std::sort(checkpointIndices.begin(), checkpointIndices.end());
  checkpointIndices.erase(std::unique(checkpointIndices.begin(), checkpointIndices.end()), checkpointIndices.end());

  std::vector<ControlWaveformCheckpoint> checkpoints;
  checkpoints.reserve(checkpointIndices.size());
  for (const auto sampleIndex : checkpointIndices) {
    checkpoints.push_back(ControlWaveformCheckpoint{
      .sampleIndex = sampleIndex,
      .expectedSignals = waveformSamples[static_cast<std::size_t>(sampleIndex)].signals,
    });
  }

  return ControlParityFixture{
    .presetId = workingCircuit.id,
    .waveformDurationMs = state.settings.durationMs,
    .waveformSampleCount = static_cast<int>(state.settings.sampleCount),
    .expectedMetrics = [&workingCircuit]() {
      std::vector<ControlMetricFixture> metrics;
      for (const auto& metric : calculateMetrics(workingCircuit)) {
        metrics.push_back(ControlMetricFixture{
          .label = metric.label,
          .value = metric.value,
          .unit = metric.unit,
        });
      }
      return metrics;
    }(),
    .waveformCheckpoints = std::move(checkpoints),
  };
}

SemiconductorParityFixture buildSemiconductorExportFixture(
  const SemiconductorInteractionState& state,
  const SemiconductorMicroelectronicsPreset& workingCircuit
) {
  const auto fixtureIterator = std::find_if(
    state.parityPack.fixtures.begin(),
    state.parityPack.fixtures.end(),
    [&state](const SemiconductorParityFixture& fixture) {
      return fixture.presetId == state.activePresetId;
    }
  );

  const auto waveformSamples = generateWaveformSamples(workingCircuit, state.settings.durationMs, state.settings.sampleCount);

  std::vector<int> checkpointIndices;
  checkpointIndices.reserve(
    fixtureIterator != state.parityPack.fixtures.end() && !fixtureIterator->waveformCheckpoints.empty()
      ? fixtureIterator->waveformCheckpoints.size()
      : 4U
  );

  if (fixtureIterator != state.parityPack.fixtures.end() && !fixtureIterator->waveformCheckpoints.empty()) {
    const auto existingSampleSpan = std::max(fixtureIterator->waveformSampleCount - 1, 1);
    const auto nextSampleSpan = std::max(static_cast<int>(waveformSamples.size()) - 1, 1);
    for (const auto& checkpoint : fixtureIterator->waveformCheckpoints) {
      const auto normalizedIndex = static_cast<double>(checkpoint.sampleIndex) / static_cast<double>(existingSampleSpan);
      const auto scaledIndex = static_cast<int>(std::round(normalizedIndex * static_cast<double>(nextSampleSpan)));
      checkpointIndices.push_back(std::clamp(scaledIndex, 0, static_cast<int>(waveformSamples.size()) - 1));
    }
  } else {
    checkpointIndices = {
      0,
      static_cast<int>(waveformSamples.size() / 4),
      static_cast<int>(waveformSamples.size() / 2),
      static_cast<int>(waveformSamples.size() - 1),
    };
  }

  std::sort(checkpointIndices.begin(), checkpointIndices.end());
  checkpointIndices.erase(std::unique(checkpointIndices.begin(), checkpointIndices.end()), checkpointIndices.end());

  std::vector<SemiconductorWaveformCheckpoint> checkpoints;
  checkpoints.reserve(checkpointIndices.size());
  for (const auto sampleIndex : checkpointIndices) {
    checkpoints.push_back(SemiconductorWaveformCheckpoint{
      .sampleIndex = sampleIndex,
      .expectedSignals = waveformSamples[static_cast<std::size_t>(sampleIndex)].signals,
    });
  }

  return SemiconductorParityFixture{
    .presetId = workingCircuit.id,
    .waveformDurationMs = state.settings.durationMs,
    .waveformSampleCount = static_cast<int>(state.settings.sampleCount),
    .expectedMetrics = [&workingCircuit]() {
      std::vector<SemiconductorMetricFixture> metrics;
      for (const auto& metric : calculateMetrics(workingCircuit)) {
        metrics.push_back(SemiconductorMetricFixture{
          .label = metric.label,
          .value = metric.value,
          .unit = metric.unit,
        });
      }
      return metrics;
    }(),
    .waveformCheckpoints = std::move(checkpoints),
  };
}

}  // namespace

InteractionState createInteractionState(AnalogParityPack parityPack, std::string activePresetId) {
  validateAnalogParityPack(parityPack);
  if (parityPack.presets.empty()) {
    throw std::invalid_argument("Interaction state requires at least one preset.");
  }

  if (activePresetId.empty()) {
    activePresetId = parityPack.presets.front().id;
  }

  const auto& selectedPreset = findPreset(parityPack, activePresetId);
  const std::string selectedComponentId = selectedPreset.components.empty()
    ? std::string{}
    : selectedPreset.components.front().id;

  return InteractionState{
    .parityPack = std::move(parityPack),
    .activePresetId = std::move(activePresetId),
    .selectedComponentId = selectedComponentId,
    .componentOverrides = {},
    .settings = InteractionSettings{18.0, 160},
  };
}

void selectInteractionPreset(InteractionState& state, const std::string_view presetId) {
  const auto& preset = findPreset(state.parityPack, presetId);
  state.activePresetId = std::string(presetId);
  state.selectedComponentId = preset.components.front().id;
  state.componentOverrides.clear();
}

void selectInteractionComponent(InteractionState& state, const std::string_view componentId) {
  const auto& preset = findPreset(state.parityPack, state.activePresetId);
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const AnalogComponentSpec& component) {
      return component.id == componentId;
    }
  );

  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown component id: " + std::string(componentId));
  }

  state.selectedComponentId = std::string(componentId);
}

void setComponentOverride(InteractionState& state, const std::string_view componentId, const double value) {
  state.componentOverrides[std::string(componentId)] = value;
}

void clearComponentOverride(InteractionState& state, const std::string_view componentId) {
  state.componentOverrides.erase(std::string(componentId));
}

void setWaveformSettings(InteractionState& state, const double durationMs, const std::size_t sampleCount) {
  state.settings.durationMs = std::clamp(durationMs, kMinimumWaveformDurationMs, kMaximumWaveformDurationMs);
  state.settings.sampleCount = std::clamp(sampleCount, kMinimumWaveformSampleCount, kMaximumWaveformSampleCount);
}

void replaceInteractionParityPack(InteractionState& state, AnalogParityPack parityPack) {
  const auto preservedSettings = state.settings;
  const auto preferredPresetId = hasPreset(parityPack, state.activePresetId) ? state.activePresetId : std::string{};
  const auto preferredComponentId = state.selectedComponentId;

  state = createInteractionState(std::move(parityPack), preferredPresetId);
  state.settings = preservedSettings;

  const auto& activePreset = findPreset(state.parityPack, state.activePresetId);
  if (!preferredComponentId.empty() && hasComponent(activePreset, preferredComponentId)) {
    state.selectedComponentId = preferredComponentId;
  }
}

const AnalogComponentSpec& getSelectedInteractionComponent(const InteractionState& state) {
  const auto& preset = findPreset(state.parityPack, state.activePresetId);
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [&state](const AnalogComponentSpec& component) {
      return component.id == state.selectedComponentId;
    }
  );

  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown selected component id: " + state.selectedComponentId);
  }

  return *componentIterator;
}

double effectiveComponentValue(const InteractionState& state, const std::string_view componentId) {
  const auto overrideIterator = state.componentOverrides.find(std::string(componentId));
  if (overrideIterator != state.componentOverrides.end() && !std::isnan(overrideIterator->second)) {
    return overrideIterator->second;
  }

  const auto& preset = findPreset(state.parityPack, state.activePresetId);
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const AnalogComponentSpec& component) {
      return component.id == componentId;
    }
  );

  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown component id: " + std::string(componentId));
  }

  return componentIterator->value;
}

AnalogParityPack buildExportParityPack(const InteractionState& state) {
  auto exportedParityPack = state.parityPack;
  const auto presetIterator = std::find_if(
    exportedParityPack.presets.begin(),
    exportedParityPack.presets.end(),
    [&state](const AnalogCircuitPreset& preset) {
      return preset.id == state.activePresetId;
    }
  );

  if (presetIterator == exportedParityPack.presets.end()) {
    throw std::invalid_argument("Unknown active preset id: " + state.activePresetId);
  }

  auto workingCircuit = buildWorkingCircuit(*presetIterator, state.componentOverrides);
  *presetIterator = workingCircuit;

  const auto fixtureIterator = std::find_if(
    exportedParityPack.fixtures.begin(),
    exportedParityPack.fixtures.end(),
    [&state](const AnalogParityFixture& fixture) {
      return fixture.presetId == state.activePresetId;
    }
  );

  auto updatedFixture = buildExportFixture(state, workingCircuit);
  if (fixtureIterator == exportedParityPack.fixtures.end()) {
    exportedParityPack.fixtures.push_back(std::move(updatedFixture));
  } else {
    *fixtureIterator = std::move(updatedFixture);
  }

  validateAnalogParityPack(exportedParityPack);
  return exportedParityPack;
}

AnalogCircuitPreset buildWorkingCircuit(
  const AnalogCircuitPreset& preset,
  const std::map<std::string, double>& componentOverrides
) {
  auto components = preset.components;
  for (auto& component : components) {
    const auto overrideIterator = componentOverrides.find(component.id);
    if (overrideIterator == componentOverrides.end() || std::isnan(overrideIterator->second)) {
      continue;
    }

    component.value = sanitizeComponentValue(component.kind, overrideIterator->second);
  }

  std::map<std::string, AnalogComponentSpec> componentMap;
  for (const auto& component : components) {
    componentMap.emplace(component.id, component);
  }

  auto scene = preset.scene;
  for (auto& primitive : scene) {
    if (primitive.componentId.empty()) {
      continue;
    }

    const auto componentIterator = componentMap.find(primitive.componentId);
    if (componentIterator == componentMap.end()) {
      continue;
    }

    primitive.label = describeComponent(componentIterator->second);
  }

  return AnalogCircuitPreset{
    .id = preset.id,
    .title = preset.title,
    .summary = preset.summary,
    .usageFrequency = preset.usageFrequency,
    .analysisFocus = preset.analysisFocus,
    .components = std::move(components),
    .scene = std::move(scene),
    .learningGoals = preset.learningGoals,
    .waveform = preset.waveform,
  };
}

InteractionSnapshot buildInteractionSnapshot(const InteractionState& state, const double width, const double height) {
  const auto& selectedPreset = findPreset(state.parityPack, state.activePresetId);
  auto workingCircuit = buildWorkingCircuit(selectedPreset, state.componentOverrides);

  return InteractionSnapshot{
    .selectedPreset = selectedPreset,
    .workingCircuit = workingCircuit,
    .metrics = calculateMetrics(workingCircuit),
    .waveformSamples = generateWaveformSamples(workingCircuit, state.settings.durationMs, state.settings.sampleCount),
    .sceneGeometry = buildSceneGeometry(width, height, workingCircuit.scene),
  };
}

MixedSignalInteractionState createMixedSignalInteractionState(MixedSignalParityPack parityPack, std::string activePresetId) {
  validateMixedSignalParityPack(parityPack);
  if (parityPack.presets.empty()) {
    throw std::invalid_argument("Interaction state requires at least one preset.");
  }

  if (activePresetId.empty()) {
    activePresetId = parityPack.presets.front().id;
  }

  const auto& selectedPreset = findMixedSignalPreset(parityPack, activePresetId);
  const auto selectedComponentId = selectedPreset.components.empty() ? std::string{} : selectedPreset.components.front().id;

  return MixedSignalInteractionState{
    .parityPack = std::move(parityPack),
    .activePresetId = std::move(activePresetId),
    .selectedComponentId = selectedComponentId,
    .componentOverrides = {},
    .settings = MixedSignalInteractionSettings{80.0, 48},
  };
}

void selectMixedSignalInteractionPreset(MixedSignalInteractionState& state, const std::string_view presetId) {
  const auto& preset = findMixedSignalPreset(state.parityPack, presetId);
  state.activePresetId = std::string(presetId);
  state.selectedComponentId = preset.components.empty() ? std::string{} : preset.components.front().id;
  state.componentOverrides.clear();
}

void selectMixedSignalInteractionComponent(MixedSignalInteractionState& state, const std::string_view componentId) {
  const auto& preset = findMixedSignalPreset(state.parityPack, state.activePresetId);
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const MixedSignalComponentSpec& component) {
      return component.id == componentId;
    }
  );

  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown component id: " + std::string(componentId));
  }

  state.selectedComponentId = std::string(componentId);
}

void setMixedSignalComponentOverride(MixedSignalInteractionState& state, const std::string_view componentId, const double value) {
  state.componentOverrides[std::string(componentId)] = value;
}

void clearMixedSignalComponentOverride(MixedSignalInteractionState& state, const std::string_view componentId) {
  state.componentOverrides.erase(std::string(componentId));
}

void setMixedSignalWaveformSettings(MixedSignalInteractionState& state, const double durationUs, const std::size_t sampleCount) {
  state.settings.durationUs = std::clamp(durationUs, kMinimumMixedSignalWaveformDurationUs, kMaximumMixedSignalWaveformDurationUs);
  state.settings.sampleCount = std::clamp(sampleCount, kMinimumMixedSignalWaveformSampleCount, kMaximumMixedSignalWaveformSampleCount);
}

void replaceMixedSignalInteractionParityPack(MixedSignalInteractionState& state, MixedSignalParityPack parityPack) {
  const auto preservedSettings = state.settings;
  const auto preferredPresetId = hasMixedSignalPreset(parityPack, state.activePresetId) ? state.activePresetId : std::string{};
  const auto preferredComponentId = state.selectedComponentId;

  state = createMixedSignalInteractionState(std::move(parityPack), preferredPresetId);
  state.settings = preservedSettings;

  const auto& activePreset = findMixedSignalPreset(state.parityPack, state.activePresetId);
  if (!preferredComponentId.empty() && hasMixedSignalComponent(activePreset, preferredComponentId)) {
    state.selectedComponentId = preferredComponentId;
  }
}

const MixedSignalComponentSpec& getSelectedMixedSignalInteractionComponent(const MixedSignalInteractionState& state) {
  const auto& preset = findMixedSignalPreset(state.parityPack, state.activePresetId);
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [&state](const MixedSignalComponentSpec& component) {
      return component.id == state.selectedComponentId;
    }
  );

  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown selected component id: " + state.selectedComponentId);
  }

  return *componentIterator;
}

double effectiveMixedSignalComponentValue(const MixedSignalInteractionState& state, const std::string_view componentId) {
  const auto overrideIterator = state.componentOverrides.find(std::string(componentId));
  if (overrideIterator != state.componentOverrides.end() && !std::isnan(overrideIterator->second)) {
    return overrideIterator->second;
  }

  const auto& preset = findMixedSignalPreset(state.parityPack, state.activePresetId);
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const MixedSignalComponentSpec& component) {
      return component.id == componentId;
    }
  );

  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown component id: " + std::string(componentId));
  }

  return componentIterator->value;
}

MixedSignalParityPack buildMixedSignalExportParityPack(const MixedSignalInteractionState& state) {
  auto exportedParityPack = state.parityPack;
  const auto presetIterator = std::find_if(
    exportedParityPack.presets.begin(),
    exportedParityPack.presets.end(),
    [&state](const MixedSignalCircuitPreset& preset) {
      return preset.id == state.activePresetId;
    }
  );

  if (presetIterator == exportedParityPack.presets.end()) {
    throw std::invalid_argument("Unknown active preset id: " + state.activePresetId);
  }

  auto workingCircuit = buildWorkingCircuit(*presetIterator, state.componentOverrides);
  *presetIterator = workingCircuit;

  const auto fixtureIterator = std::find_if(
    exportedParityPack.fixtures.begin(),
    exportedParityPack.fixtures.end(),
    [&state](const MixedSignalParityFixture& fixture) {
      return fixture.presetId == state.activePresetId;
    }
  );

  auto updatedFixture = buildMixedSignalExportFixture(state, workingCircuit);
  if (fixtureIterator == exportedParityPack.fixtures.end()) {
    exportedParityPack.fixtures.push_back(std::move(updatedFixture));
  } else {
    *fixtureIterator = std::move(updatedFixture);
  }

  validateMixedSignalParityPack(exportedParityPack);
  return exportedParityPack;
}

MixedSignalInteractionSnapshot buildMixedSignalInteractionSnapshot(const MixedSignalInteractionState& state) {
  const auto& selectedPreset = findMixedSignalPreset(state.parityPack, state.activePresetId);
  auto workingCircuit = buildWorkingCircuit(selectedPreset, state.componentOverrides);

  return MixedSignalInteractionSnapshot{
    .selectedPreset = selectedPreset,
    .workingCircuit = workingCircuit,
    .metrics = calculateMetrics(workingCircuit),
    .waveformSamples = generateWaveformSamples(workingCircuit, state.settings.durationUs, state.settings.sampleCount),
  };
}

RfInteractionState createRfInteractionState(RfParityPack parityPack, std::string activePresetId) {
  validateRfParityPack(parityPack);
  if (parityPack.presets.empty()) {
    throw std::invalid_argument("Interaction state requires at least one preset.");
  }

  if (activePresetId.empty()) {
    activePresetId = parityPack.presets.front().id;
  }

  const auto& selectedPreset = findRfPreset(parityPack, activePresetId);
  const auto selectedComponentId = selectedPreset.components.empty() ? std::string{} : selectedPreset.components.front().id;

  return RfInteractionState{
    .parityPack = std::move(parityPack),
    .activePresetId = std::move(activePresetId),
    .selectedComponentId = selectedComponentId,
    .componentOverrides = {},
    .settings = RfInteractionSettings{12.0, 48U, 41U},
  };
}

void selectRfInteractionPreset(RfInteractionState& state, const std::string_view presetId) {
  const auto& preset = findRfPreset(state.parityPack, presetId);
  state.activePresetId = std::string(presetId);
  state.selectedComponentId = preset.components.empty() ? std::string{} : preset.components.front().id;
  state.componentOverrides.clear();
}

void selectRfInteractionComponent(RfInteractionState& state, const std::string_view componentId) {
  const auto& preset = findRfPreset(state.parityPack, state.activePresetId);
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const RfComponentSpec& component) {
      return component.id == componentId;
    }
  );

  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown component id: " + std::string(componentId));
  }

  state.selectedComponentId = std::string(componentId);
}

void setRfComponentOverride(RfInteractionState& state, const std::string_view componentId, const double value) {
  state.componentOverrides[std::string(componentId)] = value;
}

void clearRfComponentOverride(RfInteractionState& state, const std::string_view componentId) {
  state.componentOverrides.erase(std::string(componentId));
}

void setRfAnalysisSettings(
  RfInteractionState& state,
  const double durationNs,
  const std::size_t waveformSampleCount,
  const std::size_t sweepSampleCount
) {
  state.settings.durationNs = std::clamp(durationNs, kMinimumRfWaveformDurationNs, kMaximumRfWaveformDurationNs);
  state.settings.waveformSampleCount = std::clamp(waveformSampleCount, kMinimumRfWaveformSampleCount, kMaximumRfWaveformSampleCount);
  state.settings.sweepSampleCount = std::clamp(sweepSampleCount, kMinimumRfSweepSampleCount, kMaximumRfSweepSampleCount);
}

void replaceRfInteractionParityPack(RfInteractionState& state, RfParityPack parityPack) {
  const auto preservedSettings = state.settings;
  const auto preferredPresetId = hasRfPreset(parityPack, state.activePresetId) ? state.activePresetId : std::string{};
  const auto preferredComponentId = state.selectedComponentId;

  state = createRfInteractionState(std::move(parityPack), preferredPresetId);
  state.settings = preservedSettings;

  const auto& activePreset = findRfPreset(state.parityPack, state.activePresetId);
  if (!preferredComponentId.empty() && hasRfComponent(activePreset, preferredComponentId)) {
    state.selectedComponentId = preferredComponentId;
  }
}

const RfComponentSpec& getSelectedRfInteractionComponent(const RfInteractionState& state) {
  const auto& preset = findRfPreset(state.parityPack, state.activePresetId);
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [&state](const RfComponentSpec& component) {
      return component.id == state.selectedComponentId;
    }
  );

  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown selected component id: " + state.selectedComponentId);
  }

  return *componentIterator;
}

double effectiveRfComponentValue(const RfInteractionState& state, const std::string_view componentId) {
  const auto overrideIterator = state.componentOverrides.find(std::string(componentId));
  if (overrideIterator != state.componentOverrides.end() && !std::isnan(overrideIterator->second)) {
    return overrideIterator->second;
  }

  const auto& preset = findRfPreset(state.parityPack, state.activePresetId);
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const RfComponentSpec& component) {
      return component.id == componentId;
    }
  );

  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown component id: " + std::string(componentId));
  }

  return componentIterator->value;
}

RfParityPack buildRfExportParityPack(const RfInteractionState& state) {
  auto exportedParityPack = state.parityPack;
  const auto presetIterator = std::find_if(
    exportedParityPack.presets.begin(),
    exportedParityPack.presets.end(),
    [&state](const RfCircuitPreset& preset) {
      return preset.id == state.activePresetId;
    }
  );

  if (presetIterator == exportedParityPack.presets.end()) {
    throw std::invalid_argument("Unknown active preset id: " + state.activePresetId);
  }

  auto workingCircuit = buildWorkingCircuit(*presetIterator, state.componentOverrides);
  *presetIterator = workingCircuit;

  const auto fixtureIterator = std::find_if(
    exportedParityPack.fixtures.begin(),
    exportedParityPack.fixtures.end(),
    [&state](const RfParityFixture& fixture) {
      return fixture.presetId == state.activePresetId;
    }
  );

  auto updatedFixture = buildRfExportFixture(state, workingCircuit);
  if (fixtureIterator == exportedParityPack.fixtures.end()) {
    exportedParityPack.fixtures.push_back(std::move(updatedFixture));
  } else {
    *fixtureIterator = std::move(updatedFixture);
  }

  validateRfParityPack(exportedParityPack);
  return exportedParityPack;
}

RfInteractionSnapshot buildRfInteractionSnapshot(const RfInteractionState& state) {
  const auto& selectedPreset = findRfPreset(state.parityPack, state.activePresetId);
  auto workingCircuit = buildWorkingCircuit(selectedPreset, state.componentOverrides);

  return RfInteractionSnapshot{
    .selectedPreset = selectedPreset,
    .workingCircuit = workingCircuit,
    .metrics = calculateMetrics(workingCircuit),
    .waveformSamples = generateWaveformSamples(workingCircuit, state.settings.durationNs, state.settings.waveformSampleCount),
    .sweepSamples = generateSweepSamples(workingCircuit, state.settings.sweepSampleCount),
  };
}

PowerInteractionState createPowerInteractionState(PowerParityPack parityPack, std::string activePresetId) {
  validatePowerParityPack(parityPack);
  if (parityPack.presets.empty()) {
    throw std::invalid_argument("Interaction state requires at least one preset.");
  }

  if (activePresetId.empty()) {
    activePresetId = parityPack.presets.front().id;
  }

  const auto& selectedPreset = findPowerPreset(parityPack, activePresetId);
  const auto selectedComponentId = selectedPreset.components.empty() ? std::string{} : selectedPreset.components.front().id;

  return PowerInteractionState{
    .parityPack = std::move(parityPack),
    .activePresetId = std::move(activePresetId),
    .selectedComponentId = selectedComponentId,
    .componentOverrides = {},
    .settings = PowerInteractionSettings{10.0, 48U},
  };
}

void selectPowerInteractionPreset(PowerInteractionState& state, const std::string_view presetId) {
  const auto& preset = findPowerPreset(state.parityPack, presetId);
  state.activePresetId = std::string(presetId);
  state.selectedComponentId = preset.components.empty() ? std::string{} : preset.components.front().id;
  state.componentOverrides.clear();
}

void selectPowerInteractionComponent(PowerInteractionState& state, const std::string_view componentId) {
  const auto& preset = findPowerPreset(state.parityPack, state.activePresetId);
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const PowerComponentSpec& component) {
      return component.id == componentId;
    }
  );

  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown component id: " + std::string(componentId));
  }

  state.selectedComponentId = std::string(componentId);
}

void setPowerComponentOverride(PowerInteractionState& state, const std::string_view componentId, const double value) {
  state.componentOverrides[std::string(componentId)] = value;
}

void clearPowerComponentOverride(PowerInteractionState& state, const std::string_view componentId) {
  state.componentOverrides.erase(std::string(componentId));
}

void setPowerWaveformSettings(PowerInteractionState& state, const double durationUs, const std::size_t sampleCount) {
  state.settings.durationUs = std::clamp(durationUs, kMinimumPowerWaveformDurationUs, kMaximumPowerWaveformDurationUs);
  state.settings.sampleCount = std::clamp(sampleCount, kMinimumPowerWaveformSampleCount, kMaximumPowerWaveformSampleCount);
}

void replacePowerInteractionParityPack(PowerInteractionState& state, PowerParityPack parityPack) {
  const auto preservedSettings = state.settings;
  const auto preferredPresetId = hasPowerPreset(parityPack, state.activePresetId) ? state.activePresetId : std::string{};
  const auto preferredComponentId = state.selectedComponentId;

  state = createPowerInteractionState(std::move(parityPack), preferredPresetId);
  state.settings = preservedSettings;

  const auto& activePreset = findPowerPreset(state.parityPack, state.activePresetId);
  if (!preferredComponentId.empty() && hasPowerComponent(activePreset, preferredComponentId)) {
    state.selectedComponentId = preferredComponentId;
  }
}

const PowerComponentSpec& getSelectedPowerInteractionComponent(const PowerInteractionState& state) {
  const auto& preset = findPowerPreset(state.parityPack, state.activePresetId);
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [&state](const PowerComponentSpec& component) {
      return component.id == state.selectedComponentId;
    }
  );

  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown selected component id: " + state.selectedComponentId);
  }

  return *componentIterator;
}

double effectivePowerComponentValue(const PowerInteractionState& state, const std::string_view componentId) {
  const auto overrideIterator = state.componentOverrides.find(std::string(componentId));
  if (overrideIterator != state.componentOverrides.end() && !std::isnan(overrideIterator->second)) {
    return overrideIterator->second;
  }

  const auto& preset = findPowerPreset(state.parityPack, state.activePresetId);
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const PowerComponentSpec& component) {
      return component.id == componentId;
    }
  );

  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown component id: " + std::string(componentId));
  }

  return componentIterator->value;
}

PowerParityPack buildPowerExportParityPack(const PowerInteractionState& state) {
  auto exportedParityPack = state.parityPack;
  const auto presetIterator = std::find_if(
    exportedParityPack.presets.begin(),
    exportedParityPack.presets.end(),
    [&state](const PowerCircuitPreset& preset) {
      return preset.id == state.activePresetId;
    }
  );

  if (presetIterator == exportedParityPack.presets.end()) {
    throw std::invalid_argument("Unknown active preset id: " + state.activePresetId);
  }

  auto workingCircuit = buildWorkingCircuit(*presetIterator, state.componentOverrides);
  *presetIterator = workingCircuit;

  const auto fixtureIterator = std::find_if(
    exportedParityPack.fixtures.begin(),
    exportedParityPack.fixtures.end(),
    [&state](const PowerParityFixture& fixture) {
      return fixture.presetId == state.activePresetId;
    }
  );

  auto updatedFixture = buildPowerExportFixture(state, workingCircuit);
  if (fixtureIterator == exportedParityPack.fixtures.end()) {
    exportedParityPack.fixtures.push_back(std::move(updatedFixture));
  } else {
    *fixtureIterator = std::move(updatedFixture);
  }

  validatePowerParityPack(exportedParityPack);
  return exportedParityPack;
}

PowerInteractionSnapshot buildPowerInteractionSnapshot(const PowerInteractionState& state) {
  const auto& selectedPreset = findPowerPreset(state.parityPack, state.activePresetId);
  auto workingCircuit = buildWorkingCircuit(selectedPreset, state.componentOverrides);

  return PowerInteractionSnapshot{
    .selectedPreset = selectedPreset,
    .workingCircuit = workingCircuit,
    .metrics = calculateMetrics(workingCircuit),
    .waveformSamples = generateWaveformSamples(workingCircuit, state.settings.durationUs, state.settings.sampleCount),
  };
}

BatteryInteractionState createBatteryInteractionState(BatteryParityPack parityPack, std::string activePresetId) {
  validateBatteryParityPack(parityPack);
  if (parityPack.presets.empty()) {
    throw std::invalid_argument("Interaction state requires at least one preset.");
  }

  if (activePresetId.empty()) {
    activePresetId = parityPack.presets.front().id;
  }

  const auto& selectedPreset = findBatteryPreset(parityPack, activePresetId);
  const auto selectedComponentId = selectedPreset.components.empty() ? std::string{} : selectedPreset.components.front().id;

  return BatteryInteractionState{
    .parityPack = std::move(parityPack),
    .activePresetId = std::move(activePresetId),
    .selectedComponentId = selectedComponentId,
    .componentOverrides = {},
    .settings = BatteryInteractionSettings{40.0, 48U},
  };
}

void selectBatteryInteractionPreset(BatteryInteractionState& state, const std::string_view presetId) {
  const auto& preset = findBatteryPreset(state.parityPack, presetId);
  state.activePresetId = std::string(presetId);
  state.selectedComponentId = preset.components.empty() ? std::string{} : preset.components.front().id;
  state.componentOverrides.clear();
}

void selectBatteryInteractionComponent(BatteryInteractionState& state, const std::string_view componentId) {
  const auto& preset = findBatteryPreset(state.parityPack, state.activePresetId);
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const BatteryComponentSpec& component) {
      return component.id == componentId;
    }
  );

  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown component id: " + std::string(componentId));
  }

  state.selectedComponentId = std::string(componentId);
}

void setBatteryComponentOverride(BatteryInteractionState& state, const std::string_view componentId, const double value) {
  state.componentOverrides[std::string(componentId)] = value;
}

void clearBatteryComponentOverride(BatteryInteractionState& state, const std::string_view componentId) {
  state.componentOverrides.erase(std::string(componentId));
}

void setBatteryWaveformSettings(BatteryInteractionState& state, const double durationMs, const std::size_t sampleCount) {
  state.settings.durationMs = std::clamp(durationMs, kMinimumBatteryWaveformDurationMs, kMaximumBatteryWaveformDurationMs);
  state.settings.sampleCount = std::clamp(sampleCount, kMinimumBatteryWaveformSampleCount, kMaximumBatteryWaveformSampleCount);
}

void replaceBatteryInteractionParityPack(BatteryInteractionState& state, BatteryParityPack parityPack) {
  const auto preservedSettings = state.settings;
  const auto preferredPresetId = hasBatteryPreset(parityPack, state.activePresetId) ? state.activePresetId : std::string{};
  const auto preferredComponentId = state.selectedComponentId;

  state = createBatteryInteractionState(std::move(parityPack), preferredPresetId);
  state.settings = preservedSettings;

  const auto& activePreset = findBatteryPreset(state.parityPack, state.activePresetId);
  if (!preferredComponentId.empty() && hasBatteryComponent(activePreset, preferredComponentId)) {
    state.selectedComponentId = preferredComponentId;
  }
}

const BatteryComponentSpec& getSelectedBatteryInteractionComponent(const BatteryInteractionState& state) {
  const auto& preset = findBatteryPreset(state.parityPack, state.activePresetId);
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [&state](const BatteryComponentSpec& component) {
      return component.id == state.selectedComponentId;
    }
  );

  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown selected component id: " + state.selectedComponentId);
  }

  return *componentIterator;
}

double effectiveBatteryComponentValue(const BatteryInteractionState& state, const std::string_view componentId) {
  const auto overrideIterator = state.componentOverrides.find(std::string(componentId));
  if (overrideIterator != state.componentOverrides.end() && !std::isnan(overrideIterator->second)) {
    return overrideIterator->second;
  }

  const auto& preset = findBatteryPreset(state.parityPack, state.activePresetId);
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const BatteryComponentSpec& component) {
      return component.id == componentId;
    }
  );

  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown component id: " + std::string(componentId));
  }

  return componentIterator->value;
}

BatteryParityPack buildBatteryExportParityPack(const BatteryInteractionState& state) {
  auto exportedParityPack = state.parityPack;
  const auto presetIterator = std::find_if(
    exportedParityPack.presets.begin(),
    exportedParityPack.presets.end(),
    [&state](const BatteryManagementPreset& preset) {
      return preset.id == state.activePresetId;
    }
  );

  if (presetIterator == exportedParityPack.presets.end()) {
    throw std::invalid_argument("Unknown active preset id: " + state.activePresetId);
  }

  auto workingCircuit = buildWorkingCircuit(*presetIterator, state.componentOverrides);
  *presetIterator = workingCircuit;

  const auto fixtureIterator = std::find_if(
    exportedParityPack.fixtures.begin(),
    exportedParityPack.fixtures.end(),
    [&state](const BatteryParityFixture& fixture) {
      return fixture.presetId == state.activePresetId;
    }
  );

  auto updatedFixture = buildBatteryExportFixture(state, workingCircuit);
  if (fixtureIterator == exportedParityPack.fixtures.end()) {
    exportedParityPack.fixtures.push_back(std::move(updatedFixture));
  } else {
    *fixtureIterator = std::move(updatedFixture);
  }

  validateBatteryParityPack(exportedParityPack);
  return exportedParityPack;
}

BatteryInteractionSnapshot buildBatteryInteractionSnapshot(const BatteryInteractionState& state) {
  const auto& selectedPreset = findBatteryPreset(state.parityPack, state.activePresetId);
  auto workingCircuit = buildWorkingCircuit(selectedPreset, state.componentOverrides);

  return BatteryInteractionSnapshot{
    .selectedPreset = selectedPreset,
    .workingCircuit = workingCircuit,
    .metrics = calculateMetrics(workingCircuit),
    .waveformSamples = generateWaveformSamples(workingCircuit, state.settings.durationMs, state.settings.sampleCount),
  };
}

ControlInteractionState createControlInteractionState(ControlSystemsParityPack parityPack, std::string activePresetId) {
  validateControlSystemsParityPack(parityPack);
  if (parityPack.presets.empty()) {
    throw std::invalid_argument("Interaction state requires at least one preset.");
  }

  if (activePresetId.empty()) {
    activePresetId = parityPack.presets.front().id;
  }

  const auto& selectedPreset = findControlPreset(parityPack, activePresetId);
  const auto selectedComponentId = selectedPreset.components.empty() ? std::string{} : selectedPreset.components.front().id;

  return ControlInteractionState{
    .parityPack = std::move(parityPack),
    .activePresetId = std::move(activePresetId),
    .selectedComponentId = selectedComponentId,
    .componentOverrides = {},
    .settings = ControlInteractionSettings{6000.0, 48U},
  };
}

void selectControlInteractionPreset(ControlInteractionState& state, const std::string_view presetId) {
  const auto& preset = findControlPreset(state.parityPack, presetId);
  state.activePresetId = std::string(presetId);
  state.selectedComponentId = preset.components.empty() ? std::string{} : preset.components.front().id;
  state.componentOverrides.clear();
}

void selectControlInteractionComponent(ControlInteractionState& state, const std::string_view componentId) {
  const auto& preset = findControlPreset(state.parityPack, state.activePresetId);
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const ControlComponentSpec& component) {
      return component.id == componentId;
    }
  );

  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown component id: " + std::string(componentId));
  }

  state.selectedComponentId = std::string(componentId);
}

void setControlComponentOverride(ControlInteractionState& state, const std::string_view componentId, const double value) {
  state.componentOverrides[std::string(componentId)] = value;
}

void clearControlComponentOverride(ControlInteractionState& state, const std::string_view componentId) {
  state.componentOverrides.erase(std::string(componentId));
}

void setControlWaveformSettings(ControlInteractionState& state, const double durationMs, const std::size_t sampleCount) {
  state.settings.durationMs = std::clamp(durationMs, kMinimumControlWaveformDurationMs, kMaximumControlWaveformDurationMs);
  state.settings.sampleCount = std::clamp(sampleCount, kMinimumControlWaveformSampleCount, kMaximumControlWaveformSampleCount);
}

void replaceControlInteractionParityPack(ControlInteractionState& state, ControlSystemsParityPack parityPack) {
  const auto preservedSettings = state.settings;
  const auto preferredPresetId = hasControlPreset(parityPack, state.activePresetId) ? state.activePresetId : std::string{};
  const auto preferredComponentId = state.selectedComponentId;

  state = createControlInteractionState(std::move(parityPack), preferredPresetId);
  state.settings = preservedSettings;

  const auto& activePreset = findControlPreset(state.parityPack, state.activePresetId);
  if (!preferredComponentId.empty() && hasControlComponent(activePreset, preferredComponentId)) {
    state.selectedComponentId = preferredComponentId;
  }
}

const ControlComponentSpec& getSelectedControlInteractionComponent(const ControlInteractionState& state) {
  const auto& preset = findControlPreset(state.parityPack, state.activePresetId);
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [&state](const ControlComponentSpec& component) {
      return component.id == state.selectedComponentId;
    }
  );

  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown selected component id: " + state.selectedComponentId);
  }

  return *componentIterator;
}

double effectiveControlComponentValue(const ControlInteractionState& state, const std::string_view componentId) {
  const auto overrideIterator = state.componentOverrides.find(std::string(componentId));
  if (overrideIterator != state.componentOverrides.end() && !std::isnan(overrideIterator->second)) {
    return overrideIterator->second;
  }

  const auto& preset = findControlPreset(state.parityPack, state.activePresetId);
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const ControlComponentSpec& component) {
      return component.id == componentId;
    }
  );

  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown component id: " + std::string(componentId));
  }

  return componentIterator->value;
}

ControlSystemsParityPack buildControlExportParityPack(const ControlInteractionState& state) {
  auto exportedParityPack = state.parityPack;
  const auto presetIterator = std::find_if(
    exportedParityPack.presets.begin(),
    exportedParityPack.presets.end(),
    [&state](const ControlSystemsPreset& preset) {
      return preset.id == state.activePresetId;
    }
  );

  if (presetIterator == exportedParityPack.presets.end()) {
    throw std::invalid_argument("Unknown active preset id: " + state.activePresetId);
  }

  auto workingCircuit = buildWorkingCircuit(*presetIterator, state.componentOverrides);
  *presetIterator = workingCircuit;

  const auto fixtureIterator = std::find_if(
    exportedParityPack.fixtures.begin(),
    exportedParityPack.fixtures.end(),
    [&state](const ControlParityFixture& fixture) {
      return fixture.presetId == state.activePresetId;
    }
  );

  auto updatedFixture = buildControlExportFixture(state, workingCircuit);
  if (fixtureIterator == exportedParityPack.fixtures.end()) {
    exportedParityPack.fixtures.push_back(std::move(updatedFixture));
  } else {
    *fixtureIterator = std::move(updatedFixture);
  }

  validateControlSystemsParityPack(exportedParityPack);
  return exportedParityPack;
}

ControlInteractionSnapshot buildControlInteractionSnapshot(
  const ControlInteractionState& state,
  const double width,
  const double height
) {
  const auto& selectedPreset = findControlPreset(state.parityPack, state.activePresetId);
  auto workingCircuit = buildWorkingCircuit(selectedPreset, state.componentOverrides);
  auto waveformSamples = generateWaveformSamples(workingCircuit, state.settings.durationMs, state.settings.sampleCount);
  auto sceneGeometry = buildControlSystemsSceneGeometry(width, height, workingCircuit.scene);
  auto waveformGeometry = buildControlSystemsWaveformGeometry(width, height, workingCircuit.waveform, waveformSamples);
  sceneGeometry.lineVertices.insert(
    sceneGeometry.lineVertices.end(),
    waveformGeometry.lineVertices.begin(),
    waveformGeometry.lineVertices.end()
  );
  sceneGeometry.triangleVertices.insert(
    sceneGeometry.triangleVertices.end(),
    waveformGeometry.triangleVertices.begin(),
    waveformGeometry.triangleVertices.end()
  );

  return ControlInteractionSnapshot{
    .selectedPreset = selectedPreset,
    .workingCircuit = workingCircuit,
    .metrics = calculateMetrics(workingCircuit),
    .waveformSamples = std::move(waveformSamples),
    .sceneGeometry = std::move(sceneGeometry),
  };
}

SemiconductorInteractionState createSemiconductorInteractionState(
  SemiconductorMicroelectronicsParityPack parityPack,
  std::string activePresetId
) {
  validateSemiconductorMicroelectronicsParityPack(parityPack);
  if (parityPack.presets.empty()) {
    throw std::invalid_argument("Interaction state requires at least one preset.");
  }

  if (activePresetId.empty()) {
    activePresetId = parityPack.presets.front().id;
  }

  const auto& selectedPreset = findSemiconductorPreset(parityPack, activePresetId);
  const auto selectedComponentId = selectedPreset.components.empty() ? std::string{} : selectedPreset.components.front().id;

  return SemiconductorInteractionState{
    .parityPack = std::move(parityPack),
    .activePresetId = std::move(activePresetId),
    .selectedComponentId = selectedComponentId,
    .componentOverrides = {},
    .settings = SemiconductorInteractionSettings{6000.0, 48U},
  };
}

void selectSemiconductorInteractionPreset(SemiconductorInteractionState& state, const std::string_view presetId) {
  const auto& preset = findSemiconductorPreset(state.parityPack, presetId);
  state.activePresetId = std::string(presetId);
  state.selectedComponentId = preset.components.empty() ? std::string{} : preset.components.front().id;
  state.componentOverrides.clear();
}

void selectSemiconductorInteractionComponent(SemiconductorInteractionState& state, const std::string_view componentId) {
  const auto& preset = findSemiconductorPreset(state.parityPack, state.activePresetId);
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const SemiconductorComponentSpec& component) {
      return component.id == componentId;
    }
  );

  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown component id: " + std::string(componentId));
  }

  state.selectedComponentId = std::string(componentId);
}

void setSemiconductorComponentOverride(SemiconductorInteractionState& state, const std::string_view componentId, const double value) {
  state.componentOverrides[std::string(componentId)] = value;
}

void clearSemiconductorComponentOverride(SemiconductorInteractionState& state, const std::string_view componentId) {
  state.componentOverrides.erase(std::string(componentId));
}

void setSemiconductorWaveformSettings(
  SemiconductorInteractionState& state,
  const double durationMs,
  const std::size_t sampleCount
) {
  state.settings.durationMs = std::clamp(durationMs, kMinimumSemiconductorWaveformDurationMs, kMaximumSemiconductorWaveformDurationMs);
  state.settings.sampleCount = std::clamp(sampleCount, kMinimumSemiconductorWaveformSampleCount, kMaximumSemiconductorWaveformSampleCount);
}

void replaceSemiconductorInteractionParityPack(
  SemiconductorInteractionState& state,
  SemiconductorMicroelectronicsParityPack parityPack
) {
  const auto preservedSettings = state.settings;
  const auto preferredPresetId = hasSemiconductorPreset(parityPack, state.activePresetId) ? state.activePresetId : std::string{};
  const auto preferredComponentId = state.selectedComponentId;

  state = createSemiconductorInteractionState(std::move(parityPack), preferredPresetId);
  state.settings = preservedSettings;

  const auto& activePreset = findSemiconductorPreset(state.parityPack, state.activePresetId);
  if (!preferredComponentId.empty() && hasSemiconductorComponent(activePreset, preferredComponentId)) {
    state.selectedComponentId = preferredComponentId;
  }
}

const SemiconductorComponentSpec& getSelectedSemiconductorInteractionComponent(const SemiconductorInteractionState& state) {
  const auto& preset = findSemiconductorPreset(state.parityPack, state.activePresetId);
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [&state](const SemiconductorComponentSpec& component) {
      return component.id == state.selectedComponentId;
    }
  );

  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown selected component id: " + state.selectedComponentId);
  }

  return *componentIterator;
}

double effectiveSemiconductorComponentValue(const SemiconductorInteractionState& state, const std::string_view componentId) {
  const auto overrideIterator = state.componentOverrides.find(std::string(componentId));
  if (overrideIterator != state.componentOverrides.end() && !std::isnan(overrideIterator->second)) {
    return overrideIterator->second;
  }

  const auto& preset = findSemiconductorPreset(state.parityPack, state.activePresetId);
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const SemiconductorComponentSpec& component) {
      return component.id == componentId;
    }
  );

  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown component id: " + std::string(componentId));
  }

  return componentIterator->value;
}

SemiconductorMicroelectronicsParityPack buildSemiconductorExportParityPack(const SemiconductorInteractionState& state) {
  auto exportedParityPack = state.parityPack;
  const auto presetIterator = std::find_if(
    exportedParityPack.presets.begin(),
    exportedParityPack.presets.end(),
    [&state](const SemiconductorMicroelectronicsPreset& preset) {
      return preset.id == state.activePresetId;
    }
  );

  if (presetIterator == exportedParityPack.presets.end()) {
    throw std::invalid_argument("Unknown active preset id: " + state.activePresetId);
  }

  auto workingCircuit = buildWorkingCircuit(*presetIterator, state.componentOverrides);
  *presetIterator = workingCircuit;

  const auto fixtureIterator = std::find_if(
    exportedParityPack.fixtures.begin(),
    exportedParityPack.fixtures.end(),
    [&state](const SemiconductorParityFixture& fixture) {
      return fixture.presetId == state.activePresetId;
    }
  );

  auto updatedFixture = buildSemiconductorExportFixture(state, workingCircuit);
  if (fixtureIterator == exportedParityPack.fixtures.end()) {
    exportedParityPack.fixtures.push_back(std::move(updatedFixture));
  } else {
    *fixtureIterator = std::move(updatedFixture);
  }

  validateSemiconductorMicroelectronicsParityPack(exportedParityPack);
  return exportedParityPack;
}

SemiconductorInteractionSnapshot buildSemiconductorInteractionSnapshot(
  const SemiconductorInteractionState& state,
  const double width,
  const double height
) {
  const auto& selectedPreset = findSemiconductorPreset(state.parityPack, state.activePresetId);
  auto workingCircuit = buildWorkingCircuit(selectedPreset, state.componentOverrides);
  auto waveformSamples = generateWaveformSamples(workingCircuit, state.settings.durationMs, state.settings.sampleCount);
  auto sceneGeometry = buildSemiconductorMicroelectronicsSceneGeometry(width, height, workingCircuit.scene);
  auto waveformGeometry = buildSemiconductorMicroelectronicsWaveformGeometry(width, height, workingCircuit.waveform, waveformSamples);
  sceneGeometry.lineVertices.insert(
    sceneGeometry.lineVertices.end(),
    waveformGeometry.lineVertices.begin(),
    waveformGeometry.lineVertices.end()
  );
  sceneGeometry.triangleVertices.insert(
    sceneGeometry.triangleVertices.end(),
    waveformGeometry.triangleVertices.begin(),
    waveformGeometry.triangleVertices.end()
  );

  return SemiconductorInteractionSnapshot{
    .selectedPreset = selectedPreset,
    .workingCircuit = workingCircuit,
    .metrics = calculateMetrics(workingCircuit),
    .waveformSamples = std::move(waveformSamples),
    .sceneGeometry = std::move(sceneGeometry),
  };
}

OptoelectronicsInteractionState createOptoelectronicsInteractionState(
  OptoelectronicsPhotonicsParityPack parityPack,
  std::string activePresetId
) {
  validateOptoelectronicsPhotonicsParityPack(parityPack);
  if (parityPack.presets.empty()) {
    throw std::invalid_argument("Interaction state requires at least one preset.");
  }

  if (activePresetId.empty()) {
    activePresetId = parityPack.presets.front().id;
  }

  const auto presetIterator = std::find_if(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [&activePresetId](const OptoelectronicsPhotonicsPreset& preset) { return preset.id == activePresetId; }
  );
  if (presetIterator == parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + activePresetId);
  }

  const auto selectedComponentId = presetIterator->components.empty() ? std::string{} : presetIterator->components.front().id;

  return OptoelectronicsInteractionState{
    .parityPack = std::move(parityPack),
    .activePresetId = std::move(activePresetId),
    .selectedComponentId = selectedComponentId,
    .componentOverrides = {},
    .settings = OptoelectronicsInteractionSettings{6000.0, 48U},
  };
}

void selectOptoelectronicsInteractionPreset(OptoelectronicsInteractionState& state, const std::string_view presetId) {
  const auto presetIterator = std::find_if(
    state.parityPack.presets.begin(),
    state.parityPack.presets.end(),
    [presetId](const OptoelectronicsPhotonicsPreset& preset) { return preset.id == presetId; }
  );
  if (presetIterator == state.parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + std::string(presetId));
  }

  state.activePresetId = std::string(presetId);
  state.selectedComponentId = presetIterator->components.empty() ? std::string{} : presetIterator->components.front().id;
  state.componentOverrides.clear();
}

void selectOptoelectronicsInteractionComponent(OptoelectronicsInteractionState& state, const std::string_view componentId) {
  const auto presetIterator = std::find_if(
    state.parityPack.presets.begin(),
    state.parityPack.presets.end(),
    [&state](const OptoelectronicsPhotonicsPreset& preset) { return preset.id == state.activePresetId; }
  );
  if (presetIterator == state.parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + state.activePresetId);
  }

  const auto componentIterator = std::find_if(
    presetIterator->components.begin(),
    presetIterator->components.end(),
    [componentId](const OptoelectronicsComponentSpec& component) { return component.id == componentId; }
  );
  if (componentIterator == presetIterator->components.end()) {
    throw std::invalid_argument("Unknown component id: " + std::string(componentId));
  }

  state.selectedComponentId = std::string(componentId);
}

void setOptoelectronicsComponentOverride(
  OptoelectronicsInteractionState& state,
  const std::string_view componentId,
  const double value
) {
  state.componentOverrides[std::string(componentId)] = value;
}

void clearOptoelectronicsComponentOverride(OptoelectronicsInteractionState& state, const std::string_view componentId) {
  state.componentOverrides.erase(std::string(componentId));
}

void setOptoelectronicsWaveformSettings(
  OptoelectronicsInteractionState& state,
  const double durationMs,
  const std::size_t sampleCount
) {
  state.settings.durationMs = std::clamp(durationMs, 1000.0, 12000.0);
  state.settings.sampleCount = std::clamp<std::size_t>(sampleCount, 8U, 320U);
}

void replaceOptoelectronicsInteractionParityPack(
  OptoelectronicsInteractionState& state,
  OptoelectronicsPhotonicsParityPack parityPack
) {
  const auto preservedSettings = state.settings;
  const auto preferredPresetId = std::any_of(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [&state](const OptoelectronicsPhotonicsPreset& preset) { return preset.id == state.activePresetId; }
  ) ? state.activePresetId : std::string{};
  const auto preferredComponentId = state.selectedComponentId;

  state = createOptoelectronicsInteractionState(std::move(parityPack), preferredPresetId);
  state.settings = preservedSettings;

  const auto presetIterator = std::find_if(
    state.parityPack.presets.begin(),
    state.parityPack.presets.end(),
    [&state](const OptoelectronicsPhotonicsPreset& preset) { return preset.id == state.activePresetId; }
  );
  if (presetIterator != state.parityPack.presets.end() && !preferredComponentId.empty()) {
    const auto componentExists = std::any_of(
      presetIterator->components.begin(),
      presetIterator->components.end(),
      [&preferredComponentId](const OptoelectronicsComponentSpec& component) {
        return component.id == preferredComponentId;
      }
    );
    if (componentExists) {
      state.selectedComponentId = preferredComponentId;
    }
  }
}

const OptoelectronicsComponentSpec& getSelectedOptoelectronicsInteractionComponent(
  const OptoelectronicsInteractionState& state
) {
  const auto presetIterator = std::find_if(
    state.parityPack.presets.begin(),
    state.parityPack.presets.end(),
    [&state](const OptoelectronicsPhotonicsPreset& preset) { return preset.id == state.activePresetId; }
  );
  if (presetIterator == state.parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + state.activePresetId);
  }

  const auto componentIterator = std::find_if(
    presetIterator->components.begin(),
    presetIterator->components.end(),
    [&state](const OptoelectronicsComponentSpec& component) {
      return component.id == state.selectedComponentId;
    }
  );
  if (componentIterator == presetIterator->components.end()) {
    throw std::invalid_argument("Unknown selected component id: " + state.selectedComponentId);
  }

  return *componentIterator;
}

double effectiveOptoelectronicsComponentValue(
  const OptoelectronicsInteractionState& state,
  const std::string_view componentId
) {
  const auto overrideIterator = state.componentOverrides.find(std::string(componentId));
  if (overrideIterator != state.componentOverrides.end() && !std::isnan(overrideIterator->second)) {
    return overrideIterator->second;
  }

  const auto presetIterator = std::find_if(
    state.parityPack.presets.begin(),
    state.parityPack.presets.end(),
    [&state](const OptoelectronicsPhotonicsPreset& preset) { return preset.id == state.activePresetId; }
  );
  if (presetIterator == state.parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + state.activePresetId);
  }

  const auto componentIterator = std::find_if(
    presetIterator->components.begin(),
    presetIterator->components.end(),
    [componentId](const OptoelectronicsComponentSpec& component) { return component.id == componentId; }
  );
  if (componentIterator == presetIterator->components.end()) {
    throw std::invalid_argument("Unknown component id: " + std::string(componentId));
  }

  return componentIterator->value;
}

OptoelectronicsPhotonicsParityPack buildOptoelectronicsExportParityPack(const OptoelectronicsInteractionState& state) {
  auto exportedParityPack = state.parityPack;
  const auto presetIterator = std::find_if(
    exportedParityPack.presets.begin(),
    exportedParityPack.presets.end(),
    [&state](const OptoelectronicsPhotonicsPreset& preset) { return preset.id == state.activePresetId; }
  );
  if (presetIterator == exportedParityPack.presets.end()) {
    throw std::invalid_argument("Unknown active preset id: " + state.activePresetId);
  }

  auto workingCircuit = buildWorkingCircuit(*presetIterator, state.componentOverrides);
  *presetIterator = workingCircuit;

  const auto fixtureIterator = std::find_if(
    state.parityPack.fixtures.begin(),
    state.parityPack.fixtures.end(),
    [&state](const OptoelectronicsParityFixture& fixture) { return fixture.presetId == state.activePresetId; }
  );
  const auto waveformSamples = generateWaveformSamples(workingCircuit, state.settings.durationMs, state.settings.sampleCount);

  std::vector<int> checkpointIndices;
  checkpointIndices.reserve(
    fixtureIterator != state.parityPack.fixtures.end() && !fixtureIterator->waveformCheckpoints.empty()
      ? fixtureIterator->waveformCheckpoints.size()
      : 4U
  );

  if (fixtureIterator != state.parityPack.fixtures.end() && !fixtureIterator->waveformCheckpoints.empty()) {
    const auto existingSampleSpan = std::max(fixtureIterator->waveformSampleCount - 1, 1);
    const auto nextSampleSpan = std::max(static_cast<int>(waveformSamples.size()) - 1, 1);
    for (const auto& checkpoint : fixtureIterator->waveformCheckpoints) {
      const auto normalizedIndex = static_cast<double>(checkpoint.sampleIndex) / static_cast<double>(existingSampleSpan);
      const auto scaledIndex = static_cast<int>(std::round(normalizedIndex * static_cast<double>(nextSampleSpan)));
      checkpointIndices.push_back(std::clamp(scaledIndex, 0, static_cast<int>(waveformSamples.size()) - 1));
    }
  } else {
    checkpointIndices = {
      0,
      static_cast<int>(waveformSamples.size() / 4),
      static_cast<int>(waveformSamples.size() / 2),
      static_cast<int>(waveformSamples.size() - 1),
    };
  }

  std::sort(checkpointIndices.begin(), checkpointIndices.end());
  checkpointIndices.erase(std::unique(checkpointIndices.begin(), checkpointIndices.end()), checkpointIndices.end());

  std::vector<OptoelectronicsWaveformCheckpoint> checkpoints;
  checkpoints.reserve(checkpointIndices.size());
  for (const auto sampleIndex : checkpointIndices) {
    checkpoints.push_back(OptoelectronicsWaveformCheckpoint{
      .sampleIndex = sampleIndex,
      .expectedSignals = waveformSamples[static_cast<std::size_t>(sampleIndex)].signals,
    });
  }

  OptoelectronicsParityFixture updatedFixture{
    .presetId = workingCircuit.id,
    .waveformDurationMs = state.settings.durationMs,
    .waveformSampleCount = static_cast<int>(state.settings.sampleCount),
    .expectedMetrics = [&workingCircuit]() {
      std::vector<OptoelectronicsMetricFixture> metrics;
      for (const auto& metric : calculateMetrics(workingCircuit)) {
        metrics.push_back(OptoelectronicsMetricFixture{
          .label = metric.label,
          .value = metric.value,
          .unit = metric.unit,
        });
      }
      return metrics;
    }(),
    .waveformCheckpoints = std::move(checkpoints),
  };

  const auto exportFixtureIterator = std::find_if(
    exportedParityPack.fixtures.begin(),
    exportedParityPack.fixtures.end(),
    [&state](const OptoelectronicsParityFixture& fixture) { return fixture.presetId == state.activePresetId; }
  );
  if (exportFixtureIterator == exportedParityPack.fixtures.end()) {
    exportedParityPack.fixtures.push_back(std::move(updatedFixture));
  } else {
    *exportFixtureIterator = std::move(updatedFixture);
  }

  validateOptoelectronicsPhotonicsParityPack(exportedParityPack);
  return exportedParityPack;
}

OptoelectronicsInteractionSnapshot buildOptoelectronicsInteractionSnapshot(
  const OptoelectronicsInteractionState& state,
  const double width,
  const double height
) {
  const auto presetIterator = std::find_if(
    state.parityPack.presets.begin(),
    state.parityPack.presets.end(),
    [&state](const OptoelectronicsPhotonicsPreset& preset) { return preset.id == state.activePresetId; }
  );
  if (presetIterator == state.parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + state.activePresetId);
  }

  auto workingCircuit = buildWorkingCircuit(*presetIterator, state.componentOverrides);
  auto waveformSamples = generateWaveformSamples(workingCircuit, state.settings.durationMs, state.settings.sampleCount);
  auto sceneGeometry = buildOptoelectronicsPhotonicsSceneGeometry(width, height, workingCircuit.scene);
  auto waveformGeometry = buildOptoelectronicsPhotonicsWaveformGeometry(width, height, workingCircuit.waveform, waveformSamples);
  sceneGeometry.lineVertices.insert(
    sceneGeometry.lineVertices.end(),
    waveformGeometry.lineVertices.begin(),
    waveformGeometry.lineVertices.end()
  );
  sceneGeometry.triangleVertices.insert(
    sceneGeometry.triangleVertices.end(),
    waveformGeometry.triangleVertices.begin(),
    waveformGeometry.triangleVertices.end()
  );

  return OptoelectronicsInteractionSnapshot{
    .selectedPreset = *presetIterator,
    .workingCircuit = workingCircuit,
    .metrics = calculateMetrics(workingCircuit),
    .waveformSamples = std::move(waveformSamples),
    .sceneGeometry = std::move(sceneGeometry),
  };
}

PcbInteractionState createPcbInteractionState(PcbDesignParityPack parityPack, std::string activePresetId) {
  validatePcbDesignParityPack(parityPack);
  if (parityPack.presets.empty()) {
    throw std::invalid_argument("Interaction state requires at least one preset.");
  }

  if (activePresetId.empty()) {
    activePresetId = parityPack.presets.front().id;
  }

  const auto& preset = findPcbPreset(parityPack, activePresetId);
  const auto selectedComponentId = preset.components.empty() ? std::string{} : preset.components.front().id;

  return PcbInteractionState{
    .parityPack = std::move(parityPack),
    .activePresetId = std::move(activePresetId),
    .selectedComponentId = selectedComponentId,
    .componentOverrides = {},
    .settings = PcbInteractionSettings{6000.0, 9U},
  };
}

void selectPcbInteractionPreset(PcbInteractionState& state, const std::string_view presetId) {
  const auto& preset = findPcbPreset(state.parityPack, presetId);
  state.activePresetId = std::string(presetId);
  state.selectedComponentId = preset.components.empty() ? std::string{} : preset.components.front().id;
  state.componentOverrides.clear();
}

void selectPcbInteractionComponent(PcbInteractionState& state, const std::string_view componentId) {
  const auto& preset = findPcbPreset(state.parityPack, state.activePresetId);
  if (!hasPcbComponent(preset, componentId)) {
    throw std::invalid_argument("Unknown component id: " + std::string(componentId));
  }

  state.selectedComponentId = std::string(componentId);
}

void setPcbComponentOverride(PcbInteractionState& state, const std::string_view componentId, const double value) {
  state.componentOverrides[std::string(componentId)] = value;
}

void clearPcbComponentOverride(PcbInteractionState& state, const std::string_view componentId) {
  state.componentOverrides.erase(std::string(componentId));
}

void setPcbWaveformSettings(PcbInteractionState& state, const double durationMs, const std::size_t sampleCount) {
  state.settings.durationMs = std::clamp(durationMs, kMinimumPcbWaveformDurationMs, kMaximumPcbWaveformDurationMs);
  state.settings.sampleCount = std::clamp<std::size_t>(sampleCount, kMinimumPcbWaveformSampleCount, kMaximumPcbWaveformSampleCount);
}

void replacePcbInteractionParityPack(PcbInteractionState& state, PcbDesignParityPack parityPack) {
  const auto preservedSettings = state.settings;
  const auto preferredPresetId = hasPcbPreset(parityPack, state.activePresetId) ? state.activePresetId : std::string{};
  const auto preferredComponentId = state.selectedComponentId;

  state = createPcbInteractionState(std::move(parityPack), preferredPresetId);
  state.settings = preservedSettings;

  const auto& preset = findPcbPreset(state.parityPack, state.activePresetId);
  if (!preferredComponentId.empty() && hasPcbComponent(preset, preferredComponentId)) {
    state.selectedComponentId = preferredComponentId;
  }
}

const PcbDesignComponentSpec& getSelectedPcbInteractionComponent(const PcbInteractionState& state) {
  const auto& preset = findPcbPreset(state.parityPack, state.activePresetId);
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [&state](const PcbDesignComponentSpec& component) {
      return component.id == state.selectedComponentId;
    }
  );
  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown selected component id: " + state.selectedComponentId);
  }

  return *componentIterator;
}

double effectivePcbComponentValue(const PcbInteractionState& state, const std::string_view componentId) {
  const auto overrideIterator = state.componentOverrides.find(std::string(componentId));
  if (overrideIterator != state.componentOverrides.end() && !std::isnan(overrideIterator->second)) {
    return overrideIterator->second;
  }

  const auto& preset = findPcbPreset(state.parityPack, state.activePresetId);
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const PcbDesignComponentSpec& component) { return component.id == componentId; }
  );
  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown component id: " + std::string(componentId));
  }

  return componentIterator->value;
}

PcbDesignParityPack buildPcbExportParityPack(const PcbInteractionState& state) {
  auto exportedParityPack = state.parityPack;
  auto presetIterator = std::find_if(
    exportedParityPack.presets.begin(),
    exportedParityPack.presets.end(),
    [&state](const PcbDesignPreset& preset) { return preset.id == state.activePresetId; }
  );
  if (presetIterator == exportedParityPack.presets.end()) {
    throw std::invalid_argument("Unknown active preset id: " + state.activePresetId);
  }

  auto workingCircuit = buildWorkingBoard(*presetIterator, state.componentOverrides);
  *presetIterator = workingCircuit;

  const auto fixtureIterator = std::find_if(
    state.parityPack.fixtures.begin(),
    state.parityPack.fixtures.end(),
    [&state](const PcbDesignParityFixture& fixture) { return fixture.presetId == state.activePresetId; }
  );
  const auto waveformSamples = generatePcbDesignWaveformSamples(workingCircuit, state.settings.durationMs, state.settings.sampleCount);

  std::vector<int> checkpointIndices;
  checkpointIndices.reserve(
    fixtureIterator != state.parityPack.fixtures.end() && !fixtureIterator->waveformCheckpoints.empty()
      ? fixtureIterator->waveformCheckpoints.size()
      : 4U
  );

  if (fixtureIterator != state.parityPack.fixtures.end() && !fixtureIterator->waveformCheckpoints.empty()) {
    const auto existingSampleSpan = std::max(fixtureIterator->waveformSampleCount - 1, 1);
    const auto nextSampleSpan = std::max(static_cast<int>(waveformSamples.size()) - 1, 1);
    for (const auto& checkpoint : fixtureIterator->waveformCheckpoints) {
      const auto normalizedIndex = static_cast<double>(checkpoint.sampleIndex) / static_cast<double>(existingSampleSpan);
      const auto scaledIndex = static_cast<int>(std::round(normalizedIndex * static_cast<double>(nextSampleSpan)));
      checkpointIndices.push_back(std::clamp(scaledIndex, 0, static_cast<int>(waveformSamples.size()) - 1));
    }
  } else {
    checkpointIndices = {
      0,
      static_cast<int>(waveformSamples.size() / 4),
      static_cast<int>(waveformSamples.size() / 2),
      static_cast<int>(waveformSamples.size() - 1),
    };
  }

  std::sort(checkpointIndices.begin(), checkpointIndices.end());
  checkpointIndices.erase(std::unique(checkpointIndices.begin(), checkpointIndices.end()), checkpointIndices.end());

  std::vector<PcbDesignWaveformCheckpoint> checkpoints;
  checkpoints.reserve(checkpointIndices.size());
  for (const auto sampleIndex : checkpointIndices) {
    checkpoints.push_back(PcbDesignWaveformCheckpoint{
      .sampleIndex = sampleIndex,
      .expectedSignals = waveformSamples[static_cast<std::size_t>(sampleIndex)].signals,
    });
  }

  PcbDesignParityFixture updatedFixture{
    .presetId = workingCircuit.id,
    .waveformDurationMs = state.settings.durationMs,
    .waveformSampleCount = static_cast<int>(state.settings.sampleCount),
    .expectedMetrics = [&workingCircuit]() {
      std::vector<PcbDesignMetricFixture> metrics;
      for (const auto& metric : calculatePcbDesignMetrics(workingCircuit)) {
        metrics.push_back(PcbDesignMetricFixture{
          .label = metric.label,
          .value = metric.value,
          .unit = metric.unit,
        });
      }
      return metrics;
    }(),
    .waveformCheckpoints = std::move(checkpoints),
  };

  const auto exportFixtureIterator = std::find_if(
    exportedParityPack.fixtures.begin(),
    exportedParityPack.fixtures.end(),
    [&state](const PcbDesignParityFixture& fixture) { return fixture.presetId == state.activePresetId; }
  );
  if (exportFixtureIterator == exportedParityPack.fixtures.end()) {
    exportedParityPack.fixtures.push_back(std::move(updatedFixture));
  } else {
    *exportFixtureIterator = std::move(updatedFixture);
  }

  validatePcbDesignParityPack(exportedParityPack);
  return exportedParityPack;
}

PcbInteractionSnapshot buildPcbInteractionSnapshot(const PcbInteractionState& state, const double width, const double height) {
  const auto& selectedPreset = findPcbPreset(state.parityPack, state.activePresetId);
  auto workingCircuit = buildWorkingBoard(selectedPreset, state.componentOverrides);
  auto waveformSamples = generatePcbDesignWaveformSamples(workingCircuit, state.settings.durationMs, state.settings.sampleCount);
  auto sceneGeometry = buildPcbDesignSceneGeometry(width, height, workingCircuit.scene);
  auto waveformGeometry = buildPcbDesignWaveformGeometry(width, height, workingCircuit.waveform, waveformSamples);
  sceneGeometry.lineVertices.insert(
    sceneGeometry.lineVertices.end(),
    waveformGeometry.lineVertices.begin(),
    waveformGeometry.lineVertices.end()
  );
  sceneGeometry.triangleVertices.insert(
    sceneGeometry.triangleVertices.end(),
    waveformGeometry.triangleVertices.begin(),
    waveformGeometry.triangleVertices.end()
  );

  return PcbInteractionSnapshot{
    .selectedPreset = selectedPreset,
    .workingCircuit = workingCircuit,
    .metrics = calculatePcbDesignMetrics(workingCircuit),
    .waveformSamples = std::move(waveformSamples),
    .sceneGeometry = std::move(sceneGeometry),
  };
}

}  // namespace visual_electronics_vulkan