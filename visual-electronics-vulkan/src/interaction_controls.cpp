#include "visual_electronics_vulkan/interaction_controls.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace visual_electronics_vulkan {

namespace {

const AnalogCircuitPreset& requirePreset(const AnalogParityPack& parityPack, const std::string_view presetId) {
  const auto presetIterator = std::find_if(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [presetId](const AnalogCircuitPreset& preset) { return preset.id == presetId; }
  );
  if (presetIterator == parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + std::string(presetId));
  }

  return *presetIterator;
}

const MixedSignalCircuitPreset& requireMixedSignalPreset(const MixedSignalParityPack& parityPack, const std::string_view presetId) {
  const auto presetIterator = std::find_if(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [presetId](const MixedSignalCircuitPreset& preset) { return preset.id == presetId; }
  );
  if (presetIterator == parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + std::string(presetId));
  }

  return *presetIterator;
}

const RfCircuitPreset& requireRfPreset(const RfParityPack& parityPack, const std::string_view presetId) {
  const auto presetIterator = std::find_if(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [presetId](const RfCircuitPreset& preset) { return preset.id == presetId; }
  );
  if (presetIterator == parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + std::string(presetId));
  }

  return *presetIterator;
}

const PowerCircuitPreset& requirePowerPreset(const PowerParityPack& parityPack, const std::string_view presetId) {
  const auto presetIterator = std::find_if(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [presetId](const PowerCircuitPreset& preset) { return preset.id == presetId; }
  );
  if (presetIterator == parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + std::string(presetId));
  }

  return *presetIterator;
}

const BatteryManagementPreset& requireBatteryPreset(const BatteryParityPack& parityPack, const std::string_view presetId) {
  const auto presetIterator = std::find_if(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [presetId](const BatteryManagementPreset& preset) { return preset.id == presetId; }
  );
  if (presetIterator == parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + std::string(presetId));
  }

  return *presetIterator;
}

const ControlSystemsPreset& requireControlPreset(const ControlSystemsParityPack& parityPack, const std::string_view presetId) {
  const auto presetIterator = std::find_if(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [presetId](const ControlSystemsPreset& preset) { return preset.id == presetId; }
  );
  if (presetIterator == parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + std::string(presetId));
  }

  return *presetIterator;
}

const SemiconductorMicroelectronicsPreset& requireSemiconductorPreset(
  const SemiconductorMicroelectronicsParityPack& parityPack,
  const std::string_view presetId
) {
  const auto presetIterator = std::find_if(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [presetId](const SemiconductorMicroelectronicsPreset& preset) { return preset.id == presetId; }
  );
  if (presetIterator == parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + std::string(presetId));
  }

  return *presetIterator;
}

const PcbDesignPreset& requirePcbPreset(const PcbDesignParityPack& parityPack, const std::string_view presetId) {
  const auto presetIterator = std::find_if(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [presetId](const PcbDesignPreset& preset) { return preset.id == presetId; }
  );
  if (presetIterator == parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + std::string(presetId));
  }

  return *presetIterator;
}

std::size_t indexOfPreset(const AnalogParityPack& parityPack, const std::string_view presetId) {
  const auto presetIterator = std::find_if(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [presetId](const AnalogCircuitPreset& preset) { return preset.id == presetId; }
  );
  if (presetIterator == parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + std::string(presetId));
  }

  return static_cast<std::size_t>(std::distance(parityPack.presets.begin(), presetIterator));
}

std::size_t indexOfMixedSignalPreset(const MixedSignalParityPack& parityPack, const std::string_view presetId) {
  const auto presetIterator = std::find_if(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [presetId](const MixedSignalCircuitPreset& preset) { return preset.id == presetId; }
  );
  if (presetIterator == parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + std::string(presetId));
  }

  return static_cast<std::size_t>(std::distance(parityPack.presets.begin(), presetIterator));
}

std::size_t indexOfRfPreset(const RfParityPack& parityPack, const std::string_view presetId) {
  const auto presetIterator = std::find_if(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [presetId](const RfCircuitPreset& preset) { return preset.id == presetId; }
  );
  if (presetIterator == parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + std::string(presetId));
  }

  return static_cast<std::size_t>(std::distance(parityPack.presets.begin(), presetIterator));
}

std::size_t indexOfPowerPreset(const PowerParityPack& parityPack, const std::string_view presetId) {
  const auto presetIterator = std::find_if(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [presetId](const PowerCircuitPreset& preset) { return preset.id == presetId; }
  );
  if (presetIterator == parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + std::string(presetId));
  }

  return static_cast<std::size_t>(std::distance(parityPack.presets.begin(), presetIterator));
}

std::size_t indexOfBatteryPreset(const BatteryParityPack& parityPack, const std::string_view presetId) {
  const auto presetIterator = std::find_if(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [presetId](const BatteryManagementPreset& preset) { return preset.id == presetId; }
  );
  if (presetIterator == parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + std::string(presetId));
  }

  return static_cast<std::size_t>(std::distance(parityPack.presets.begin(), presetIterator));
}

std::size_t indexOfControlPreset(const ControlSystemsParityPack& parityPack, const std::string_view presetId) {
  const auto presetIterator = std::find_if(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [presetId](const ControlSystemsPreset& preset) { return preset.id == presetId; }
  );
  if (presetIterator == parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + std::string(presetId));
  }

  return static_cast<std::size_t>(std::distance(parityPack.presets.begin(), presetIterator));
}

std::size_t indexOfSemiconductorPreset(
  const SemiconductorMicroelectronicsParityPack& parityPack,
  const std::string_view presetId
) {
  const auto presetIterator = std::find_if(
    parityPack.presets.begin(),
    parityPack.presets.end(),
    [presetId](const SemiconductorMicroelectronicsPreset& preset) { return preset.id == presetId; }
  );
  if (presetIterator == parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + std::string(presetId));
  }

  return static_cast<std::size_t>(std::distance(parityPack.presets.begin(), presetIterator));
}

std::size_t indexOfComponent(const AnalogCircuitPreset& preset, const std::string_view componentId) {
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const AnalogComponentSpec& component) { return component.id == componentId; }
  );
  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown component id: " + std::string(componentId));
  }

  return static_cast<std::size_t>(std::distance(preset.components.begin(), componentIterator));
}

std::size_t indexOfMixedSignalComponent(const MixedSignalCircuitPreset& preset, const std::string_view componentId) {
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const MixedSignalComponentSpec& component) { return component.id == componentId; }
  );
  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown component id: " + std::string(componentId));
  }

  return static_cast<std::size_t>(std::distance(preset.components.begin(), componentIterator));
}

std::size_t indexOfRfComponent(const RfCircuitPreset& preset, const std::string_view componentId) {
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const RfComponentSpec& component) { return component.id == componentId; }
  );
  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown component id: " + std::string(componentId));
  }

  return static_cast<std::size_t>(std::distance(preset.components.begin(), componentIterator));
}

std::size_t indexOfPowerComponent(const PowerCircuitPreset& preset, const std::string_view componentId) {
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const PowerComponentSpec& component) { return component.id == componentId; }
  );
  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown component id: " + std::string(componentId));
  }

  return static_cast<std::size_t>(std::distance(preset.components.begin(), componentIterator));
}

std::size_t indexOfBatteryComponent(const BatteryManagementPreset& preset, const std::string_view componentId) {
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const BatteryComponentSpec& component) { return component.id == componentId; }
  );
  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown component id: " + std::string(componentId));
  }

  return static_cast<std::size_t>(std::distance(preset.components.begin(), componentIterator));
}

