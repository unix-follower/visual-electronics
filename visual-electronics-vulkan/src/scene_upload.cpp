#include "visual_electronics_vulkan/scene_upload.hpp"

#include <algorithm>

namespace visual_electronics_vulkan {

SceneBufferUploadPlan buildSceneBufferUploadPlan(const SceneDrawPlan& drawPlan) {
  const std::size_t lineByteSize = drawPlan.linePass.vertexBytes.size();
  const std::size_t triangleByteSize = drawPlan.trianglePass.vertexBytes.size();
  const std::size_t totalByteSize = lineByteSize + triangleByteSize;

  std::vector<std::byte> stagingBytes(totalByteSize);
  if (lineByteSize > 0) {
    std::copy(drawPlan.linePass.vertexBytes.begin(), drawPlan.linePass.vertexBytes.end(), stagingBytes.begin());
  }

  if (triangleByteSize > 0) {
    std::copy(
      drawPlan.trianglePass.vertexBytes.begin(),
      drawPlan.trianglePass.vertexBytes.end(),
      stagingBytes.begin() + static_cast<std::ptrdiff_t>(lineByteSize)
    );
  }

  return SceneBufferUploadPlan{
    .stagingBufferUsage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
    .targetBufferUsage = VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
    .stagingBytes = std::move(stagingBytes),
    .totalByteSize = totalByteSize,
    .lineRegion = SceneBufferRegion{
      .kind = drawPlan.linePass.kind,
      .byteOffset = 0,
      .byteSize = lineByteSize,
      .vertexCount = drawPlan.linePass.vertexCount,
      .vertexStride = drawPlan.linePass.vertexStride,
    },
    .triangleRegion = SceneBufferRegion{
      .kind = drawPlan.trianglePass.kind,
      .byteOffset = lineByteSize,
      .byteSize = triangleByteSize,
      .vertexCount = drawPlan.trianglePass.vertexCount,
      .vertexStride = drawPlan.trianglePass.vertexStride,
    },
  };
}

}  // namespace visual_electronics_vulkan