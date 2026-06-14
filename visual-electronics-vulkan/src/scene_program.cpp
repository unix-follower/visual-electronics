#include "visual_electronics_vulkan/scene_program.hpp"

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>

namespace visual_electronics_vulkan {

namespace {

std::string loadTextFile(const std::filesystem::path& filePath) {
  std::ifstream input(filePath);
  if (!input.is_open()) {
    throw std::invalid_argument("Unable to open shader source file: " + filePath.string());
  }

  return std::string(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
}

std::vector<std::uint32_t> loadSpirvFile(const std::filesystem::path& filePath) {
  std::ifstream input(filePath, std::ios::binary);
  if (!input.is_open()) {
    throw std::invalid_argument("Unable to open SPIR-V shader file: " + filePath.string());
  }

  const std::vector<char> bytes{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
  if (bytes.empty() || bytes.size() % sizeof(std::uint32_t) != 0) {
    throw std::invalid_argument("SPIR-V shader file must contain 32-bit words: " + filePath.string());
  }

  std::vector<std::uint32_t> words(bytes.size() / sizeof(std::uint32_t));
  for (std::size_t index = 0; index < words.size(); index += 1) {
    const std::size_t byteOffset = index * sizeof(std::uint32_t);
    words[index] =
      static_cast<std::uint32_t>(static_cast<unsigned char>(bytes[byteOffset])) |
      (static_cast<std::uint32_t>(static_cast<unsigned char>(bytes[byteOffset + 1])) << 8U) |
      (static_cast<std::uint32_t>(static_cast<unsigned char>(bytes[byteOffset + 2])) << 16U) |
      (static_cast<std::uint32_t>(static_cast<unsigned char>(bytes[byteOffset + 3])) << 24U);
  }

  return words;
}

}  // namespace

SceneShaderProgramSpec buildSceneShaderProgramSpec(const ScenePipelinePlan& pipelinePlan) {
  const auto vertexSourcePath = std::filesystem::path(SCENE_VERTEX_SHADER_SOURCE_PATH);
  const auto fragmentSourcePath = std::filesystem::path(SCENE_FRAGMENT_SHADER_SOURCE_PATH);
  const auto vertexSpvPath = std::filesystem::path(SCENE_VERTEX_SHADER_SPV_PATH);
  const auto fragmentSpvPath = std::filesystem::path(SCENE_FRAGMENT_SHADER_SPV_PATH);

  return SceneShaderProgramSpec{
    .viewportExtent = pipelinePlan.viewportExtent,
    .colorFormat = pipelinePlan.colorFormat,
    .modules = {
      SceneShaderModuleSpec{
        .stage = pipelinePlan.linePass.shaderStages[0],
        .language = SceneShaderLanguage::glsl450,
        .sourcePath = vertexSourcePath,
        .compiledPath = vertexSpvPath,
        .sourceText = loadTextFile(vertexSourcePath),
        .spirvWords = loadSpirvFile(vertexSpvPath),
      },
      SceneShaderModuleSpec{
        .stage = pipelinePlan.linePass.shaderStages[1],
        .language = SceneShaderLanguage::glsl450,
        .sourcePath = fragmentSourcePath,
        .compiledPath = fragmentSpvPath,
        .sourceText = loadTextFile(fragmentSourcePath),
        .spirvWords = loadSpirvFile(fragmentSpvPath),
      },
    },
  };
}

}  // namespace visual_electronics_vulkan