std::size_t indexOfControlComponent(const ControlSystemsPreset& preset, const std::string_view componentId) {
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const ControlComponentSpec& component) { return component.id == componentId; }
  );
  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown component id: " + std::string(componentId));
  }

  return static_cast<std::size_t>(std::distance(preset.components.begin(), componentIterator));
}

std::size_t indexOfSemiconductorComponent(
  const SemiconductorMicroelectronicsPreset& preset,
  const std::string_view componentId
) {
  const auto componentIterator = std::find_if(
    preset.components.begin(),
    preset.components.end(),
    [componentId](const SemiconductorComponentSpec& component) { return component.id == componentId; }
  );
  if (componentIterator == preset.components.end()) {
    throw std::invalid_argument("Unknown component id: " + std::string(componentId));
  }

  return static_cast<std::size_t>(std::distance(preset.components.begin(), componentIterator));
}

double nextComponentValue(const AnalogComponentSpec& component, const double currentValue, const bool increase) {
  if (component.kind == "op-amp") {
    return currentValue + (increase ? 1.0 : -1.0);
  }

  const double multiplier = increase ? 1.1 : 0.9;
  return currentValue * multiplier;
}

double nextMixedSignalComponentValue(
  const MixedSignalComponentSpec& component,
  const double currentValue,
  const bool increase
) {
  if (component.kind == "code-bit" || component.kind == "state") {
    return increase ? 1.0 : 0.0;
  }

  if (component.kind == "analog-input" || component.kind == "threshold") {
    return currentValue + (increase ? 0.2 : -0.2);
  }

  if (component.kind == "clock" || component.kind == "frequency") {
    return currentValue * (increase ? 1.05 : 0.95);
  }

  if (component.kind == "resistor" || component.kind == "capacitor") {
    return currentValue * (increase ? 1.1 : 0.9);
  }

  return currentValue + (increase ? 1.0 : -1.0);
}

double nextRfComponentValue(const RfComponentSpec& component, const double currentValue, const bool increase) {
  if (component.kind == "modulation-index" || component.kind == "efficiency" || component.kind == "velocity-factor") {
    return currentValue + (increase ? 2.0 : -2.0);
  }

  if (component.kind == "frequency" || component.kind == "bandwidth") {
    return currentValue * (increase ? 1.05 : 0.95);
  }

  if (component.kind == "power") {
    return currentValue + (increase ? 1.0 : -1.0);
  }

  return currentValue * (increase ? 1.1 : 0.9);
}

double nextPowerComponentValue(const PowerComponentSpec& component, const double currentValue, const bool increase) {
  if (component.kind == "duty-cycle" || component.kind == "modulation-index" || component.kind == "airflow") {
    return currentValue + (increase ? 2.0 : -2.0);
  }

  if (component.kind == "temperature") {
    return currentValue + (increase ? 2.0 : -2.0);
  }

  if (component.kind == "power" || component.kind == "voltage" || component.kind == "current") {
    return currentValue * (increase ? 1.1 : 0.9);
  }

  if (component.kind == "frequency") {
    return currentValue * (increase ? 1.05 : 0.95);
  }

  return currentValue * (increase ? 1.1 : 0.9);
}

double nextBatteryComponentValue(const BatteryComponentSpec& component, const double currentValue, const bool increase) {
  if (component.kind == "state-of-charge" || component.kind == "ratio") {
    return currentValue + (increase ? 2.0 : -2.0);
  }

  if (component.kind == "temperature") {
    return currentValue + (increase ? 1.0 : -1.0);
  }

  if (component.kind == "current" || component.kind == "balance-current" || component.kind == "threshold") {
    return currentValue + (increase ? 1.0 : -1.0);
  }

  if (component.kind == "voltage") {
    return currentValue + (increase ? 0.05 : -0.05);
  }

  return currentValue * (increase ? 1.1 : 0.9);
}

double nextControlComponentValue(const ControlComponentSpec& component, const double currentValue, const bool increase) {
  if (component.kind == "gain") {
    return currentValue + (increase ? 0.1 : -0.1);
  }

  if (component.kind == "time-constant") {
    return currentValue + (increase ? 0.1 : -0.1);
  }

  if (component.kind == "amplitude" || component.kind == "limit") {
    return currentValue + (increase ? 0.05 : -0.05);
  }

  return currentValue + (increase ? 0.1 : -0.1);
}

double nextSemiconductorComponentValue(
  const SemiconductorComponentSpec& component,
  const double currentValue,
  const bool increase
) {
  if (component.kind == "voltage") {
    return currentValue + (increase ? 0.05 : -0.05);
  }

  if (component.kind == "resistance") {
    return currentValue * (increase ? 1.1 : 0.9);
  }

  if (component.kind == "current") {
    return currentValue + (increase ? 0.1 : -0.1);
  }

  if (component.kind == "transconductance") {
    return currentValue + (increase ? 1.0 : -1.0);
  }

  if (component.kind == "capacitance") {
    return currentValue + (increase ? 0.05 : -0.05);
  }

  return currentValue + (increase ? 1.0 : -1.0);
}

double nextOptoelectronicsComponentValue(
  const OptoelectronicsComponentSpec& component,
  const double currentValue,
  const bool increase
) {
  if (component.kind == "voltage") {
    return currentValue + (increase ? 0.05 : -0.05);
  }

  if (component.kind == "current") {
    return currentValue + (increase ? 0.5 : -0.5);
  }

  if (component.kind == "efficiency") {
    return currentValue + (increase ? 2.0 : -2.0);
  }

  if (component.kind == "ratio") {
    return currentValue + (increase ? 0.05 : -0.05);
  }

  if (component.kind == "distance" || component.kind == "attenuation") {
    return currentValue * (increase ? 1.1 : 0.9);
  }

  return currentValue + (increase ? 0.1 : -0.1);
}

double nextPcbComponentValue(const PcbDesignComponentSpec& component, const double currentValue, const bool increase) {
  if (
    component.kind == "width" || component.kind == "spacing" || component.kind == "dielectric" || component.kind == "clearance"
  ) {
    return currentValue + (increase ? 0.01 : -0.01);
  }

  if (component.kind == "length") {
    return currentValue + (increase ? 1.0 : -1.0);
  }

  if (component.kind == "ratio") {
    return currentValue + (increase ? 2.0 : -2.0);
  }

  if (component.kind == "capacitance") {
    return currentValue + (increase ? 1.0 : -1.0);
  }

  if (component.kind == "count") {
    return currentValue + (increase ? 1.0 : -1.0);
  }

  if (component.kind == "current") {
    return currentValue + (increase ? 0.1 : -0.1);
  }

  if (component.kind == "thickness") {
    return currentValue + (increase ? 0.1 : -0.1);
  }

  if (component.kind == "power") {
    return currentValue + (increase ? 0.1 : -0.1);
  }

  if (component.kind == "temperature") {
    return currentValue + (increase ? 1.0 : -1.0);
  }

  return currentValue + (increase ? 0.1 : -0.1);
}

}  // namespace

