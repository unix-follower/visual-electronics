#pragma once

#include <filesystem>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include <vulkan/vulkan.h>

namespace visual_electronics_vulkan {

struct VulkanBootstrapProbe {
  bool sdlInitialized;
  bool windowCreated;
  bool extensionsResolved;
  bool instanceCreated;
  bool surfaceCreated;
  bool physicalDeviceSelected;
  bool graphicsQueueFamilyFound;
  bool presentQueueFamilyFound;
  bool logicalDeviceCreated;
  bool swapchainSupportQueried;
  bool swapchainSelectionResolved;
  bool swapchainCreated;
  bool swapchainImageViewsCreated;
  bool renderPassCreated;
  bool framebuffersCreated;
  bool commandPoolCreated;
  bool commandBuffersAllocated;
  bool commandBuffersRecorded;
  bool synchronizationObjectsCreated;
  bool queuesRetrieved;
  bool frameAcquired;
  bool frameSubmitted;
  bool framePresented;
  bool shaderModulesCreated;
  bool pipelineLayoutCreated;
  bool graphicsPipelinesCreated;
  bool vertexBuffersCreated;
  std::vector<std::string> requiredExtensions;
  std::string physicalDeviceName;
  int graphicsQueueFamilyIndex;
  int presentQueueFamilyIndex;
  unsigned int swapchainFormatCount;
  unsigned int presentModeCount;
  unsigned int swapchainImageCount;
  unsigned int swapchainExtentWidth;
  unsigned int swapchainExtentHeight;
  unsigned int swapchainImageViewCount;
  unsigned int framebufferCount;
  unsigned int commandBufferCount;
  unsigned int presentedImageIndex;
  unsigned int shaderModuleCount;
  unsigned int graphicsPipelineCount;
  unsigned int vertexBufferCount;
  std::string message;
};

struct VulkanSwapchainSelection {
  VkSurfaceFormatKHR surfaceFormat;
  VkPresentModeKHR presentMode;
  VkExtent2D extent;
  uint32_t imageCount;
};

VkSurfaceFormatKHR chooseSwapchainSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats);
VkPresentModeKHR chooseSwapchainPresentMode(const std::vector<VkPresentModeKHR>& availablePresentModes);
VkExtent2D chooseSwapchainExtent(const VkSurfaceCapabilitiesKHR& capabilities, uint32_t desiredWidth, uint32_t desiredHeight);
uint32_t chooseSwapchainImageCount(const VkSurfaceCapabilitiesKHR& capabilities);
std::filesystem::path defaultBootstrapParityPackPath();
std::filesystem::path buildExportParityPackPath(const std::filesystem::path& sourceParityPackPath);
std::string buildBootstrapSuccessMessage(bool keepWindowVisible, std::string_view controlsSummary);

VulkanBootstrapProbe runVulkanWindow();
VulkanBootstrapProbe runVulkanWindow(const std::filesystem::path& parityPackPath);
VulkanBootstrapProbe probeVulkanBootstrap();

}  // namespace visual_electronics_vulkan