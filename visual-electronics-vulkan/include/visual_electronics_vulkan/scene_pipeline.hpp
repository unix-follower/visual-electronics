#pragma once

#include <array>
#include <cstdint>
#include <string>

#include <vulkan/vulkan.h>

#include "visual_electronics_vulkan/scene_mesh.hpp"

namespace visual_electronics_vulkan {

struct SceneShaderStageSpec {
  VkShaderStageFlagBits stage;
  std::string entryPoint;
  std::string debugName;
};

struct ScenePipelinePassPlan {
  SceneDrawPassKind kind;
  VkPrimitiveTopology topology;
  VkPolygonMode polygonMode;
  VkCullModeFlags cullMode;
  VkFrontFace frontFace;
  VkSampleCountFlagBits sampleCount;
  bool alphaBlendingEnabled;
  float lineWidth;
  uint32_t vertexCount;
  uint32_t vertexStride;
  std::array<SceneShaderStageSpec, 2> shaderStages;
};

struct ScenePipelinePlan {
  VkExtent2D viewportExtent;
  VkFormat colorFormat;
  std::array<VkDynamicState, 2> dynamicStates;
  ScenePipelinePassPlan linePass;
  ScenePipelinePassPlan trianglePass;
};

std::array<SceneShaderStageSpec, 2> createSceneShaderStageSpecs();
ScenePipelinePlan buildScenePipelinePlan(const SceneDrawPlan& drawPlan, VkExtent2D viewportExtent, VkFormat colorFormat);

}  // namespace visual_electronics_vulkan