InteractionCommand mapInteractionKey(const SDL_Keycode keycode) {
  switch (keycode) {
    case SDLK_LEFT:
      return InteractionCommand::previousPreset;
    case SDLK_RIGHT:
      return InteractionCommand::nextPreset;
    case SDLK_UP:
      return InteractionCommand::previousComponent;
    case SDLK_DOWN:
      return InteractionCommand::nextComponent;
    case SDLK_MINUS:
      return InteractionCommand::decreaseSelectedComponent;
    case SDLK_EQUALS:
    case SDLK_PLUS:
      return InteractionCommand::increaseSelectedComponent;
    case SDLK_LEFTBRACKET:
      return InteractionCommand::decreaseDuration;
    case SDLK_RIGHTBRACKET:
      return InteractionCommand::increaseDuration;
    case SDLK_COMMA:
      return InteractionCommand::decreaseSampleCount;
    case SDLK_PERIOD:
      return InteractionCommand::increaseSampleCount;
    case SDLK_SEMICOLON:
      return InteractionCommand::decreaseSweepSampleCount;
    case SDLK_QUOTE:
      return InteractionCommand::increaseSweepSampleCount;
    case SDLK_s:
      return InteractionCommand::saveParityPack;
    case SDLK_l:
      return InteractionCommand::loadSavedParityPack;
    case SDLK_r:
      return InteractionCommand::reloadSourceParityPack;
    default:
      return InteractionCommand::none;
  }
}

bool applyInteractionCommand(InteractionState& state, const InteractionCommand command) {
  const auto& activePreset = requirePreset(state.parityPack, state.activePresetId);

  switch (command) {
    case InteractionCommand::none:
      return false;
    case InteractionCommand::previousPreset: {
      const std::size_t presetIndex = indexOfPreset(state.parityPack, state.activePresetId);
      const std::size_t nextIndex = presetIndex == 0 ? state.parityPack.presets.size() - 1 : presetIndex - 1;
      selectInteractionPreset(state, state.parityPack.presets[nextIndex].id);
      return true;
    }
    case InteractionCommand::nextPreset: {
      const std::size_t presetIndex = indexOfPreset(state.parityPack, state.activePresetId);
      const std::size_t nextIndex = (presetIndex + 1) % state.parityPack.presets.size();
      selectInteractionPreset(state, state.parityPack.presets[nextIndex].id);
      return true;
    }
    case InteractionCommand::previousComponent: {
      const std::size_t componentIndex = indexOfComponent(activePreset, state.selectedComponentId);
      const std::size_t nextIndex = componentIndex == 0 ? activePreset.components.size() - 1 : componentIndex - 1;
      selectInteractionComponent(state, activePreset.components[nextIndex].id);
      return true;
    }
    case InteractionCommand::nextComponent: {
      const std::size_t componentIndex = indexOfComponent(activePreset, state.selectedComponentId);
      const std::size_t nextIndex = (componentIndex + 1) % activePreset.components.size();
      selectInteractionComponent(state, activePreset.components[nextIndex].id);
      return true;
    }
    case InteractionCommand::decreaseSelectedComponent:
    case InteractionCommand::increaseSelectedComponent: {
      const auto& selectedComponent = getSelectedInteractionComponent(state);
      const auto overrideIterator = state.componentOverrides.find(selectedComponent.id);
      const double currentValue = overrideIterator == state.componentOverrides.end() ? selectedComponent.value : overrideIterator->second;
      setComponentOverride(
        state,
        selectedComponent.id,
        nextComponentValue(selectedComponent, currentValue, command == InteractionCommand::increaseSelectedComponent)
      );
      return true;
    }
    case InteractionCommand::decreaseDuration:
      setWaveformSettings(state, state.settings.durationMs - 2.0, state.settings.sampleCount);
      return true;
    case InteractionCommand::increaseDuration:
      setWaveformSettings(state, state.settings.durationMs + 2.0, state.settings.sampleCount);
      return true;
    case InteractionCommand::decreaseSampleCount:
      setWaveformSettings(state, state.settings.durationMs, state.settings.sampleCount - 16);
      return true;
    case InteractionCommand::increaseSampleCount:
      setWaveformSettings(state, state.settings.durationMs, state.settings.sampleCount + 16);
      return true;
    case InteractionCommand::decreaseSweepSampleCount:
    case InteractionCommand::increaseSweepSampleCount:
    case InteractionCommand::saveParityPack:
    case InteractionCommand::loadSavedParityPack:
    case InteractionCommand::reloadSourceParityPack:
      return false;
  }

  return false;
}

std::string buildInteractionControlsSummary(const InteractionState& state) {
  const auto& selectedComponent = getSelectedInteractionComponent(state);
  std::ostringstream stream;
  stream
    << "Preset " << state.activePresetId
    << " | Component " << selectedComponent.label
    << " | Duration " << state.settings.durationMs << " ms"
    << " | Samples " << state.settings.sampleCount
    << " | Keys: Left/Right preset, Up/Down component, -/+ value, [/] duration, ,/. samples, S save, L load export, R reload source";
  return stream.str();
}

std::string buildInteractionRuntimeStatus(const InteractionState& state, const InteractionSnapshot& snapshot) {
  const auto& selectedComponent = getSelectedInteractionComponent(state);
  const double selectedValue = effectiveComponentValue(state, selectedComponent.id);

  std::ostringstream stream;
  stream << std::fixed << std::setprecision(3);
  stream
    << "Preset " << snapshot.selectedPreset.id
    << " | Component " << selectedComponent.label << "=" << selectedValue << " " << selectedComponent.unit
    << " | Duration " << state.settings.durationMs << " ms"
    << " | Samples " << state.settings.sampleCount;

  if (!snapshot.metrics.empty()) {
    stream << " | Metrics ";
    for (std::size_t index = 0; index < snapshot.metrics.size(); index += 1) {
      if (index > 0) {
        stream << "; ";
      }

      const auto& metric = snapshot.metrics[index];
      stream << metric.label << '=' << metric.value << ' ' << metric.unit;
    }
  }

  return stream.str();
}

bool applyMixedSignalInteractionCommand(MixedSignalInteractionState& state, const InteractionCommand command) {
  const auto& activePreset = requireMixedSignalPreset(state.parityPack, state.activePresetId);

  switch (command) {
    case InteractionCommand::none:
      return false;
    case InteractionCommand::previousPreset: {
      const auto presetIndex = indexOfMixedSignalPreset(state.parityPack, state.activePresetId);
      const auto nextIndex = presetIndex == 0 ? state.parityPack.presets.size() - 1 : presetIndex - 1;
      selectMixedSignalInteractionPreset(state, state.parityPack.presets[nextIndex].id);
      return true;
    }
    case InteractionCommand::nextPreset: {
      const auto presetIndex = indexOfMixedSignalPreset(state.parityPack, state.activePresetId);
      const auto nextIndex = (presetIndex + 1) % state.parityPack.presets.size();
      selectMixedSignalInteractionPreset(state, state.parityPack.presets[nextIndex].id);
      return true;
    }
    case InteractionCommand::previousComponent: {
      const auto componentIndex = indexOfMixedSignalComponent(activePreset, state.selectedComponentId);
      const auto nextIndex = componentIndex == 0 ? activePreset.components.size() - 1 : componentIndex - 1;
      selectMixedSignalInteractionComponent(state, activePreset.components[nextIndex].id);
      return true;
    }
    case InteractionCommand::nextComponent: {
      const auto componentIndex = indexOfMixedSignalComponent(activePreset, state.selectedComponentId);
      const auto nextIndex = (componentIndex + 1) % activePreset.components.size();
      selectMixedSignalInteractionComponent(state, activePreset.components[nextIndex].id);
      return true;
    }
    case InteractionCommand::decreaseSelectedComponent:
    case InteractionCommand::increaseSelectedComponent: {
      const auto& selectedComponent = getSelectedMixedSignalInteractionComponent(state);
      const auto overrideIterator = state.componentOverrides.find(selectedComponent.id);
      const auto currentValue = overrideIterator == state.componentOverrides.end() ? selectedComponent.value : overrideIterator->second;
      setMixedSignalComponentOverride(
        state,
        selectedComponent.id,
        nextMixedSignalComponentValue(selectedComponent, currentValue, command == InteractionCommand::increaseSelectedComponent)
      );
      return true;
    }
    case InteractionCommand::decreaseDuration:
      setMixedSignalWaveformSettings(state, state.settings.durationUs - 10.0, state.settings.sampleCount);
      return true;
    case InteractionCommand::increaseDuration:
      setMixedSignalWaveformSettings(state, state.settings.durationUs + 10.0, state.settings.sampleCount);
      return true;
    case InteractionCommand::decreaseSampleCount:
      setMixedSignalWaveformSettings(state, state.settings.durationUs, state.settings.sampleCount - 8U);
      return true;
    case InteractionCommand::increaseSampleCount:
      setMixedSignalWaveformSettings(state, state.settings.durationUs, state.settings.sampleCount + 8U);
      return true;
    case InteractionCommand::decreaseSweepSampleCount:
    case InteractionCommand::increaseSweepSampleCount:
    case InteractionCommand::saveParityPack:
    case InteractionCommand::loadSavedParityPack:
    case InteractionCommand::reloadSourceParityPack:
      return false;
  }

  return false;
}

