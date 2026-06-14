#pragma once

#include <cstddef>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "visual_electronics_vulkan/analog_parity.hpp"
#include "visual_electronics_vulkan/battery_management_parity.hpp"
#include "visual_electronics_vulkan/control_systems_parity.hpp"
#include "visual_electronics_vulkan/mixed_signal_parity.hpp"
#include "visual_electronics_vulkan/optoelectronics_photonics_parity.hpp"
#include "visual_electronics_vulkan/pcb_design_parity.hpp"
#include "visual_electronics_vulkan/power_electronics_parity.hpp"
#include "visual_electronics_vulkan/rf_microwave_parity.hpp"
#include "visual_electronics_vulkan/semiconductor_microelectronics_parity.hpp"

namespace visual_electronics_vulkan {

struct InteractionSettings {
  double durationMs;
  std::size_t sampleCount;
};

struct InteractionState {
  AnalogParityPack parityPack;
  std::string activePresetId;
  std::string selectedComponentId;
  std::map<std::string, double> componentOverrides;
  InteractionSettings settings;
};

struct InteractionSnapshot {
  AnalogCircuitPreset selectedPreset;
  AnalogCircuitPreset workingCircuit;
  std::vector<AnalogMetric> metrics;
  std::vector<WaveformSample> waveformSamples;
  SceneGeometry sceneGeometry;
};

struct MixedSignalInteractionSettings {
  double durationUs;
  std::size_t sampleCount;
};

struct MixedSignalInteractionState {
  MixedSignalParityPack parityPack;
  std::string activePresetId;
  std::string selectedComponentId;
  std::map<std::string, double> componentOverrides;
  MixedSignalInteractionSettings settings;
};

struct MixedSignalInteractionSnapshot {
  MixedSignalCircuitPreset selectedPreset;
  MixedSignalCircuitPreset workingCircuit;
  std::vector<MixedSignalMetric> metrics;
  std::vector<MixedSignalWaveformSample> waveformSamples;
};

struct RfInteractionSettings {
  double durationNs;
  std::size_t waveformSampleCount;
  std::size_t sweepSampleCount;
};

struct RfInteractionState {
  RfParityPack parityPack;
  std::string activePresetId;
  std::string selectedComponentId;
  std::map<std::string, double> componentOverrides;
  RfInteractionSettings settings;
};

struct RfInteractionSnapshot {
  RfCircuitPreset selectedPreset;
  RfCircuitPreset workingCircuit;
  std::vector<RfMetric> metrics;
  std::vector<RfWaveformSample> waveformSamples;
  std::vector<RfSweepSample> sweepSamples;
};

struct PowerInteractionSettings {
  double durationUs;
  std::size_t sampleCount;
};

struct PowerInteractionState {
  PowerParityPack parityPack;
  std::string activePresetId;
  std::string selectedComponentId;
  std::map<std::string, double> componentOverrides;
  PowerInteractionSettings settings;
};

struct PowerInteractionSnapshot {
  PowerCircuitPreset selectedPreset;
  PowerCircuitPreset workingCircuit;
  std::vector<PowerMetric> metrics;
  std::vector<PowerWaveformSample> waveformSamples;
};

struct BatteryInteractionSettings {
  double durationMs;
  std::size_t sampleCount;
};

struct BatteryInteractionState {
  BatteryParityPack parityPack;
  std::string activePresetId;
  std::string selectedComponentId;
  std::map<std::string, double> componentOverrides;
  BatteryInteractionSettings settings;
};

struct BatteryInteractionSnapshot {
  BatteryManagementPreset selectedPreset;
  BatteryManagementPreset workingCircuit;
  std::vector<BatteryMetric> metrics;
  std::vector<BatteryWaveformSample> waveformSamples;
};

struct ControlInteractionSettings {
  double durationMs;
  std::size_t sampleCount;
};

struct ControlInteractionState {
  ControlSystemsParityPack parityPack;
  std::string activePresetId;
  std::string selectedComponentId;
  std::map<std::string, double> componentOverrides;
  ControlInteractionSettings settings;
};

struct ControlInteractionSnapshot {
  ControlSystemsPreset selectedPreset;
  ControlSystemsPreset workingCircuit;
  std::vector<ControlMetric> metrics;
  std::vector<ControlWaveformSample> waveformSamples;
  SceneGeometry sceneGeometry;
};

struct SemiconductorInteractionSettings {
  double durationMs;
  std::size_t sampleCount;
};

struct SemiconductorInteractionState {
  SemiconductorMicroelectronicsParityPack parityPack;
  std::string activePresetId;
  std::string selectedComponentId;
  std::map<std::string, double> componentOverrides;
  SemiconductorInteractionSettings settings;
};

struct SemiconductorInteractionSnapshot {
  SemiconductorMicroelectronicsPreset selectedPreset;
  SemiconductorMicroelectronicsPreset workingCircuit;
  std::vector<SemiconductorMetric> metrics;
  std::vector<SemiconductorWaveformSample> waveformSamples;
  SceneGeometry sceneGeometry;
};

struct OptoelectronicsInteractionSettings {
  double durationMs;
  std::size_t sampleCount;
};

struct OptoelectronicsInteractionState {
  OptoelectronicsPhotonicsParityPack parityPack;
  std::string activePresetId;
  std::string selectedComponentId;
  std::map<std::string, double> componentOverrides;
  OptoelectronicsInteractionSettings settings;
};

struct OptoelectronicsInteractionSnapshot {
  OptoelectronicsPhotonicsPreset selectedPreset;
  OptoelectronicsPhotonicsPreset workingCircuit;
  std::vector<OptoelectronicsMetric> metrics;
  std::vector<OptoelectronicsWaveformSample> waveformSamples;
  SceneGeometry sceneGeometry;
};

struct PcbInteractionSettings {
  double durationMs;
  std::size_t sampleCount;
};

struct PcbInteractionState {
  PcbDesignParityPack parityPack;
  std::string activePresetId;
  std::string selectedComponentId;
  std::map<std::string, double> componentOverrides;
  PcbInteractionSettings settings;
};

struct PcbInteractionSnapshot {
  PcbDesignPreset selectedPreset;
  PcbDesignPreset workingCircuit;
  std::vector<PcbDesignMetric> metrics;
  std::vector<PcbDesignWaveformSample> waveformSamples;
  SceneGeometry sceneGeometry;
};

InteractionState createInteractionState(AnalogParityPack parityPack, std::string activePresetId = {});
void selectInteractionPreset(InteractionState& state, std::string_view presetId);
void selectInteractionComponent(InteractionState& state, std::string_view componentId);
void setComponentOverride(InteractionState& state, std::string_view componentId, double value);
void clearComponentOverride(InteractionState& state, std::string_view componentId);
void setWaveformSettings(InteractionState& state, double durationMs, std::size_t sampleCount);
void replaceInteractionParityPack(InteractionState& state, AnalogParityPack parityPack);
const AnalogComponentSpec& getSelectedInteractionComponent(const InteractionState& state);
double effectiveComponentValue(const InteractionState& state, std::string_view componentId);
AnalogParityPack buildExportParityPack(const InteractionState& state);
AnalogCircuitPreset buildWorkingCircuit(
  const AnalogCircuitPreset& preset,
  const std::map<std::string, double>& componentOverrides
);
InteractionSnapshot buildInteractionSnapshot(const InteractionState& state, double width, double height);

MixedSignalInteractionState createMixedSignalInteractionState(MixedSignalParityPack parityPack, std::string activePresetId = {});
void selectMixedSignalInteractionPreset(MixedSignalInteractionState& state, std::string_view presetId);
void selectMixedSignalInteractionComponent(MixedSignalInteractionState& state, std::string_view componentId);
void setMixedSignalComponentOverride(MixedSignalInteractionState& state, std::string_view componentId, double value);
void clearMixedSignalComponentOverride(MixedSignalInteractionState& state, std::string_view componentId);
void setMixedSignalWaveformSettings(MixedSignalInteractionState& state, double durationUs, std::size_t sampleCount);
void replaceMixedSignalInteractionParityPack(MixedSignalInteractionState& state, MixedSignalParityPack parityPack);
const MixedSignalComponentSpec& getSelectedMixedSignalInteractionComponent(const MixedSignalInteractionState& state);
double effectiveMixedSignalComponentValue(const MixedSignalInteractionState& state, std::string_view componentId);
MixedSignalParityPack buildMixedSignalExportParityPack(const MixedSignalInteractionState& state);
MixedSignalInteractionSnapshot buildMixedSignalInteractionSnapshot(const MixedSignalInteractionState& state);

RfInteractionState createRfInteractionState(RfParityPack parityPack, std::string activePresetId = {});
void selectRfInteractionPreset(RfInteractionState& state, std::string_view presetId);
void selectRfInteractionComponent(RfInteractionState& state, std::string_view componentId);
void setRfComponentOverride(RfInteractionState& state, std::string_view componentId, double value);
void clearRfComponentOverride(RfInteractionState& state, std::string_view componentId);
void setRfAnalysisSettings(
  RfInteractionState& state,
  double durationNs,
  std::size_t waveformSampleCount,
  std::size_t sweepSampleCount
);
void replaceRfInteractionParityPack(RfInteractionState& state, RfParityPack parityPack);
const RfComponentSpec& getSelectedRfInteractionComponent(const RfInteractionState& state);
double effectiveRfComponentValue(const RfInteractionState& state, std::string_view componentId);
RfParityPack buildRfExportParityPack(const RfInteractionState& state);
RfInteractionSnapshot buildRfInteractionSnapshot(const RfInteractionState& state);

PowerInteractionState createPowerInteractionState(PowerParityPack parityPack, std::string activePresetId = {});
void selectPowerInteractionPreset(PowerInteractionState& state, std::string_view presetId);
void selectPowerInteractionComponent(PowerInteractionState& state, std::string_view componentId);
void setPowerComponentOverride(PowerInteractionState& state, std::string_view componentId, double value);
void clearPowerComponentOverride(PowerInteractionState& state, std::string_view componentId);
void setPowerWaveformSettings(PowerInteractionState& state, double durationUs, std::size_t sampleCount);
void replacePowerInteractionParityPack(PowerInteractionState& state, PowerParityPack parityPack);
const PowerComponentSpec& getSelectedPowerInteractionComponent(const PowerInteractionState& state);
double effectivePowerComponentValue(const PowerInteractionState& state, std::string_view componentId);
PowerParityPack buildPowerExportParityPack(const PowerInteractionState& state);
PowerInteractionSnapshot buildPowerInteractionSnapshot(const PowerInteractionState& state);

BatteryInteractionState createBatteryInteractionState(BatteryParityPack parityPack, std::string activePresetId = {});
void selectBatteryInteractionPreset(BatteryInteractionState& state, std::string_view presetId);
void selectBatteryInteractionComponent(BatteryInteractionState& state, std::string_view componentId);
void setBatteryComponentOverride(BatteryInteractionState& state, std::string_view componentId, double value);
void clearBatteryComponentOverride(BatteryInteractionState& state, std::string_view componentId);
void setBatteryWaveformSettings(BatteryInteractionState& state, double durationMs, std::size_t sampleCount);
void replaceBatteryInteractionParityPack(BatteryInteractionState& state, BatteryParityPack parityPack);
const BatteryComponentSpec& getSelectedBatteryInteractionComponent(const BatteryInteractionState& state);
double effectiveBatteryComponentValue(const BatteryInteractionState& state, std::string_view componentId);
BatteryParityPack buildBatteryExportParityPack(const BatteryInteractionState& state);
BatteryInteractionSnapshot buildBatteryInteractionSnapshot(const BatteryInteractionState& state);

ControlInteractionState createControlInteractionState(ControlSystemsParityPack parityPack, std::string activePresetId = {});
void selectControlInteractionPreset(ControlInteractionState& state, std::string_view presetId);
void selectControlInteractionComponent(ControlInteractionState& state, std::string_view componentId);
void setControlComponentOverride(ControlInteractionState& state, std::string_view componentId, double value);
void clearControlComponentOverride(ControlInteractionState& state, std::string_view componentId);
void setControlWaveformSettings(ControlInteractionState& state, double durationMs, std::size_t sampleCount);
void replaceControlInteractionParityPack(ControlInteractionState& state, ControlSystemsParityPack parityPack);
const ControlComponentSpec& getSelectedControlInteractionComponent(const ControlInteractionState& state);
double effectiveControlComponentValue(const ControlInteractionState& state, std::string_view componentId);
ControlSystemsParityPack buildControlExportParityPack(const ControlInteractionState& state);
ControlInteractionSnapshot buildControlInteractionSnapshot(
  const ControlInteractionState& state,
  double width = 960.0,
  double height = 540.0
);

SemiconductorInteractionState createSemiconductorInteractionState(
  SemiconductorMicroelectronicsParityPack parityPack,
  std::string activePresetId = {}
);
void selectSemiconductorInteractionPreset(SemiconductorInteractionState& state, std::string_view presetId);
void selectSemiconductorInteractionComponent(SemiconductorInteractionState& state, std::string_view componentId);
void setSemiconductorComponentOverride(SemiconductorInteractionState& state, std::string_view componentId, double value);
void clearSemiconductorComponentOverride(SemiconductorInteractionState& state, std::string_view componentId);
void setSemiconductorWaveformSettings(SemiconductorInteractionState& state, double durationMs, std::size_t sampleCount);
void replaceSemiconductorInteractionParityPack(
  SemiconductorInteractionState& state,
  SemiconductorMicroelectronicsParityPack parityPack
);
const SemiconductorComponentSpec& getSelectedSemiconductorInteractionComponent(const SemiconductorInteractionState& state);
double effectiveSemiconductorComponentValue(const SemiconductorInteractionState& state, std::string_view componentId);
SemiconductorMicroelectronicsParityPack buildSemiconductorExportParityPack(const SemiconductorInteractionState& state);
SemiconductorInteractionSnapshot buildSemiconductorInteractionSnapshot(
  const SemiconductorInteractionState& state,
  double width = 960.0,
  double height = 540.0
);

OptoelectronicsInteractionState createOptoelectronicsInteractionState(
  OptoelectronicsPhotonicsParityPack parityPack,
  std::string activePresetId = {}
);
void selectOptoelectronicsInteractionPreset(OptoelectronicsInteractionState& state, std::string_view presetId);
void selectOptoelectronicsInteractionComponent(OptoelectronicsInteractionState& state, std::string_view componentId);
void setOptoelectronicsComponentOverride(OptoelectronicsInteractionState& state, std::string_view componentId, double value);
void clearOptoelectronicsComponentOverride(OptoelectronicsInteractionState& state, std::string_view componentId);
void setOptoelectronicsWaveformSettings(
  OptoelectronicsInteractionState& state,
  double durationMs,
  std::size_t sampleCount
);
void replaceOptoelectronicsInteractionParityPack(
  OptoelectronicsInteractionState& state,
  OptoelectronicsPhotonicsParityPack parityPack
);
const OptoelectronicsComponentSpec& getSelectedOptoelectronicsInteractionComponent(
  const OptoelectronicsInteractionState& state
);
double effectiveOptoelectronicsComponentValue(const OptoelectronicsInteractionState& state, std::string_view componentId);
OptoelectronicsPhotonicsParityPack buildOptoelectronicsExportParityPack(const OptoelectronicsInteractionState& state);
OptoelectronicsInteractionSnapshot buildOptoelectronicsInteractionSnapshot(
  const OptoelectronicsInteractionState& state,
  double width = 960.0,
  double height = 540.0
);

PcbInteractionState createPcbInteractionState(PcbDesignParityPack parityPack, std::string activePresetId = {});
void selectPcbInteractionPreset(PcbInteractionState& state, std::string_view presetId);
void selectPcbInteractionComponent(PcbInteractionState& state, std::string_view componentId);
void setPcbComponentOverride(PcbInteractionState& state, std::string_view componentId, double value);
void clearPcbComponentOverride(PcbInteractionState& state, std::string_view componentId);
void setPcbWaveformSettings(PcbInteractionState& state, double durationMs, std::size_t sampleCount);
void replacePcbInteractionParityPack(PcbInteractionState& state, PcbDesignParityPack parityPack);
const PcbDesignComponentSpec& getSelectedPcbInteractionComponent(const PcbInteractionState& state);
double effectivePcbComponentValue(const PcbInteractionState& state, std::string_view componentId);
PcbDesignParityPack buildPcbExportParityPack(const PcbInteractionState& state);
PcbInteractionSnapshot buildPcbInteractionSnapshot(
  const PcbInteractionState& state,
  double width = 960.0,
  double height = 540.0
);

}  // namespace visual_electronics_vulkan