#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include <vulkan/vulkan.h>

#include "visual_electronics_vulkan/scene_pipeline.hpp"

namespace visual_electronics_vulkan {

enum class SceneShaderLanguage {
  glsl450,
};

struct SceneShaderModuleSpec {
  SceneShaderStageSpec stage;
  SceneShaderLanguage language;
  std::filesystem::path sourcePath;
  std::filesystem::path compiledPath;
  std::string sourceText;
  std::vector<std::uint32_t> spirvWords;
};

struct SceneShaderProgramSpec {
  VkExtent2D viewportExtent;
  VkFormat colorFormat;
  std::array<SceneShaderModuleSpec, 2> modules;
};

SceneShaderProgramSpec buildSceneShaderProgramSpec(const ScenePipelinePlan& pipelinePlan);

}  // namespace visual_electronics_vulkan