std::string buildMixedSignalInteractionControlsSummary(const MixedSignalInteractionState& state) {
  const auto& selectedComponent = getSelectedMixedSignalInteractionComponent(state);
  std::ostringstream stream;
  stream
    << "Preset " << state.activePresetId
    << " | Component " << selectedComponent.label
    << " | Duration " << state.settings.durationUs << " us"
    << " | Samples " << state.settings.sampleCount
    << " | Keys: Left/Right preset, Up/Down component, -/+ value, [/] duration, ,/. samples, S save, L load export, R reload source";
  return stream.str();
}

std::string buildMixedSignalInteractionRuntimeStatus(
  const MixedSignalInteractionState& state,
  const MixedSignalInteractionSnapshot& snapshot
) {
  const auto& selectedComponent = getSelectedMixedSignalInteractionComponent(state);
  const auto selectedValue = effectiveMixedSignalComponentValue(state, selectedComponent.id);

  std::ostringstream stream;
  stream << std::fixed << std::setprecision(3);
  stream
    << "Preset " << snapshot.selectedPreset.id
    << " | Component " << selectedComponent.label << '=' << selectedValue << ' ' << selectedComponent.unit
    << " | Duration " << state.settings.durationUs << " us"
    << " | Samples " << state.settings.sampleCount;

  if (!snapshot.metrics.empty()) {
    stream << " | Metrics ";
    for (std::size_t index = 0; index < snapshot.metrics.size(); index += 1) {
      if (index > 0) {
        stream << "; ";
      }

      const auto& metric = snapshot.metrics[index];
      stream << metric.label << '=' << metric.value << ' ' << metric.unit;
    }
  }

  return stream.str();
}

bool applyRfInteractionCommand(RfInteractionState& state, const InteractionCommand command) {
  const auto& activePreset = requireRfPreset(state.parityPack, state.activePresetId);

  switch (command) {
    case InteractionCommand::none:
      return false;
    case InteractionCommand::previousPreset: {
      const auto presetIndex = indexOfRfPreset(state.parityPack, state.activePresetId);
      const auto nextIndex = presetIndex == 0 ? state.parityPack.presets.size() - 1 : presetIndex - 1;
      selectRfInteractionPreset(state, state.parityPack.presets[nextIndex].id);
      return true;
    }
    case InteractionCommand::nextPreset: {
      const auto presetIndex = indexOfRfPreset(state.parityPack, state.activePresetId);
      const auto nextIndex = (presetIndex + 1) % state.parityPack.presets.size();
      selectRfInteractionPreset(state, state.parityPack.presets[nextIndex].id);
      return true;
    }
    case InteractionCommand::previousComponent: {
      const auto componentIndex = indexOfRfComponent(activePreset, state.selectedComponentId);
      const auto nextIndex = componentIndex == 0 ? activePreset.components.size() - 1 : componentIndex - 1;
      selectRfInteractionComponent(state, activePreset.components[nextIndex].id);
      return true;
    }
    case InteractionCommand::nextComponent: {
      const auto componentIndex = indexOfRfComponent(activePreset, state.selectedComponentId);
      const auto nextIndex = (componentIndex + 1) % activePreset.components.size();
      selectRfInteractionComponent(state, activePreset.components[nextIndex].id);
      return true;
    }
    case InteractionCommand::decreaseSelectedComponent:
    case InteractionCommand::increaseSelectedComponent: {
      const auto& selectedComponent = getSelectedRfInteractionComponent(state);
      const auto overrideIterator = state.componentOverrides.find(selectedComponent.id);
      const auto currentValue = overrideIterator == state.componentOverrides.end() ? selectedComponent.value : overrideIterator->second;
      setRfComponentOverride(
        state,
        selectedComponent.id,
        nextRfComponentValue(selectedComponent, currentValue, command == InteractionCommand::increaseSelectedComponent)
      );
      return true;
    }
    case InteractionCommand::decreaseDuration:
      setRfAnalysisSettings(state, state.settings.durationNs - 2.0, state.settings.waveformSampleCount, state.settings.sweepSampleCount);
      return true;
    case InteractionCommand::increaseDuration:
      setRfAnalysisSettings(state, state.settings.durationNs + 2.0, state.settings.waveformSampleCount, state.settings.sweepSampleCount);
      return true;
    case InteractionCommand::decreaseSampleCount:
      setRfAnalysisSettings(state, state.settings.durationNs, state.settings.waveformSampleCount - 8U, state.settings.sweepSampleCount);
      return true;
    case InteractionCommand::increaseSampleCount:
      setRfAnalysisSettings(state, state.settings.durationNs, state.settings.waveformSampleCount + 8U, state.settings.sweepSampleCount);
      return true;
    case InteractionCommand::decreaseSweepSampleCount:
      setRfAnalysisSettings(state, state.settings.durationNs, state.settings.waveformSampleCount, state.settings.sweepSampleCount - 4U);
      return true;
    case InteractionCommand::increaseSweepSampleCount:
      setRfAnalysisSettings(state, state.settings.durationNs, state.settings.waveformSampleCount, state.settings.sweepSampleCount + 4U);
      return true;
    case InteractionCommand::saveParityPack:
    case InteractionCommand::loadSavedParityPack:
    case InteractionCommand::reloadSourceParityPack:
      return false;
  }

  return false;
}

std::string buildRfInteractionControlsSummary(const RfInteractionState& state) {
  const auto& selectedComponent = getSelectedRfInteractionComponent(state);
  std::ostringstream stream;
  stream
    << "Preset " << state.activePresetId
    << " | Component " << selectedComponent.label
    << " | Duration " << state.settings.durationNs << " ns"
    << " | Waveform Samples " << state.settings.waveformSampleCount
    << " | Sweep Samples " << state.settings.sweepSampleCount
    << " | Keys: Left/Right preset, Up/Down component, -/+ value, [/] duration, ,/. waveform samples, ;/' sweep samples, S save, L load export, R reload source";
  return stream.str();
}

std::string buildRfInteractionRuntimeStatus(
  const RfInteractionState& state,
  const RfInteractionSnapshot& snapshot
) {
  const auto& selectedComponent = getSelectedRfInteractionComponent(state);
  const auto selectedValue = effectiveRfComponentValue(state, selectedComponent.id);

  std::ostringstream stream;
  stream << std::fixed << std::setprecision(3);
  stream
    << "Preset " << snapshot.selectedPreset.id
    << " | Component " << selectedComponent.label << '=' << selectedValue << ' ' << selectedComponent.unit
    << " | Duration " << state.settings.durationNs << " ns"
    << " | Waveform Samples " << state.settings.waveformSampleCount
    << " | Sweep Samples " << state.settings.sweepSampleCount;

  if (!snapshot.metrics.empty()) {
    stream << " | Metrics ";
    for (std::size_t index = 0; index < snapshot.metrics.size(); index += 1) {
      if (index > 0) {
        stream << "; ";
      }

      const auto& metric = snapshot.metrics[index];
      stream << metric.label << '=' << metric.value << ' ' << metric.unit;
    }
  }

  return stream.str();
}

