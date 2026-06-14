#pragma once

#include <string>

#include <SDL.h>

#include "visual_electronics_vulkan/interaction_state.hpp"

namespace visual_electronics_vulkan {

enum class InteractionCommand {
  none,
  previousPreset,
  nextPreset,
  previousComponent,
  nextComponent,
  decreaseSelectedComponent,
  increaseSelectedComponent,
  decreaseDuration,
  increaseDuration,
  decreaseSampleCount,
  increaseSampleCount,
  decreaseSweepSampleCount,
  increaseSweepSampleCount,
  saveParityPack,
  loadSavedParityPack,
  reloadSourceParityPack,
};

InteractionCommand mapInteractionKey(SDL_Keycode keycode);
bool applyInteractionCommand(InteractionState& state, InteractionCommand command);
std::string buildInteractionControlsSummary(const InteractionState& state);
std::string buildInteractionRuntimeStatus(const InteractionState& state, const InteractionSnapshot& snapshot);
bool applyMixedSignalInteractionCommand(MixedSignalInteractionState& state, InteractionCommand command);
std::string buildMixedSignalInteractionControlsSummary(const MixedSignalInteractionState& state);
std::string buildMixedSignalInteractionRuntimeStatus(
  const MixedSignalInteractionState& state,
  const MixedSignalInteractionSnapshot& snapshot
);
bool applyRfInteractionCommand(RfInteractionState& state, InteractionCommand command);
std::string buildRfInteractionControlsSummary(const RfInteractionState& state);
std::string buildRfInteractionRuntimeStatus(
  const RfInteractionState& state,
  const RfInteractionSnapshot& snapshot
);
bool applyPowerInteractionCommand(PowerInteractionState& state, InteractionCommand command);
std::string buildPowerInteractionControlsSummary(const PowerInteractionState& state);
std::string buildPowerInteractionRuntimeStatus(
  const PowerInteractionState& state,
  const PowerInteractionSnapshot& snapshot
);
bool applyBatteryInteractionCommand(BatteryInteractionState& state, InteractionCommand command);
std::string buildBatteryInteractionControlsSummary(const BatteryInteractionState& state);
std::string buildBatteryInteractionRuntimeStatus(
  const BatteryInteractionState& state,
  const BatteryInteractionSnapshot& snapshot
);
bool applyControlInteractionCommand(ControlInteractionState& state, InteractionCommand command);
std::string buildControlInteractionControlsSummary(const ControlInteractionState& state);
std::string buildControlInteractionRuntimeStatus(
  const ControlInteractionState& state,
  const ControlInteractionSnapshot& snapshot
);
bool applySemiconductorInteractionCommand(SemiconductorInteractionState& state, InteractionCommand command);
std::string buildSemiconductorInteractionControlsSummary(const SemiconductorInteractionState& state);
std::string buildSemiconductorInteractionRuntimeStatus(
  const SemiconductorInteractionState& state,
  const SemiconductorInteractionSnapshot& snapshot
);
bool applyOptoelectronicsInteractionCommand(OptoelectronicsInteractionState& state, InteractionCommand command);
std::string buildOptoelectronicsInteractionControlsSummary(const OptoelectronicsInteractionState& state);
std::string buildOptoelectronicsInteractionRuntimeStatus(
  const OptoelectronicsInteractionState& state,
  const OptoelectronicsInteractionSnapshot& snapshot
);
bool applyPcbInteractionCommand(PcbInteractionState& state, InteractionCommand command);
std::string buildPcbInteractionControlsSummary(const PcbInteractionState& state);
std::string buildPcbInteractionRuntimeStatus(
  const PcbInteractionState& state,
  const PcbInteractionSnapshot& snapshot
);

}  // namespace visual_electronics_vulkan