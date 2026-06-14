#include <exception>
#include <iostream>

#include "visual_electronics_vulkan/interaction_controls.hpp"
#include "visual_electronics_vulkan/interaction_state.hpp"
#include "visual_electronics_vulkan/pcb_design_parity.hpp"
#include "visual_electronics_vulkan/scene_mesh.hpp"
#include "visual_electronics_vulkan/scene_pipeline.hpp"
#include "visual_electronics_vulkan/scene_program.hpp"
#include "visual_electronics_vulkan/vulkan_bootstrap.hpp"

int main(int argc, char** argv) {
	const auto defaultParityPackPath = visual_electronics_vulkan::defaultBootstrapParityPackPath();
	const char* parityPackPath = argc > 1 ? argv[1] : defaultParityPackPath.c_str();

	try {
		auto interactionState = visual_electronics_vulkan::createPcbInteractionState(
			visual_electronics_vulkan::loadPcbDesignParityPack(parityPackPath)
		);
		const auto interactionSnapshot = visual_electronics_vulkan::buildPcbInteractionSnapshot(interactionState, 1280.0, 720.0);
		const auto sceneDrawPlan = visual_electronics_vulkan::buildSceneDrawPlan(
			1280.0,
			720.0,
			interactionSnapshot.workingCircuit.scene,
			interactionSnapshot.workingCircuit.waveform,
			interactionSnapshot.waveformSamples
		);
		const auto scenePipelinePlan = visual_electronics_vulkan::buildScenePipelinePlan(
			sceneDrawPlan,
			VkExtent2D{1280, 720},
			VK_FORMAT_B8G8R8A8_SRGB
		);
		const auto sceneShaderProgram = visual_electronics_vulkan::buildSceneShaderProgramSpec(scenePipelinePlan);
		const auto bootstrapProbe = visual_electronics_vulkan::runVulkanWindow(parityPackPath);

		if (!bootstrapProbe.instanceCreated) {
			std::cerr << "Phase 20 Vulkan bootstrap probe failed: " << bootstrapProbe.message << std::endl;
			return 1;
		}

		if (!bootstrapProbe.physicalDeviceSelected) {
			std::cerr << "Phase 20 Vulkan device selection failed: " << bootstrapProbe.message << std::endl;
			return 1;
		}

		if (!bootstrapProbe.logicalDeviceCreated || !bootstrapProbe.swapchainSupportQueried) {
			std::cerr << "Phase 20 Vulkan logical-device bootstrap failed: " << bootstrapProbe.message << std::endl;
			return 1;
		}

		if (!bootstrapProbe.swapchainSelectionResolved || !bootstrapProbe.swapchainCreated || !bootstrapProbe.swapchainImageViewsCreated) {
			std::cerr << "Phase 20 Vulkan swapchain bootstrap failed: " << bootstrapProbe.message << std::endl;
			return 1;
		}

		if (!bootstrapProbe.renderPassCreated || !bootstrapProbe.framebuffersCreated) {
			std::cerr << "Phase 20 Vulkan render-target bootstrap failed: " << bootstrapProbe.message << std::endl;
			return 1;
		}

		if (!bootstrapProbe.commandPoolCreated || !bootstrapProbe.commandBuffersAllocated ||
			!bootstrapProbe.commandBuffersRecorded || !bootstrapProbe.synchronizationObjectsCreated) {
			std::cerr << "Phase 20 Vulkan submission bootstrap failed: " << bootstrapProbe.message << std::endl;
			return 1;
		}

		if (!bootstrapProbe.queuesRetrieved || !bootstrapProbe.frameAcquired ||
			!bootstrapProbe.frameSubmitted || !bootstrapProbe.framePresented) {
			std::cerr << "Phase 20 Vulkan first-frame bootstrap failed: " << bootstrapProbe.message << std::endl;
			return 1;
		}

		if (!bootstrapProbe.shaderModulesCreated || !bootstrapProbe.pipelineLayoutCreated || !bootstrapProbe.graphicsPipelinesCreated) {
			std::cerr << "Phase 20 Vulkan graphics-pipeline bootstrap failed: " << bootstrapProbe.message << std::endl;
			return 1;
		}

		if (!bootstrapProbe.vertexBuffersCreated) {
			std::cerr << "Phase 20 Vulkan scene-buffer bootstrap failed: " << bootstrapProbe.message << std::endl;
			return 1;
		}

		std::cout << "Loaded parity pack with " << interactionState.parityPack.presets.size() << " presets and "
			<< interactionState.parityPack.fixtures.size() << " fixtures." << std::endl;
		std::cout << bootstrapProbe.message << std::endl;
		std::cout << visual_electronics_vulkan::buildPcbInteractionRuntimeStatus(interactionState, interactionSnapshot) << std::endl;
		std::cout << "Waveform signals: ";
		for (std::size_t index = 0; index < interactionSnapshot.workingCircuit.waveform.signalOrder.size(); ++index) {
			if (index > 0) {
				std::cout << ", ";
			}

			std::cout << interactionSnapshot.workingCircuit.waveform.signalOrder[index];
		}
		std::cout << " | Samples " << interactionSnapshot.waveformSamples.size() << std::endl;
		std::cout << "Selected physical device: " << bootstrapProbe.physicalDeviceName
			<< " (graphics queue " << bootstrapProbe.graphicsQueueFamilyIndex
			<< ", present queue " << bootstrapProbe.presentQueueFamilyIndex << ")" << std::endl;
		std::cout << "Swapchain capabilities: " << bootstrapProbe.swapchainFormatCount
			<< " formats, " << bootstrapProbe.presentModeCount << " present modes." << std::endl;
		std::cout << "Swapchain resources: " << bootstrapProbe.swapchainImageCount
			<< " images, " << bootstrapProbe.swapchainImageViewCount << " image views at "
			<< bootstrapProbe.swapchainExtentWidth << "x" << bootstrapProbe.swapchainExtentHeight << "." << std::endl;
		std::cout << "Render targets: " << bootstrapProbe.framebufferCount << " framebuffers ready." << std::endl;
		std::cout << "Submission path: " << bootstrapProbe.commandBufferCount
			<< " command buffers recorded with sync objects ready." << std::endl;
		std::cout << "Runtime loop: acquired and presented swapchain image "
			<< bootstrapProbe.presentedImageIndex << " and continues rendering until the window closes." << std::endl;
		std::cout << "Graphics pipelines: " << bootstrapProbe.shaderModuleCount
			<< " shader modules, " << bootstrapProbe.graphicsPipelineCount << " pipelines." << std::endl;
		std::cout << "Scene buffers: " << bootstrapProbe.vertexBufferCount << " vertex buffers uploaded." << std::endl;
		std::cout << "Scene program: " << sceneShaderProgram.modules[0].stage.debugName
			<< " + " << sceneShaderProgram.modules[1].stage.debugName
			<< " for " << interactionSnapshot.workingCircuit.id << " with "
			<< sceneShaderProgram.modules[0].spirvWords.size() << "/"
			<< sceneShaderProgram.modules[1].spirvWords.size() << " SPIR-V words." << std::endl;
		return 0;
	} catch (const std::exception& error) {
		std::cerr << "Phase 20 bootstrap failed: " << error.what() << std::endl;
		return 1;
	}
}