bool applyPowerInteractionCommand(PowerInteractionState& state, const InteractionCommand command) {
  const auto& activePreset = requirePowerPreset(state.parityPack, state.activePresetId);

  switch (command) {
    case InteractionCommand::none:
      return false;
    case InteractionCommand::previousPreset: {
      const auto presetIndex = indexOfPowerPreset(state.parityPack, state.activePresetId);
      const auto nextIndex = presetIndex == 0 ? state.parityPack.presets.size() - 1 : presetIndex - 1;
      selectPowerInteractionPreset(state, state.parityPack.presets[nextIndex].id);
      return true;
    }
    case InteractionCommand::nextPreset: {
      const auto presetIndex = indexOfPowerPreset(state.parityPack, state.activePresetId);
      const auto nextIndex = (presetIndex + 1) % state.parityPack.presets.size();
      selectPowerInteractionPreset(state, state.parityPack.presets[nextIndex].id);
      return true;
    }
    case InteractionCommand::previousComponent: {
      const auto componentIndex = indexOfPowerComponent(activePreset, state.selectedComponentId);
      const auto nextIndex = componentIndex == 0 ? activePreset.components.size() - 1 : componentIndex - 1;
      selectPowerInteractionComponent(state, activePreset.components[nextIndex].id);
      return true;
    }
    case InteractionCommand::nextComponent: {
      const auto componentIndex = indexOfPowerComponent(activePreset, state.selectedComponentId);
      const auto nextIndex = (componentIndex + 1) % activePreset.components.size();
      selectPowerInteractionComponent(state, activePreset.components[nextIndex].id);
      return true;
    }
    case InteractionCommand::decreaseSelectedComponent:
    case InteractionCommand::increaseSelectedComponent: {
      const auto& selectedComponent = getSelectedPowerInteractionComponent(state);
      const auto overrideIterator = state.componentOverrides.find(selectedComponent.id);
      const auto currentValue = overrideIterator == state.componentOverrides.end() ? selectedComponent.value : overrideIterator->second;
      setPowerComponentOverride(
        state,
        selectedComponent.id,
        nextPowerComponentValue(selectedComponent, currentValue, command == InteractionCommand::increaseSelectedComponent)
      );
      return true;
    }
    case InteractionCommand::decreaseDuration:
      setPowerWaveformSettings(state, state.settings.durationUs - 10.0, state.settings.sampleCount);
      return true;
    case InteractionCommand::increaseDuration:
      setPowerWaveformSettings(state, state.settings.durationUs + 10.0, state.settings.sampleCount);
      return true;
    case InteractionCommand::decreaseSampleCount:
      setPowerWaveformSettings(state, state.settings.durationUs, state.settings.sampleCount - 8U);
      return true;
    case InteractionCommand::increaseSampleCount:
      setPowerWaveformSettings(state, state.settings.durationUs, state.settings.sampleCount + 8U);
      return true;
    case InteractionCommand::decreaseSweepSampleCount:
    case InteractionCommand::increaseSweepSampleCount:
    case InteractionCommand::saveParityPack:
    case InteractionCommand::loadSavedParityPack:
    case InteractionCommand::reloadSourceParityPack:
      return false;
  }

  return false;
}

std::string buildPowerInteractionControlsSummary(const PowerInteractionState& state) {
  const auto& selectedComponent = getSelectedPowerInteractionComponent(state);
  std::ostringstream stream;
  stream
    << "Preset " << state.activePresetId
    << " | Component " << selectedComponent.label
    << " | Duration " << state.settings.durationUs << " us"
    << " | Samples " << state.settings.sampleCount
    << " | Keys: Left/Right preset, Up/Down component, -/+ value, [/] duration, ,/. samples, S save, L load export, R reload source";
  return stream.str();
}

std::string buildPowerInteractionRuntimeStatus(
  const PowerInteractionState& state,
  const PowerInteractionSnapshot& snapshot
) {
  const auto& selectedComponent = getSelectedPowerInteractionComponent(state);
  const auto selectedValue = effectivePowerComponentValue(state, selectedComponent.id);

  std::ostringstream stream;
  stream << std::fixed << std::setprecision(3);
  stream
    << "Preset " << snapshot.selectedPreset.id
    << " | Component " << selectedComponent.label << '=' << selectedValue << ' ' << selectedComponent.unit
    << " | Duration " << state.settings.durationUs << " us"
    << " | Samples " << state.settings.sampleCount;

  if (!snapshot.metrics.empty()) {
    stream << " | Metrics ";
    for (std::size_t index = 0; index < snapshot.metrics.size(); index += 1) {
      if (index > 0) {
        stream << "; ";
      }

      const auto& metric = snapshot.metrics[index];
      stream << metric.label << '=' << metric.value << ' ' << metric.unit;
    }
  }

  return stream.str();
}

bool applyBatteryInteractionCommand(BatteryInteractionState& state, const InteractionCommand command) {
  const auto& activePreset = requireBatteryPreset(state.parityPack, state.activePresetId);

  switch (command) {
    case InteractionCommand::none:
      return false;
    case InteractionCommand::previousPreset: {
      const auto presetIndex = indexOfBatteryPreset(state.parityPack, state.activePresetId);
      const auto nextIndex = presetIndex == 0 ? state.parityPack.presets.size() - 1 : presetIndex - 1;
      selectBatteryInteractionPreset(state, state.parityPack.presets[nextIndex].id);
      return true;
    }
    case InteractionCommand::nextPreset: {
      const auto presetIndex = indexOfBatteryPreset(state.parityPack, state.activePresetId);
      const auto nextIndex = (presetIndex + 1) % state.parityPack.presets.size();
      selectBatteryInteractionPreset(state, state.parityPack.presets[nextIndex].id);
      return true;
    }
    case InteractionCommand::previousComponent: {
      const auto componentIndex = indexOfBatteryComponent(activePreset, state.selectedComponentId);
      const auto nextIndex = componentIndex == 0 ? activePreset.components.size() - 1 : componentIndex - 1;
      selectBatteryInteractionComponent(state, activePreset.components[nextIndex].id);
      return true;
    }
    case InteractionCommand::nextComponent: {
      const auto componentIndex = indexOfBatteryComponent(activePreset, state.selectedComponentId);
      const auto nextIndex = (componentIndex + 1) % activePreset.components.size();
      selectBatteryInteractionComponent(state, activePreset.components[nextIndex].id);
      return true;
    }
    case InteractionCommand::decreaseSelectedComponent:
    case InteractionCommand::increaseSelectedComponent: {
      const auto& selectedComponent = getSelectedBatteryInteractionComponent(state);
      const auto overrideIterator = state.componentOverrides.find(selectedComponent.id);
      const auto currentValue = overrideIterator == state.componentOverrides.end() ? selectedComponent.value : overrideIterator->second;
      setBatteryComponentOverride(
        state,
        selectedComponent.id,
        nextBatteryComponentValue(selectedComponent, currentValue, command == InteractionCommand::increaseSelectedComponent)
      );
      return true;
    }
    case InteractionCommand::decreaseDuration:
      setBatteryWaveformSettings(state, state.settings.durationMs - 10.0, state.settings.sampleCount);
      return true;
    case InteractionCommand::increaseDuration:
      setBatteryWaveformSettings(state, state.settings.durationMs + 10.0, state.settings.sampleCount);
      return true;
    case InteractionCommand::decreaseSampleCount:
      setBatteryWaveformSettings(state, state.settings.durationMs, state.settings.sampleCount - 8U);
      return true;
    case InteractionCommand::increaseSampleCount:
      setBatteryWaveformSettings(state, state.settings.durationMs, state.settings.sampleCount + 8U);
      return true;
    case InteractionCommand::decreaseSweepSampleCount:
    case InteractionCommand::increaseSweepSampleCount:
    case InteractionCommand::saveParityPack:
    case InteractionCommand::loadSavedParityPack:
    case InteractionCommand::reloadSourceParityPack:
      return false;
  }

  return false;
}

