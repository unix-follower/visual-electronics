#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include <vulkan/vulkan.h>

#include "visual_electronics_vulkan/scene_mesh.hpp"

namespace visual_electronics_vulkan {

struct SceneBufferRegion {
  SceneDrawPassKind kind;
  std::size_t byteOffset;
  std::size_t byteSize;
  std::uint32_t vertexCount;
  std::uint32_t vertexStride;
};

struct SceneBufferUploadPlan {
  VkBufferUsageFlags stagingBufferUsage;
  VkBufferUsageFlags targetBufferUsage;
  std::vector<std::byte> stagingBytes;
  std::size_t totalByteSize;
  SceneBufferRegion lineRegion;
  SceneBufferRegion triangleRegion;
};

SceneBufferUploadPlan buildSceneBufferUploadPlan(const SceneDrawPlan& drawPlan);

}  // namespace visual_electronics_vulkan