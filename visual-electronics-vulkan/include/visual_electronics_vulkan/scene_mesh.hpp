#pragma once

#include <array>
#include <cstdint>
#include <cstddef>
#include <vector>
#include <cstddef>
#include <span>
#include <vector>

#include <vulkan/vulkan.h>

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

struct SceneVertex {
  float positionX;
  float positionY;
  float red;
  float green;
  float blue;
  float alpha;
};

struct SceneMesh {
  std::vector<SceneVertex> lineVertices;
  std::vector<SceneVertex> triangleVertices;
  std::size_t lineVertexFloatCount;
  std::size_t triangleVertexFloatCount;
};

enum class SceneDrawPassKind {
  line,
  triangle,
};

struct SceneDrawPass {
  SceneDrawPassKind kind;
  VkPrimitiveTopology topology;
  std::vector<std::byte> vertexBytes;
  uint32_t vertexCount;
  uint32_t vertexStride;
};

struct SceneDrawPlan {
  SceneDrawPass linePass;
  SceneDrawPass trianglePass;
};

SceneMesh buildSceneMesh(double width, double height, const std::vector<AnalogScenePrimitive>& primitives);
SceneMesh buildSceneMesh(double width, double height, const std::vector<BatteryScenePrimitive>& primitives);
SceneMesh buildSceneMesh(double width, double height, const std::vector<ControlScenePrimitive>& primitives);
SceneMesh buildSceneMesh(double width, double height, const std::vector<MixedSignalScenePrimitive>& primitives);
SceneMesh buildSceneMesh(double width, double height, const std::vector<PowerScenePrimitive>& primitives);
SceneMesh buildSceneMesh(double width, double height, const std::vector<OptoelectronicsScenePrimitive>& primitives);
SceneMesh buildSceneMesh(double width, double height, const std::vector<PcbDesignScenePrimitive>& primitives);
SceneMesh buildSceneMesh(double width, double height, const std::vector<SemiconductorScenePrimitive>& primitives);
SceneMesh buildSceneMesh(
  double width,
  double height,
  const std::vector<BatteryScenePrimitive>& primitives,
  const BatteryWaveformProfile& waveform,
  const std::vector<BatteryWaveformSample>& samples
);
SceneMesh buildSceneMesh(
  double width,
  double height,
  const std::vector<ControlScenePrimitive>& primitives,
  const ControlWaveformProfile& waveform,
  const std::vector<ControlWaveformSample>& samples
);
SceneMesh buildSceneMesh(
  double width,
  double height,
  const std::vector<OptoelectronicsScenePrimitive>& primitives,
  const OptoelectronicsWaveformProfile& waveform,
  const std::vector<OptoelectronicsWaveformSample>& samples
);
SceneMesh buildSceneMesh(
  double width,
  double height,
  const std::vector<PcbDesignScenePrimitive>& primitives,
  const PcbDesignWaveformProfile& waveform,
  const std::vector<PcbDesignWaveformSample>& samples
);
SceneMesh buildSceneMesh(
  double width,
  double height,
  const std::vector<SemiconductorScenePrimitive>& primitives,
  const SemiconductorWaveformProfile& waveform,
  const std::vector<SemiconductorWaveformSample>& samples
);
SceneMesh buildSceneMesh(
  double width,
  double height,
  const std::vector<MixedSignalScenePrimitive>& primitives,
  const MixedSignalWaveformProfile& waveform,
  const std::vector<MixedSignalWaveformSample>& samples
);
SceneMesh buildSceneMesh(
  double width,
  double height,
  const std::vector<PowerScenePrimitive>& primitives,
  const PowerWaveformProfile& waveform,
  const std::vector<PowerWaveformSample>& samples
);
SceneDrawPlan buildSceneDrawPlan(const SceneMesh& sceneMesh);
SceneDrawPlan buildSceneDrawPlan(double width, double height, const std::vector<AnalogScenePrimitive>& primitives);
SceneDrawPlan buildSceneDrawPlan(double width, double height, const std::vector<BatteryScenePrimitive>& primitives);
SceneDrawPlan buildSceneDrawPlan(double width, double height, const std::vector<ControlScenePrimitive>& primitives);
SceneDrawPlan buildSceneDrawPlan(double width, double height, const std::vector<MixedSignalScenePrimitive>& primitives);
SceneDrawPlan buildSceneDrawPlan(double width, double height, const std::vector<OptoelectronicsScenePrimitive>& primitives);
SceneDrawPlan buildSceneDrawPlan(double width, double height, const std::vector<PcbDesignScenePrimitive>& primitives);
SceneDrawPlan buildSceneDrawPlan(double width, double height, const std::vector<PowerScenePrimitive>& primitives);
SceneDrawPlan buildSceneDrawPlan(double width, double height, const std::vector<SemiconductorScenePrimitive>& primitives);
SceneMesh buildSceneMesh(double width, double height, const std::vector<RfScenePrimitive>& primitives);
SceneDrawPlan buildSceneDrawPlan(double width, double height, const std::vector<RfScenePrimitive>& primitives);
SceneDrawPlan buildSceneDrawPlan(
  double width,
  double height,
  const std::vector<BatteryScenePrimitive>& primitives,
  const BatteryWaveformProfile& waveform,
  const std::vector<BatteryWaveformSample>& samples
);
SceneDrawPlan buildSceneDrawPlan(
  double width,
  double height,
  const std::vector<ControlScenePrimitive>& primitives,
  const ControlWaveformProfile& waveform,
  const std::vector<ControlWaveformSample>& samples
);
SceneDrawPlan buildSceneDrawPlan(
  double width,
  double height,
  const std::vector<OptoelectronicsScenePrimitive>& primitives,
  const OptoelectronicsWaveformProfile& waveform,
  const std::vector<OptoelectronicsWaveformSample>& samples
);
SceneDrawPlan buildSceneDrawPlan(
  double width,
  double height,
  const std::vector<PcbDesignScenePrimitive>& primitives,
  const PcbDesignWaveformProfile& waveform,
  const std::vector<PcbDesignWaveformSample>& samples
);
SceneDrawPlan buildSceneDrawPlan(
  double width,
  double height,
  const std::vector<SemiconductorScenePrimitive>& primitives,
  const SemiconductorWaveformProfile& waveform,
  const std::vector<SemiconductorWaveformSample>& samples
);
SceneDrawPlan buildSceneDrawPlan(
  double width,
  double height,
  const std::vector<MixedSignalScenePrimitive>& primitives,
  const MixedSignalWaveformProfile& waveform,
  const std::vector<MixedSignalWaveformSample>& samples
);
SceneDrawPlan buildSceneDrawPlan(
  double width,
  double height,
  const std::vector<PowerScenePrimitive>& primitives,
  const PowerWaveformProfile& waveform,
  const std::vector<PowerWaveformSample>& samples
);
VkVertexInputBindingDescription createSceneVertexBindingDescription();
std::array<VkVertexInputAttributeDescription, 2> createSceneVertexAttributeDescriptions();

}  // namespace visual_electronics_vulkan