std::string buildBatteryInteractionControlsSummary(const BatteryInteractionState& state) {
  const auto& selectedComponent = getSelectedBatteryInteractionComponent(state);
  std::ostringstream stream;
  stream
    << "Preset " << state.activePresetId
    << " | Component " << selectedComponent.label
    << " | Duration " << state.settings.durationMs << " ms"
    << " | Samples " << state.settings.sampleCount
    << " | Keys: Left/Right preset, Up/Down component, -/+ value, [/] duration, ,/. samples, S save, L load export, R reload source";
  return stream.str();
}

std::string buildBatteryInteractionRuntimeStatus(
  const BatteryInteractionState& state,
  const BatteryInteractionSnapshot& snapshot
) {
  const auto& selectedComponent = getSelectedBatteryInteractionComponent(state);
  const auto selectedValue = effectiveBatteryComponentValue(state, selectedComponent.id);

  std::ostringstream stream;
  stream << std::fixed << std::setprecision(3);
  stream
    << "Preset " << snapshot.selectedPreset.id
    << " | Component " << selectedComponent.label << '=' << selectedValue << ' ' << selectedComponent.unit
    << " | Duration " << state.settings.durationMs << " ms"
    << " | Samples " << state.settings.sampleCount;

  if (!snapshot.metrics.empty()) {
    stream << " | Metrics ";
    for (std::size_t index = 0; index < snapshot.metrics.size(); index += 1) {
      if (index > 0) {
        stream << "; ";
      }

      const auto& metric = snapshot.metrics[index];
      stream << metric.label << '=' << metric.value << ' ' << metric.unit;
    }
  }

  return stream.str();
}

bool applyControlInteractionCommand(ControlInteractionState& state, const InteractionCommand command) {
  const auto& activePreset = requireControlPreset(state.parityPack, state.activePresetId);

  switch (command) {
    case InteractionCommand::none:
      return false;
    case InteractionCommand::previousPreset: {
      const auto presetIndex = indexOfControlPreset(state.parityPack, state.activePresetId);
      const auto nextIndex = presetIndex == 0 ? state.parityPack.presets.size() - 1 : presetIndex - 1;
      selectControlInteractionPreset(state, state.parityPack.presets[nextIndex].id);
      return true;
    }
    case InteractionCommand::nextPreset: {
      const auto presetIndex = indexOfControlPreset(state.parityPack, state.activePresetId);
      const auto nextIndex = (presetIndex + 1) % state.parityPack.presets.size();
      selectControlInteractionPreset(state, state.parityPack.presets[nextIndex].id);
      return true;
    }
    case InteractionCommand::previousComponent: {
      const auto componentIndex = indexOfControlComponent(activePreset, state.selectedComponentId);
      const auto nextIndex = componentIndex == 0 ? activePreset.components.size() - 1 : componentIndex - 1;
      selectControlInteractionComponent(state, activePreset.components[nextIndex].id);
      return true;
    }
    case InteractionCommand::nextComponent: {
      const auto componentIndex = indexOfControlComponent(activePreset, state.selectedComponentId);
      const auto nextIndex = (componentIndex + 1) % activePreset.components.size();
      selectControlInteractionComponent(state, activePreset.components[nextIndex].id);
      return true;
    }
    case InteractionCommand::decreaseSelectedComponent:
    case InteractionCommand::increaseSelectedComponent: {
      const auto& selectedComponent = getSelectedControlInteractionComponent(state);
      const auto overrideIterator = state.componentOverrides.find(selectedComponent.id);
      const auto currentValue = overrideIterator == state.componentOverrides.end() ? selectedComponent.value : overrideIterator->second;
      setControlComponentOverride(
        state,
        selectedComponent.id,
        nextControlComponentValue(selectedComponent, currentValue, command == InteractionCommand::increaseSelectedComponent)
      );
      return true;
    }
    case InteractionCommand::decreaseDuration:
      setControlWaveformSettings(state, state.settings.durationMs - 500.0, state.settings.sampleCount);
      return true;
    case InteractionCommand::increaseDuration:
      setControlWaveformSettings(state, state.settings.durationMs + 500.0, state.settings.sampleCount);
      return true;
    case InteractionCommand::decreaseSampleCount:
      setControlWaveformSettings(state, state.settings.durationMs, state.settings.sampleCount - 8U);
      return true;
    case InteractionCommand::increaseSampleCount:
      setControlWaveformSettings(state, state.settings.durationMs, state.settings.sampleCount + 8U);
      return true;
    case InteractionCommand::decreaseSweepSampleCount:
    case InteractionCommand::increaseSweepSampleCount:
    case InteractionCommand::saveParityPack:
    case InteractionCommand::loadSavedParityPack:
    case InteractionCommand::reloadSourceParityPack:
      return false;
  }

  return false;
}

std::string buildControlInteractionControlsSummary(const ControlInteractionState& state) {
  const auto& selectedComponent = getSelectedControlInteractionComponent(state);
  std::ostringstream stream;
  stream
    << "Preset " << state.activePresetId
    << " | Component " << selectedComponent.label
    << " | Duration " << state.settings.durationMs << " ms"
    << " | Samples " << state.settings.sampleCount
    << " | Keys: Left/Right preset, Up/Down component, -/+ value, [/] duration, ,/. samples, S save, L load export, R reload source";
  return stream.str();
}

std::string buildControlInteractionRuntimeStatus(
  const ControlInteractionState& state,
  const ControlInteractionSnapshot& snapshot
) {
  const auto& selectedComponent = getSelectedControlInteractionComponent(state);
  const auto selectedValue = effectiveControlComponentValue(state, selectedComponent.id);

  std::ostringstream stream;
  stream << std::fixed << std::setprecision(3);
  stream
    << "Preset " << snapshot.selectedPreset.id
    << " | Component " << selectedComponent.label << '=' << selectedValue << ' ' << selectedComponent.unit
    << " | Duration " << state.settings.durationMs << " ms"
    << " | Samples " << state.settings.sampleCount;

  if (!snapshot.metrics.empty()) {
    stream << " | Metrics ";
    for (std::size_t index = 0; index < snapshot.metrics.size(); index += 1) {
      if (index > 0) {
        stream << "; ";
      }

      const auto& metric = snapshot.metrics[index];
      stream << metric.label << '=' << metric.value << ' ' << metric.unit;
    }
  }

  return stream.str();
}

