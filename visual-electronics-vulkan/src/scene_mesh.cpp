#include "visual_electronics_vulkan/scene_mesh.hpp"

#include <cstring>
#include <stdexcept>

namespace visual_electronics_vulkan {

namespace {

std::vector<SceneVertex> packSceneVertices(const std::vector<float>& rawVertices) {
  if (rawVertices.size() % 6 != 0) {
    throw std::invalid_argument("Scene geometry vertex buffer must be a multiple of 6 floats.");
  }

  std::vector<SceneVertex> vertices;
  vertices.reserve(rawVertices.size() / 6);
  for (std::size_t index = 0; index < rawVertices.size(); index += 6) {
    vertices.push_back(SceneVertex{
      rawVertices[index],
      rawVertices[index + 1],
      rawVertices[index + 2],
      rawVertices[index + 3],
      rawVertices[index + 4],
      rawVertices[index + 5],
    });
  }

  return vertices;
}

std::vector<std::byte> packSceneVertexBytes(const std::vector<SceneVertex>& vertices) {
  std::vector<std::byte> bytes(vertices.size() * sizeof(SceneVertex));
  if (!bytes.empty()) {
    std::memcpy(bytes.data(), vertices.data(), bytes.size());
  }

  return bytes;
}

SceneGeometry mergeSceneGeometry(SceneGeometry baseGeometry, const SceneGeometry& overlayGeometry) {
  baseGeometry.lineVertices.insert(
    baseGeometry.lineVertices.end(),
    overlayGeometry.lineVertices.begin(),
    overlayGeometry.lineVertices.end()
  );
  baseGeometry.triangleVertices.insert(
    baseGeometry.triangleVertices.end(),
    overlayGeometry.triangleVertices.begin(),
    overlayGeometry.triangleVertices.end()
  );
  return baseGeometry;
}

SceneDrawPass buildSceneDrawPass(
  const SceneDrawPassKind kind,
  const VkPrimitiveTopology topology,
  const std::vector<SceneVertex>& vertices
) {
  return SceneDrawPass{
    .kind = kind,
    .topology = topology,
    .vertexBytes = packSceneVertexBytes(vertices),
    .vertexCount = static_cast<uint32_t>(vertices.size()),
    .vertexStride = static_cast<uint32_t>(sizeof(SceneVertex)),
  };
}

}  // namespace

SceneMesh buildSceneMesh(const double width, const double height, const std::vector<AnalogScenePrimitive>& primitives) {
  const auto geometry = buildSceneGeometry(width, height, primitives);

  return SceneMesh{
    .lineVertices = packSceneVertices(geometry.lineVertices),
    .triangleVertices = packSceneVertices(geometry.triangleVertices),
    .lineVertexFloatCount = geometry.lineVertices.size(),
    .triangleVertexFloatCount = geometry.triangleVertices.size(),
  };
}

SceneMesh buildSceneMesh(const double width, const double height, const std::vector<BatteryScenePrimitive>& primitives) {
  const auto geometry = buildBatterySceneGeometry(width, height, primitives);

  return SceneMesh{
    .lineVertices = packSceneVertices(geometry.lineVertices),
    .triangleVertices = packSceneVertices(geometry.triangleVertices),
    .lineVertexFloatCount = geometry.lineVertices.size(),
    .triangleVertexFloatCount = geometry.triangleVertices.size(),
  };
}

SceneMesh buildSceneMesh(const double width, const double height, const std::vector<ControlScenePrimitive>& primitives) {
  const auto geometry = buildControlSystemsSceneGeometry(width, height, primitives);

  return SceneMesh{
    .lineVertices = packSceneVertices(geometry.lineVertices),
    .triangleVertices = packSceneVertices(geometry.triangleVertices),
    .lineVertexFloatCount = geometry.lineVertices.size(),
    .triangleVertexFloatCount = geometry.triangleVertices.size(),
  };
}

SceneMesh buildSceneMesh(const double width, const double height, const std::vector<OptoelectronicsScenePrimitive>& primitives) {
  const auto geometry = buildOptoelectronicsPhotonicsSceneGeometry(width, height, primitives);

  return SceneMesh{
    .lineVertices = packSceneVertices(geometry.lineVertices),
    .triangleVertices = packSceneVertices(geometry.triangleVertices),
    .lineVertexFloatCount = geometry.lineVertices.size(),
    .triangleVertexFloatCount = geometry.triangleVertices.size(),
  };
}

SceneMesh buildSceneMesh(const double width, const double height, const std::vector<PcbDesignScenePrimitive>& primitives) {
  const auto geometry = buildPcbDesignSceneGeometry(width, height, primitives);

  return SceneMesh{
    .lineVertices = packSceneVertices(geometry.lineVertices),
    .triangleVertices = packSceneVertices(geometry.triangleVertices),
    .lineVertexFloatCount = geometry.lineVertices.size(),
    .triangleVertexFloatCount = geometry.triangleVertices.size(),
  };
}

SceneMesh buildSceneMesh(const double width, const double height, const std::vector<SemiconductorScenePrimitive>& primitives) {
  const auto geometry = buildSemiconductorMicroelectronicsSceneGeometry(width, height, primitives);

  return SceneMesh{
    .lineVertices = packSceneVertices(geometry.lineVertices),
    .triangleVertices = packSceneVertices(geometry.triangleVertices),
    .lineVertexFloatCount = geometry.lineVertices.size(),
    .triangleVertexFloatCount = geometry.triangleVertices.size(),
  };
}

SceneMesh buildSceneMesh(const double width, const double height, const std::vector<MixedSignalScenePrimitive>& primitives) {
  const auto geometry = buildSceneGeometry(width, height, primitives);

  return SceneMesh{
    .lineVertices = packSceneVertices(geometry.lineVertices),
    .triangleVertices = packSceneVertices(geometry.triangleVertices),
    .lineVertexFloatCount = geometry.lineVertices.size(),
    .triangleVertexFloatCount = geometry.triangleVertices.size(),
  };
}

SceneMesh buildSceneMesh(const double width, const double height, const std::vector<PowerScenePrimitive>& primitives) {
  const auto geometry = buildSceneGeometry(width, height, primitives);

  return SceneMesh{
    .lineVertices = packSceneVertices(geometry.lineVertices),
    .triangleVertices = packSceneVertices(geometry.triangleVertices),
    .lineVertexFloatCount = geometry.lineVertices.size(),
    .triangleVertexFloatCount = geometry.triangleVertices.size(),
  };
}

SceneMesh buildSceneMesh(const double width, const double height, const std::vector<RfScenePrimitive>& primitives) {
  const auto geometry = buildSceneGeometry(width, height, primitives);

  return SceneMesh{
    .lineVertices = packSceneVertices(geometry.lineVertices),
    .triangleVertices = packSceneVertices(geometry.triangleVertices),
    .lineVertexFloatCount = geometry.lineVertices.size(),
    .triangleVertexFloatCount = geometry.triangleVertices.size(),
  };
}

SceneMesh buildSceneMesh(
  const double width,
  const double height,
  const std::vector<BatteryScenePrimitive>& primitives,
  const BatteryWaveformProfile& waveform,
  const std::vector<BatteryWaveformSample>& samples
) {
  const auto geometry = mergeSceneGeometry(
    buildBatterySceneGeometry(width, height, primitives),
    buildBatteryWaveformGeometry(width, height, waveform, samples)
  );

  return SceneMesh{
    .lineVertices = packSceneVertices(geometry.lineVertices),
    .triangleVertices = packSceneVertices(geometry.triangleVertices),
    .lineVertexFloatCount = geometry.lineVertices.size(),
    .triangleVertexFloatCount = geometry.triangleVertices.size(),
  };
}

SceneMesh buildSceneMesh(
  const double width,
  const double height,
  const std::vector<ControlScenePrimitive>& primitives,
  const ControlWaveformProfile& waveform,
  const std::vector<ControlWaveformSample>& samples
) {
  const auto geometry = mergeSceneGeometry(
    buildControlSystemsSceneGeometry(width, height, primitives),
    buildControlSystemsWaveformGeometry(width, height, waveform, samples)
  );

  return SceneMesh{
    .lineVertices = packSceneVertices(geometry.lineVertices),
    .triangleVertices = packSceneVertices(geometry.triangleVertices),
    .lineVertexFloatCount = geometry.lineVertices.size(),
    .triangleVertexFloatCount = geometry.triangleVertices.size(),
  };
}

SceneMesh buildSceneMesh(
  const double width,
  const double height,
  const std::vector<OptoelectronicsScenePrimitive>& primitives,
  const OptoelectronicsWaveformProfile& waveform,
  const std::vector<OptoelectronicsWaveformSample>& samples
) {
  const auto geometry = mergeSceneGeometry(
    buildOptoelectronicsPhotonicsSceneGeometry(width, height, primitives),
    buildOptoelectronicsPhotonicsWaveformGeometry(width, height, waveform, samples)
  );

  return SceneMesh{
    .lineVertices = packSceneVertices(geometry.lineVertices),
    .triangleVertices = packSceneVertices(geometry.triangleVertices),
    .lineVertexFloatCount = geometry.lineVertices.size(),
    .triangleVertexFloatCount = geometry.triangleVertices.size(),
  };
}

SceneMesh buildSceneMesh(
  const double width,
  const double height,
  const std::vector<PcbDesignScenePrimitive>& primitives,
  const PcbDesignWaveformProfile& waveform,
  const std::vector<PcbDesignWaveformSample>& samples
) {
  const auto geometry = mergeSceneGeometry(
    buildPcbDesignSceneGeometry(width, height, primitives),
    buildPcbDesignWaveformGeometry(width, height, waveform, samples)
  );

  return SceneMesh{
    .lineVertices = packSceneVertices(geometry.lineVertices),
    .triangleVertices = packSceneVertices(geometry.triangleVertices),
    .lineVertexFloatCount = geometry.lineVertices.size(),
    .triangleVertexFloatCount = geometry.triangleVertices.size(),
  };
}

SceneMesh buildSceneMesh(
  const double width,
  const double height,
  const std::vector<SemiconductorScenePrimitive>& primitives,
  const SemiconductorWaveformProfile& waveform,
  const std::vector<SemiconductorWaveformSample>& samples
) {
  const auto geometry = mergeSceneGeometry(
    buildSemiconductorMicroelectronicsSceneGeometry(width, height, primitives),
    buildSemiconductorMicroelectronicsWaveformGeometry(width, height, waveform, samples)
  );

  return SceneMesh{
    .lineVertices = packSceneVertices(geometry.lineVertices),
    .triangleVertices = packSceneVertices(geometry.triangleVertices),
    .lineVertexFloatCount = geometry.lineVertices.size(),
    .triangleVertexFloatCount = geometry.triangleVertices.size(),
  };
}

SceneMesh buildSceneMesh(
  const double width,
  const double height,
  const std::vector<MixedSignalScenePrimitive>& primitives,
  const MixedSignalWaveformProfile& waveform,
  const std::vector<MixedSignalWaveformSample>& samples
) {
  const auto geometry = mergeSceneGeometry(
    buildSceneGeometry(width, height, primitives),
    buildWaveformGeometry(width, height, waveform, samples)
  );

  return SceneMesh{
    .lineVertices = packSceneVertices(geometry.lineVertices),
    .triangleVertices = packSceneVertices(geometry.triangleVertices),
    .lineVertexFloatCount = geometry.lineVertices.size(),
    .triangleVertexFloatCount = geometry.triangleVertices.size(),
  };
}

SceneMesh buildSceneMesh(
  const double width,
  const double height,
  const std::vector<PowerScenePrimitive>& primitives,
  const PowerWaveformProfile& waveform,
  const std::vector<PowerWaveformSample>& samples
) {
  const auto geometry = mergeSceneGeometry(
    buildSceneGeometry(width, height, primitives),
    buildWaveformGeometry(width, height, waveform, samples)
  );

  return SceneMesh{
    .lineVertices = packSceneVertices(geometry.lineVertices),
    .triangleVertices = packSceneVertices(geometry.triangleVertices),
    .lineVertexFloatCount = geometry.lineVertices.size(),
    .triangleVertexFloatCount = geometry.triangleVertices.size(),
  };
}

SceneDrawPlan buildSceneDrawPlan(const SceneMesh& sceneMesh) {
  return SceneDrawPlan{
    .linePass = buildSceneDrawPass(SceneDrawPassKind::line, VK_PRIMITIVE_TOPOLOGY_LINE_LIST, sceneMesh.lineVertices),
    .trianglePass = buildSceneDrawPass(
      SceneDrawPassKind::triangle,
      VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
      sceneMesh.triangleVertices
    ),
  };
}

SceneDrawPlan buildSceneDrawPlan(
  const double width,
  const double height,
  const std::vector<AnalogScenePrimitive>& primitives
) {
  return buildSceneDrawPlan(buildSceneMesh(width, height, primitives));
}

SceneDrawPlan buildSceneDrawPlan(
  const double width,
  const double height,
  const std::vector<BatteryScenePrimitive>& primitives
) {
  return buildSceneDrawPlan(buildSceneMesh(width, height, primitives));
}

SceneDrawPlan buildSceneDrawPlan(
  const double width,
  const double height,
  const std::vector<ControlScenePrimitive>& primitives
) {
  return buildSceneDrawPlan(buildSceneMesh(width, height, primitives));
}

SceneDrawPlan buildSceneDrawPlan(
  const double width,
  const double height,
  const std::vector<OptoelectronicsScenePrimitive>& primitives
) {
  return buildSceneDrawPlan(buildSceneMesh(width, height, primitives));
}

SceneDrawPlan buildSceneDrawPlan(
  const double width,
  const double height,
  const std::vector<PcbDesignScenePrimitive>& primitives
) {
  return buildSceneDrawPlan(buildSceneMesh(width, height, primitives));
}

SceneDrawPlan buildSceneDrawPlan(
  const double width,
  const double height,
  const std::vector<SemiconductorScenePrimitive>& primitives
) {
  return buildSceneDrawPlan(buildSceneMesh(width, height, primitives));
}

SceneDrawPlan buildSceneDrawPlan(
  const double width,
  const double height,
  const std::vector<MixedSignalScenePrimitive>& primitives
) {
  return buildSceneDrawPlan(buildSceneMesh(width, height, primitives));
}

SceneDrawPlan buildSceneDrawPlan(
  const double width,
  const double height,
  const std::vector<PowerScenePrimitive>& primitives
) {
  return buildSceneDrawPlan(buildSceneMesh(width, height, primitives));
}

SceneDrawPlan buildSceneDrawPlan(
  const double width,
  const double height,
  const std::vector<RfScenePrimitive>& primitives
) {
  return buildSceneDrawPlan(buildSceneMesh(width, height, primitives));
}

SceneDrawPlan buildSceneDrawPlan(
  const double width,
  const double height,
  const std::vector<BatteryScenePrimitive>& primitives,
  const BatteryWaveformProfile& waveform,
  const std::vector<BatteryWaveformSample>& samples
) {
  return buildSceneDrawPlan(buildSceneMesh(width, height, primitives, waveform, samples));
}

SceneDrawPlan buildSceneDrawPlan(
  const double width,
  const double height,
  const std::vector<ControlScenePrimitive>& primitives,
  const ControlWaveformProfile& waveform,
  const std::vector<ControlWaveformSample>& samples
) {
  return buildSceneDrawPlan(buildSceneMesh(width, height, primitives, waveform, samples));
}

SceneDrawPlan buildSceneDrawPlan(
  const double width,
  const double height,
  const std::vector<OptoelectronicsScenePrimitive>& primitives,
  const OptoelectronicsWaveformProfile& waveform,
  const std::vector<OptoelectronicsWaveformSample>& samples
) {
  return buildSceneDrawPlan(buildSceneMesh(width, height, primitives, waveform, samples));
}

SceneDrawPlan buildSceneDrawPlan(
  const double width,
  const double height,
  const std::vector<PcbDesignScenePrimitive>& primitives,
  const PcbDesignWaveformProfile& waveform,
  const std::vector<PcbDesignWaveformSample>& samples
) {
  return buildSceneDrawPlan(buildSceneMesh(width, height, primitives, waveform, samples));
}

SceneDrawPlan buildSceneDrawPlan(
  const double width,
  const double height,
  const std::vector<SemiconductorScenePrimitive>& primitives,
  const SemiconductorWaveformProfile& waveform,
  const std::vector<SemiconductorWaveformSample>& samples
) {
  return buildSceneDrawPlan(buildSceneMesh(width, height, primitives, waveform, samples));
}

SceneDrawPlan buildSceneDrawPlan(
  const double width,
  const double height,
  const std::vector<MixedSignalScenePrimitive>& primitives,
  const MixedSignalWaveformProfile& waveform,
  const std::vector<MixedSignalWaveformSample>& samples
) {
  return buildSceneDrawPlan(buildSceneMesh(width, height, primitives, waveform, samples));
}

SceneDrawPlan buildSceneDrawPlan(
  const double width,
  const double height,
  const std::vector<PowerScenePrimitive>& primitives,
  const PowerWaveformProfile& waveform,
  const std::vector<PowerWaveformSample>& samples
) {
  return buildSceneDrawPlan(buildSceneMesh(width, height, primitives, waveform, samples));
}

VkVertexInputBindingDescription createSceneVertexBindingDescription() {
  return VkVertexInputBindingDescription{
    .binding = 0,
    .stride = static_cast<uint32_t>(sizeof(SceneVertex)),
    .inputRate = VK_VERTEX_INPUT_RATE_VERTEX,
  };
}

std::array<VkVertexInputAttributeDescription, 2> createSceneVertexAttributeDescriptions() {
  return std::array<VkVertexInputAttributeDescription, 2>{
    VkVertexInputAttributeDescription{
      .location = 0,
      .binding = 0,
      .format = VK_FORMAT_R32G32_SFLOAT,
      .offset = 0,
    },
    VkVertexInputAttributeDescription{
      .location = 1,
      .binding = 0,
      .format = VK_FORMAT_R32G32B32A32_SFLOAT,
      .offset = static_cast<uint32_t>(sizeof(float) * 2),
    },
  };
}

}  // namespace visual_electronics_vulkan