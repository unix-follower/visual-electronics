#include "visual_electronics_vulkan/scene_pipeline.hpp"

namespace visual_electronics_vulkan {

namespace {

ScenePipelinePassPlan buildScenePipelinePassPlan(
  const SceneDrawPass& drawPass,
  const bool alphaBlendingEnabled,
  const float lineWidth
) {
  return ScenePipelinePassPlan{
    .kind = drawPass.kind,
    .topology = drawPass.topology,
    .polygonMode = VK_POLYGON_MODE_FILL,
    .cullMode = VK_CULL_MODE_NONE,
    .frontFace = VK_FRONT_FACE_CLOCKWISE,
    .sampleCount = VK_SAMPLE_COUNT_1_BIT,
    .alphaBlendingEnabled = alphaBlendingEnabled,
    .lineWidth = lineWidth,
    .vertexCount = drawPass.vertexCount,
    .vertexStride = drawPass.vertexStride,
    .shaderStages = createSceneShaderStageSpecs(),
  };
}

}  // namespace

std::array<SceneShaderStageSpec, 2> createSceneShaderStageSpecs() {
  return std::array<SceneShaderStageSpec, 2>{
    SceneShaderStageSpec{
      .stage = VK_SHADER_STAGE_VERTEX_BIT,
      .entryPoint = "main",
      .debugName = "scene_vertex",
    },
    SceneShaderStageSpec{
      .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
      .entryPoint = "main",
      .debugName = "scene_fragment",
    },
  };
}

ScenePipelinePlan buildScenePipelinePlan(
  const SceneDrawPlan& drawPlan,
  const VkExtent2D viewportExtent,
  const VkFormat colorFormat
) {
  return ScenePipelinePlan{
    .viewportExtent = viewportExtent,
    .colorFormat = colorFormat,
    .dynamicStates = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR},
    .linePass = buildScenePipelinePassPlan(drawPlan.linePass, false, 2.0F),
    .trianglePass = buildScenePipelinePassPlan(drawPlan.trianglePass, true, 1.0F),
  };
}

}  // namespace visual_electronics_vulkan