bool applySemiconductorInteractionCommand(SemiconductorInteractionState& state, const InteractionCommand command) {
  const auto& activePreset = requireSemiconductorPreset(state.parityPack, state.activePresetId);

  switch (command) {
    case InteractionCommand::none:
      return false;
    case InteractionCommand::previousPreset: {
      const std::size_t presetIndex = indexOfSemiconductorPreset(state.parityPack, state.activePresetId);
      const std::size_t nextIndex = presetIndex == 0 ? state.parityPack.presets.size() - 1 : presetIndex - 1;
      selectSemiconductorInteractionPreset(state, state.parityPack.presets[nextIndex].id);
      return true;
    }
    case InteractionCommand::nextPreset: {
      const std::size_t presetIndex = indexOfSemiconductorPreset(state.parityPack, state.activePresetId);
      const std::size_t nextIndex = (presetIndex + 1) % state.parityPack.presets.size();
      selectSemiconductorInteractionPreset(state, state.parityPack.presets[nextIndex].id);
      return true;
    }
    case InteractionCommand::previousComponent: {
      const std::size_t componentIndex = indexOfSemiconductorComponent(activePreset, state.selectedComponentId);
      const std::size_t nextIndex = componentIndex == 0 ? activePreset.components.size() - 1 : componentIndex - 1;
      selectSemiconductorInteractionComponent(state, activePreset.components[nextIndex].id);
      return true;
    }
    case InteractionCommand::nextComponent: {
      const std::size_t componentIndex = indexOfSemiconductorComponent(activePreset, state.selectedComponentId);
      const std::size_t nextIndex = (componentIndex + 1) % activePreset.components.size();
      selectSemiconductorInteractionComponent(state, activePreset.components[nextIndex].id);
      return true;
    }
    case InteractionCommand::decreaseSelectedComponent:
    case InteractionCommand::increaseSelectedComponent: {
      const auto& component = getSelectedSemiconductorInteractionComponent(state);
      const auto currentValue = effectiveSemiconductorComponentValue(state, component.id);
      const auto nextValue = nextSemiconductorComponentValue(
        component,
        currentValue,
        command == InteractionCommand::increaseSelectedComponent
      );
      setSemiconductorComponentOverride(state, component.id, nextValue);
      return true;
    }
    case InteractionCommand::decreaseDuration:
      setSemiconductorWaveformSettings(state, state.settings.durationMs - 500.0, state.settings.sampleCount);
      return true;
    case InteractionCommand::increaseDuration:
      setSemiconductorWaveformSettings(state, state.settings.durationMs + 500.0, state.settings.sampleCount);
      return true;
    case InteractionCommand::decreaseSampleCount:
      setSemiconductorWaveformSettings(state, state.settings.durationMs, state.settings.sampleCount - 8U);
      return true;
    case InteractionCommand::increaseSampleCount:
      setSemiconductorWaveformSettings(state, state.settings.durationMs, state.settings.sampleCount + 8U);
      return true;
    case InteractionCommand::decreaseSweepSampleCount:
    case InteractionCommand::increaseSweepSampleCount:
    case InteractionCommand::saveParityPack:
    case InteractionCommand::loadSavedParityPack:
    case InteractionCommand::reloadSourceParityPack:
      return false;
  }

  return false;
}

std::string buildSemiconductorInteractionControlsSummary(const SemiconductorInteractionState& state) {
  const auto& selectedComponent = getSelectedSemiconductorInteractionComponent(state);
  std::ostringstream stream;
  stream
    << "Preset " << state.activePresetId
    << " | Component " << selectedComponent.label
    << " | Duration " << state.settings.durationMs << " ms"
    << " | Samples " << state.settings.sampleCount
    << " | Keys: Left/Right preset, Up/Down component, -/+ value, [/] duration, ,/. samples, S save, L load export, R reload source";
  return stream.str();
}

std::string buildSemiconductorInteractionRuntimeStatus(
  const SemiconductorInteractionState& state,
  const SemiconductorInteractionSnapshot& snapshot
) {
  const auto& selectedComponent = getSelectedSemiconductorInteractionComponent(state);
  const auto selectedValue = effectiveSemiconductorComponentValue(state, selectedComponent.id);

  std::ostringstream stream;
  stream << std::fixed << std::setprecision(3);
  stream
    << "Preset " << snapshot.selectedPreset.id
    << " | Component " << selectedComponent.label << '=' << selectedValue << ' ' << selectedComponent.unit
    << " | Duration " << state.settings.durationMs << " ms"
    << " | Samples " << state.settings.sampleCount;

  if (!snapshot.metrics.empty()) {
    stream << " | Metrics ";
    for (std::size_t index = 0; index < snapshot.metrics.size(); index += 1) {
      if (index > 0) {
        stream << "; ";
      }

      const auto& metric = snapshot.metrics[index];
      stream << metric.label << '=' << metric.value << ' ' << metric.unit;
    }
  }

  return stream.str();
}

bool applyOptoelectronicsInteractionCommand(OptoelectronicsInteractionState& state, const InteractionCommand command) {
  const auto presetIterator = std::find_if(
    state.parityPack.presets.begin(),
    state.parityPack.presets.end(),
    [&state](const OptoelectronicsPhotonicsPreset& preset) { return preset.id == state.activePresetId; }
  );
  if (presetIterator == state.parityPack.presets.end()) {
    throw std::invalid_argument("Unknown preset id: " + state.activePresetId);
  }

  switch (command) {
    case InteractionCommand::none:
      return false;
    case InteractionCommand::previousPreset: {
      const auto presetIndex = static_cast<std::size_t>(std::distance(state.parityPack.presets.begin(), presetIterator));
      const auto nextIndex = presetIndex == 0 ? state.parityPack.presets.size() - 1 : presetIndex - 1;
      selectOptoelectronicsInteractionPreset(state, state.parityPack.presets[nextIndex].id);
      return true;
    }
    case InteractionCommand::nextPreset: {
      const auto presetIndex = static_cast<std::size_t>(std::distance(state.parityPack.presets.begin(), presetIterator));
      const auto nextIndex = (presetIndex + 1) % state.parityPack.presets.size();
      selectOptoelectronicsInteractionPreset(state, state.parityPack.presets[nextIndex].id);
      return true;
    }
    case InteractionCommand::previousComponent:
    case InteractionCommand::nextComponent: {
      const auto componentIterator = std::find_if(
        presetIterator->components.begin(),
        presetIterator->components.end(),
        [&state](const OptoelectronicsComponentSpec& component) { return component.id == state.selectedComponentId; }
      );
      if (componentIterator == presetIterator->components.end()) {
        throw std::invalid_argument("Unknown component id: " + state.selectedComponentId);
      }

      const auto componentIndex = static_cast<std::size_t>(std::distance(presetIterator->components.begin(), componentIterator));
      const auto nextIndex = command == InteractionCommand::previousComponent
        ? (componentIndex == 0 ? presetIterator->components.size() - 1 : componentIndex - 1)
        : (componentIndex + 1) % presetIterator->components.size();
      selectOptoelectronicsInteractionComponent(state, presetIterator->components[nextIndex].id);
      return true;
    }
    case InteractionCommand::decreaseSelectedComponent:
    case InteractionCommand::increaseSelectedComponent: {
      const auto& component = getSelectedOptoelectronicsInteractionComponent(state);
      const auto currentValue = effectiveOptoelectronicsComponentValue(state, component.id);
      const auto nextValue = nextOptoelectronicsComponentValue(
        component,
        currentValue,
        command == InteractionCommand::increaseSelectedComponent
      );
      setOptoelectronicsComponentOverride(state, component.id, nextValue);
      return true;
    }
    case InteractionCommand::decreaseDuration:
      setOptoelectronicsWaveformSettings(state, state.settings.durationMs - 500.0, state.settings.sampleCount);
      return true;
    case InteractionCommand::increaseDuration:
      setOptoelectronicsWaveformSettings(state, state.settings.durationMs + 500.0, state.settings.sampleCount);
      return true;
    case InteractionCommand::decreaseSampleCount:
      setOptoelectronicsWaveformSettings(state, state.settings.durationMs, state.settings.sampleCount - 8U);
      return true;
    case InteractionCommand::increaseSampleCount:
      setOptoelectronicsWaveformSettings(state, state.settings.durationMs, state.settings.sampleCount + 8U);
      return true;
    case InteractionCommand::decreaseSweepSampleCount:
    case InteractionCommand::increaseSweepSampleCount:
    case InteractionCommand::saveParityPack:
    case InteractionCommand::loadSavedParityPack:
    case InteractionCommand::reloadSourceParityPack:
      return false;
  }

  return false;
}

std::string buildOptoelectronicsInteractionControlsSummary(const OptoelectronicsInteractionState& state) {
  const auto& selectedComponent = getSelectedOptoelectronicsInteractionComponent(state);
  std::ostringstream stream;
  stream
    << "Preset " << state.activePresetId
    << " | Component " << selectedComponent.label
    << " | Duration " << state.settings.durationMs << " ms"
    << " | Samples " << state.settings.sampleCount
    << " | Keys: Left/Right preset, Up/Down component, -/+ value, [/] duration, ,/. samples, S save, L load export, R reload source";
  return stream.str();
}

std::string buildOptoelectronicsInteractionRuntimeStatus(
  const OptoelectronicsInteractionState& state,
  const OptoelectronicsInteractionSnapshot& snapshot
) {
  const auto& selectedComponent = getSelectedOptoelectronicsInteractionComponent(state);
  const auto selectedValue = effectiveOptoelectronicsComponentValue(state, selectedComponent.id);

  std::ostringstream stream;
  stream << std::fixed << std::setprecision(3);
  stream
    << "Preset " << snapshot.selectedPreset.id
    << " | Component " << selectedComponent.label << '=' << selectedValue << ' ' << selectedComponent.unit
    << " | Duration " << state.settings.durationMs << " ms"
    << " | Samples " << state.settings.sampleCount;

  if (!snapshot.metrics.empty()) {
    stream << " | Metrics ";
    for (std::size_t index = 0; index < snapshot.metrics.size(); index += 1) {
      if (index > 0) {
        stream << "; ";
      }

      const auto& metric = snapshot.metrics[index];
      stream << metric.label << '=' << metric.value << ' ' << metric.unit;
    }
  }

  return stream.str();
}

bool applyPcbInteractionCommand(PcbInteractionState& state, const InteractionCommand command) {
  const auto& preset = requirePcbPreset(state.parityPack, state.activePresetId);

  switch (command) {
    case InteractionCommand::none:
      return false;
    case InteractionCommand::previousPreset: {
      const auto presetIterator = std::find_if(
        state.parityPack.presets.begin(),
        state.parityPack.presets.end(),
        [&state](const PcbDesignPreset& candidate) { return candidate.id == state.activePresetId; }
      );
      const auto presetIndex = static_cast<std::size_t>(std::distance(state.parityPack.presets.begin(), presetIterator));
      const auto nextIndex = presetIndex == 0 ? state.parityPack.presets.size() - 1 : presetIndex - 1;
      selectPcbInteractionPreset(state, state.parityPack.presets[nextIndex].id);
      return true;
    }
    case InteractionCommand::nextPreset: {
      const auto presetIterator = std::find_if(
        state.parityPack.presets.begin(),
        state.parityPack.presets.end(),
        [&state](const PcbDesignPreset& candidate) { return candidate.id == state.activePresetId; }
      );
      const auto presetIndex = static_cast<std::size_t>(std::distance(state.parityPack.presets.begin(), presetIterator));
      const auto nextIndex = (presetIndex + 1) % state.parityPack.presets.size();
      selectPcbInteractionPreset(state, state.parityPack.presets[nextIndex].id);
      return true;
    }
    case InteractionCommand::previousComponent:
    case InteractionCommand::nextComponent: {
      const auto componentIterator = std::find_if(
        preset.components.begin(),
        preset.components.end(),
        [&state](const PcbDesignComponentSpec& component) { return component.id == state.selectedComponentId; }
      );
      if (componentIterator == preset.components.end()) {
        throw std::invalid_argument("Unknown component id: " + state.selectedComponentId);
      }

      const auto componentIndex = static_cast<std::size_t>(std::distance(preset.components.begin(), componentIterator));
      const auto nextIndex = command == InteractionCommand::previousComponent
        ? (componentIndex == 0 ? preset.components.size() - 1 : componentIndex - 1)
        : (componentIndex + 1) % preset.components.size();
      selectPcbInteractionComponent(state, preset.components[nextIndex].id);
      return true;
    }
    case InteractionCommand::decreaseSelectedComponent:
    case InteractionCommand::increaseSelectedComponent: {
      const auto& component = getSelectedPcbInteractionComponent(state);
      const auto currentValue = effectivePcbComponentValue(state, component.id);
      const auto nextValue = nextPcbComponentValue(
        component,
        currentValue,
        command == InteractionCommand::increaseSelectedComponent
      );
      setPcbComponentOverride(state, component.id, nextValue);
      return true;
    }
    case InteractionCommand::decreaseDuration:
      setPcbWaveformSettings(state, state.settings.durationMs - 500.0, state.settings.sampleCount);
      return true;
    case InteractionCommand::increaseDuration:
      setPcbWaveformSettings(state, state.settings.durationMs + 500.0, state.settings.sampleCount);
      return true;
    case InteractionCommand::decreaseSampleCount:
      setPcbWaveformSettings(state, state.settings.durationMs, state.settings.sampleCount - 1U);
      return true;
    case InteractionCommand::increaseSampleCount:
      setPcbWaveformSettings(state, state.settings.durationMs, state.settings.sampleCount + 1U);
      return true;
    case InteractionCommand::decreaseSweepSampleCount:
    case InteractionCommand::increaseSweepSampleCount:
    case InteractionCommand::saveParityPack:
    case InteractionCommand::loadSavedParityPack:
    case InteractionCommand::reloadSourceParityPack:
      return false;
  }

  return false;
}

std::string buildPcbInteractionControlsSummary(const PcbInteractionState& state) {
  const auto& selectedComponent = getSelectedPcbInteractionComponent(state);
  std::ostringstream stream;
  stream
    << "Preset " << state.activePresetId
    << " | Component " << selectedComponent.label
    << " | Duration " << state.settings.durationMs << " ms"
    << " | Samples " << state.settings.sampleCount
    << " | Keys: Left/Right preset, Up/Down component, -/+ value, [/] duration, ,/. samples, S save, L load export, R reload source";
  return stream.str();
}

std::string buildPcbInteractionRuntimeStatus(const PcbInteractionState& state, const PcbInteractionSnapshot& snapshot) {
  const auto& selectedComponent = getSelectedPcbInteractionComponent(state);
  const auto selectedValue = effectivePcbComponentValue(state, selectedComponent.id);

  std::ostringstream stream;
  stream << std::fixed << std::setprecision(3);
  stream
    << "Preset " << snapshot.selectedPreset.id
    << " | Component " << selectedComponent.label << '=' << selectedValue << ' ' << selectedComponent.unit
    << " | Duration " << state.settings.durationMs << " ms"
    << " | Samples " << state.settings.sampleCount;

  if (!snapshot.metrics.empty()) {
    stream << " | Metrics ";
    for (std::size_t index = 0; index < snapshot.metrics.size(); index += 1) {
      if (index > 0) {
        stream << "; ";
      }

      const auto& metric = snapshot.metrics[index];
      stream << metric.label << '=' << metric.value << ' ' << metric.unit;
    }
  }

  return stream.str();
}

}  // namespace visual_electronics_vulkan