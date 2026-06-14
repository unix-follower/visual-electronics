#include "visual_electronics_vulkan/vulkan_bootstrap.hpp"

#include "visual_electronics_vulkan/battery_management_parity.hpp"
#include "visual_electronics_vulkan/interaction_controls.hpp"
#include "visual_electronics_vulkan/interaction_state.hpp"
#include "visual_electronics_vulkan/mixed_signal_parity.hpp"
#include "visual_electronics_vulkan/pcb_design_parity.hpp"
#include "visual_electronics_vulkan/semiconductor_microelectronics_parity.hpp"
#include "visual_electronics_vulkan/scene_mesh.hpp"
#include "visual_electronics_vulkan/scene_pipeline.hpp"
#include "visual_electronics_vulkan/scene_program.hpp"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <set>
#include <optional>
#include <vector>

#include <SDL.h>
#include <SDL_vulkan.h>
#include <vulkan/vulkan.h>

namespace visual_electronics_vulkan {

namespace {

bool hasInstanceExtension(const char* extensionName) {
  uint32_t extensionCount = 0;
  if (vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, nullptr) != VK_SUCCESS) {
    return false;
  }

  std::vector<VkExtensionProperties> extensions(extensionCount);
  if (vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, extensions.data()) != VK_SUCCESS) {
    return false;
  }

  for (const auto& extension : extensions) {
    if (std::string(extension.extensionName) == extensionName) {
      return true;
    }
  }

  return false;
}

VkSurfaceFormatKHR choosePreferredSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats) {
  for (const auto& availableFormat : availableFormats) {
    if (availableFormat.format == VK_FORMAT_B8G8R8A8_SRGB &&
        availableFormat.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
      return availableFormat;
    }
  }

  return availableFormats.front();
}

VkPresentModeKHR choosePreferredPresentMode(const std::vector<VkPresentModeKHR>& availablePresentModes) {
  for (const auto availablePresentMode : availablePresentModes) {
    if (availablePresentMode == VK_PRESENT_MODE_MAILBOX_KHR) {
      return availablePresentMode;
    }
  }

  return VK_PRESENT_MODE_FIFO_KHR;
}

struct QueueFamilySelection {
  std::optional<uint32_t> graphicsFamilyIndex;
  std::optional<uint32_t> presentFamilyIndex;
};

QueueFamilySelection selectQueueFamilies(VkPhysicalDevice physicalDevice, VkSurfaceKHR surface) {
  uint32_t queueFamilyCount = 0;
  vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, nullptr);

  std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
  vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, queueFamilies.data());

  QueueFamilySelection selection;

  for (uint32_t index = 0; index < queueFamilyCount; index += 1) {
    if ((queueFamilies[index].queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0 && !selection.graphicsFamilyIndex.has_value()) {
      selection.graphicsFamilyIndex = index;
    }

    VkBool32 presentSupported = VK_FALSE;
    if (vkGetPhysicalDeviceSurfaceSupportKHR(physicalDevice, index, surface, &presentSupported) == VK_SUCCESS &&
        presentSupported == VK_TRUE && !selection.presentFamilyIndex.has_value()) {
      selection.presentFamilyIndex = index;
    }

    if (selection.graphicsFamilyIndex.has_value() && selection.presentFamilyIndex.has_value()) {
      return selection;
    }
  }

  return selection;
}

std::optional<std::pair<VkPhysicalDevice, QueueFamilySelection>> selectPhysicalDevice(VkInstance instance, VkSurfaceKHR surface) {
  uint32_t physicalDeviceCount = 0;
  if (vkEnumeratePhysicalDevices(instance, &physicalDeviceCount, nullptr) != VK_SUCCESS || physicalDeviceCount == 0) {
    return std::nullopt;
  }

  std::vector<VkPhysicalDevice> physicalDevices(physicalDeviceCount);
  if (vkEnumeratePhysicalDevices(instance, &physicalDeviceCount, physicalDevices.data()) != VK_SUCCESS) {
    return std::nullopt;
  }

  for (const auto physicalDevice : physicalDevices) {
    const auto queueSelection = selectQueueFamilies(physicalDevice, surface);
    if (queueSelection.graphicsFamilyIndex.has_value() && queueSelection.presentFamilyIndex.has_value()) {
      return std::make_pair(physicalDevice, queueSelection);
    }
  }

  return std::nullopt;
}

std::optional<uint32_t> findMemoryType(
  const VkPhysicalDevice physicalDevice,
  const uint32_t typeFilter,
  const VkMemoryPropertyFlags properties
) {
  VkPhysicalDeviceMemoryProperties memoryProperties{};
  vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memoryProperties);

  for (uint32_t index = 0; index < memoryProperties.memoryTypeCount; index += 1) {
    if ((typeFilter & (1U << index)) != 0 &&
        (memoryProperties.memoryTypes[index].propertyFlags & properties) == properties) {
      return index;
    }
  }

  return std::nullopt;
}

}  // namespace

VkSurfaceFormatKHR chooseSwapchainSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats) {
  return choosePreferredSurfaceFormat(availableFormats);
}

VkPresentModeKHR chooseSwapchainPresentMode(const std::vector<VkPresentModeKHR>& availablePresentModes) {
  return choosePreferredPresentMode(availablePresentModes);
}

VkExtent2D chooseSwapchainExtent(
  const VkSurfaceCapabilitiesKHR& capabilities,
  const uint32_t desiredWidth,
  const uint32_t desiredHeight
) {
  if (capabilities.currentExtent.width != UINT32_MAX) {
    return capabilities.currentExtent;
  }

  return VkExtent2D{
    .width = std::clamp(desiredWidth, capabilities.minImageExtent.width, capabilities.maxImageExtent.width),
    .height = std::clamp(desiredHeight, capabilities.minImageExtent.height, capabilities.maxImageExtent.height),
  };
}

uint32_t chooseSwapchainImageCount(const VkSurfaceCapabilitiesKHR& capabilities) {
  uint32_t imageCount = capabilities.minImageCount + 1;
  if (capabilities.maxImageCount > 0 && imageCount > capabilities.maxImageCount) {
    imageCount = capabilities.maxImageCount;
  }

  return imageCount;
}

std::filesystem::path defaultBootstrapParityPackPath() {
  return std::filesystem::path(PHASE20_PARITY_PACK_PATH);
}

std::filesystem::path buildExportParityPackPath(const std::filesystem::path& sourceParityPackPath) {
  const auto extension = sourceParityPackPath.has_extension() ? sourceParityPackPath.extension().string() : std::string{".json"};
  return sourceParityPackPath.parent_path() / (sourceParityPackPath.stem().string() + ".phase-20-export" + extension);
}

std::string buildBootstrapSuccessMessage(const bool keepWindowVisible, const std::string_view controlsSummary) {
  if (!keepWindowVisible) {
    return "SDL2 and Vulkan bootstrap created scene pipelines and presented one scene frame.";
  }

  return std::string(
    "SDL2 and Vulkan bootstrap created scene pipelines and continues presenting scene frames in the desktop window. "
  ) + std::string(controlsSummary);
}

VulkanBootstrapProbe runBootstrap(const bool keepWindowVisible, const std::filesystem::path& parityPackPath) {
  VulkanBootstrapProbe probe{
    false,
    false,
    false,
    false,
    false,
    false,
    false,
    false,
    false,
    false,
    false,
    false,
    false,
    false,
    false,
    false,
    false,
    false,
    false,
    false,
    false,
    false,
    false,
    false,
    false,
    false,
    false,
    {},
    {},
    -1,
    -1,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    {}
  };

  if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    probe.message = std::string("SDL initialization failed: ") + SDL_GetError();
    return probe;
  }

  probe.sdlInitialized = true;

  SDL_Window* window = SDL_CreateWindow(
    keepWindowVisible ? "Visual Electronics Vulkan" : "Visual Electronics Vulkan Probe",
    SDL_WINDOWPOS_UNDEFINED,
    SDL_WINDOWPOS_UNDEFINED,
    1280,
    720,
    static_cast<uint32_t>((keepWindowVisible ? SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE : SDL_WINDOW_HIDDEN) | SDL_WINDOW_VULKAN)
  );

  if (window == nullptr) {
    probe.message = std::string("SDL Vulkan window creation failed: ") + SDL_GetError();
    SDL_Quit();
    return probe;
  }

  probe.windowCreated = true;

  unsigned int extensionCount = 0;
  if (SDL_Vulkan_GetInstanceExtensions(window, &extensionCount, nullptr) != SDL_TRUE || extensionCount == 0) {
    probe.message = std::string("SDL Vulkan extension query failed: ") + SDL_GetError();
    SDL_DestroyWindow(window);
    SDL_Quit();
    return probe;
  }

  std::vector<const char*> extensionNames(extensionCount);
  if (SDL_Vulkan_GetInstanceExtensions(window, &extensionCount, extensionNames.data()) != SDL_TRUE) {
    probe.message = std::string("SDL Vulkan extension fetch failed: ") + SDL_GetError();
    SDL_DestroyWindow(window);
    SDL_Quit();
    return probe;
  }

  for (const char* extensionName : extensionNames) {
    probe.requiredExtensions.emplace_back(extensionName);
  }

  VkInstanceCreateFlags createFlags = 0;
  if (hasInstanceExtension(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME)) {
    probe.requiredExtensions.emplace_back(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
    createFlags |= VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
  }

  std::vector<const char*> enabledExtensions;
  enabledExtensions.reserve(probe.requiredExtensions.size());
  for (const auto& extensionName : probe.requiredExtensions) {
    enabledExtensions.push_back(extensionName.c_str());
  }

  probe.extensionsResolved = !enabledExtensions.empty();

  const VkApplicationInfo applicationInfo{
    .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
    .pNext = nullptr,
    .pApplicationName = "visual_electronics_vulkan",
    .applicationVersion = VK_MAKE_VERSION(0, 1, 0),
    .pEngineName = "visual_electronics_vulkan",
    .engineVersion = VK_MAKE_VERSION(0, 1, 0),
    .apiVersion = VK_API_VERSION_1_0,
  };

  const VkInstanceCreateInfo createInfo{
    .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
    .pNext = nullptr,
    .flags = createFlags,
    .pApplicationInfo = &applicationInfo,
    .enabledLayerCount = 0,
    .ppEnabledLayerNames = nullptr,
    .enabledExtensionCount = static_cast<uint32_t>(enabledExtensions.size()),
    .ppEnabledExtensionNames = enabledExtensions.data(),
  };

  VkInstance instance = VK_NULL_HANDLE;
  const VkResult instanceResult = vkCreateInstance(&createInfo, nullptr, &instance);
  if (instanceResult != VK_SUCCESS) {
    probe.message = "vkCreateInstance failed with code " + std::to_string(instanceResult);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return probe;
  }

  probe.instanceCreated = true;

  VkSurfaceKHR surface = VK_NULL_HANDLE;
  if (SDL_Vulkan_CreateSurface(window, instance, &surface) != SDL_TRUE) {
    probe.message = std::string("SDL Vulkan surface creation failed: ") + SDL_GetError();
    vkDestroyInstance(instance, nullptr);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return probe;
  }

  probe.surfaceCreated = true;

  const auto selectedPhysicalDevice = selectPhysicalDevice(instance, surface);
  if (!selectedPhysicalDevice.has_value()) {
    probe.message = "No Vulkan physical device with graphics and present queues was found for the SDL surface.";
    vkDestroySurfaceKHR(instance, surface, nullptr);
    vkDestroyInstance(instance, nullptr);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return probe;
  }

  probe.physicalDeviceSelected = true;
  probe.graphicsQueueFamilyFound = selectedPhysicalDevice->second.graphicsFamilyIndex.has_value();
  probe.presentQueueFamilyFound = selectedPhysicalDevice->second.presentFamilyIndex.has_value();
  probe.graphicsQueueFamilyIndex = static_cast<int>(selectedPhysicalDevice->second.graphicsFamilyIndex.value_or(UINT32_MAX));
  probe.presentQueueFamilyIndex = static_cast<int>(selectedPhysicalDevice->second.presentFamilyIndex.value_or(UINT32_MAX));

  VkPhysicalDeviceProperties physicalDeviceProperties{};
  vkGetPhysicalDeviceProperties(selectedPhysicalDevice->first, &physicalDeviceProperties);
  probe.physicalDeviceName = physicalDeviceProperties.deviceName;

  const float queuePriority = 1.0F;
  const std::set<uint32_t> uniqueQueueFamilies{
    selectedPhysicalDevice->second.graphicsFamilyIndex.value(),
    selectedPhysicalDevice->second.presentFamilyIndex.value()
  };
  std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
  queueCreateInfos.reserve(uniqueQueueFamilies.size());
  for (const uint32_t queueFamilyIndex : uniqueQueueFamilies) {
    queueCreateInfos.push_back(VkDeviceQueueCreateInfo{
      .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
      .pNext = nullptr,
      .flags = 0,
      .queueFamilyIndex = queueFamilyIndex,
      .queueCount = 1,
      .pQueuePriorities = &queuePriority,
    });
  }

  const char* requiredDeviceExtensions[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
  const VkDeviceCreateInfo deviceCreateInfo{
    .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
    .pNext = nullptr,
    .flags = 0,
    .queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size()),
    .pQueueCreateInfos = queueCreateInfos.data(),
    .enabledLayerCount = 0,
    .ppEnabledLayerNames = nullptr,
    .enabledExtensionCount = 1,
    .ppEnabledExtensionNames = requiredDeviceExtensions,
    .pEnabledFeatures = nullptr,
  };

  VkDevice device = VK_NULL_HANDLE;
  const VkResult deviceResult = vkCreateDevice(selectedPhysicalDevice->first, &deviceCreateInfo, nullptr, &device);
  if (deviceResult != VK_SUCCESS) {
    probe.message = "vkCreateDevice failed with code " + std::to_string(deviceResult);
    vkDestroySurfaceKHR(instance, surface, nullptr);
    vkDestroyInstance(instance, nullptr);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return probe;
  }

  probe.logicalDeviceCreated = true;

  auto destroyAndReturn = [&](const std::string& message) {
    probe.message = message;
    vkDestroyDevice(device, nullptr);
    vkDestroySurfaceKHR(instance, surface, nullptr);
    vkDestroyInstance(instance, nullptr);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return probe;
  };

  PcbInteractionState interactionState = createPcbInteractionState(PcbDesignParityPack{});
  try {
    interactionState = createPcbInteractionState(loadPcbDesignParityPack(parityPackPath));
  } catch (const std::exception& error) {
    return destroyAndReturn(std::string("Phase 20 interaction state load failed: ") + error.what());
  }

  const std::filesystem::path exportParityPackPath = buildExportParityPackPath(parityPackPath);
  probe.message = buildPcbInteractionControlsSummary(interactionState);

  bool recreateSwapchain = true;
  while (recreateSwapchain) {
    recreateSwapchain = false;

    int desiredWidth = 640;
    int desiredHeight = 480;
    if (keepWindowVisible) {
      SDL_Vulkan_GetDrawableSize(window, &desiredWidth, &desiredHeight);
      if (desiredWidth <= 0 || desiredHeight <= 0) {
        desiredWidth = 640;
        desiredHeight = 480;
      }
    }

    VkSurfaceCapabilitiesKHR surfaceCapabilities{};
    const VkResult surfaceCapabilitiesResult = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
      selectedPhysicalDevice->first,
      surface,
      &surfaceCapabilities
    );
    if (surfaceCapabilitiesResult != VK_SUCCESS) {
      return destroyAndReturn("vkGetPhysicalDeviceSurfaceCapabilitiesKHR failed with code " + std::to_string(surfaceCapabilitiesResult));
    }

    uint32_t formatCount = 0;
    const VkResult formatCountResult = vkGetPhysicalDeviceSurfaceFormatsKHR(
      selectedPhysicalDevice->first,
      surface,
      &formatCount,
      nullptr
    );
    if (formatCountResult != VK_SUCCESS) {
      return destroyAndReturn("vkGetPhysicalDeviceSurfaceFormatsKHR failed with code " + std::to_string(formatCountResult));
    }

    std::vector<VkSurfaceFormatKHR> surfaceFormats(formatCount);
    if (formatCount > 0) {
      const VkResult formatsResult = vkGetPhysicalDeviceSurfaceFormatsKHR(
        selectedPhysicalDevice->first,
        surface,
        &formatCount,
        surfaceFormats.data()
      );
      if (formatsResult != VK_SUCCESS) {
        return destroyAndReturn("vkGetPhysicalDeviceSurfaceFormatsKHR data fetch failed with code " + std::to_string(formatsResult));
      }
    }

    uint32_t presentModeCount = 0;
    const VkResult presentModeResult = vkGetPhysicalDeviceSurfacePresentModesKHR(
      selectedPhysicalDevice->first,
      surface,
      &presentModeCount,
      nullptr
    );
    if (presentModeResult != VK_SUCCESS) {
      return destroyAndReturn("vkGetPhysicalDeviceSurfacePresentModesKHR failed with code " + std::to_string(presentModeResult));
    }

    std::vector<VkPresentModeKHR> presentModes(presentModeCount);
    if (presentModeCount > 0) {
      const VkResult presentModesDataResult = vkGetPhysicalDeviceSurfacePresentModesKHR(
        selectedPhysicalDevice->first,
        surface,
        &presentModeCount,
        presentModes.data()
      );
      if (presentModesDataResult != VK_SUCCESS) {
        return destroyAndReturn("vkGetPhysicalDeviceSurfacePresentModesKHR data fetch failed with code " + std::to_string(presentModesDataResult));
      }
    }

    probe.swapchainSupportQueried = true;
    probe.swapchainFormatCount = formatCount;
    probe.presentModeCount = presentModeCount;

    if (surfaceFormats.empty() || presentModes.empty()) {
      return destroyAndReturn("Vulkan surface did not report any swapchain formats or present modes.");
    }

    const auto surfaceFormat = chooseSwapchainSurfaceFormat(surfaceFormats);
    const auto presentMode = chooseSwapchainPresentMode(presentModes);
    const auto extent = chooseSwapchainExtent(
      surfaceCapabilities,
      static_cast<uint32_t>(desiredWidth),
      static_cast<uint32_t>(desiredHeight)
    );
    const auto imageCount = chooseSwapchainImageCount(surfaceCapabilities);

    probe.swapchainSelectionResolved = true;
    probe.swapchainImageCount = imageCount;
    probe.swapchainExtentWidth = extent.width;
    probe.swapchainExtentHeight = extent.height;

    const uint32_t queueFamilyIndices[] = {
      selectedPhysicalDevice->second.graphicsFamilyIndex.value(),
      selectedPhysicalDevice->second.presentFamilyIndex.value()
    };

    const bool useConcurrentSharing = queueFamilyIndices[0] != queueFamilyIndices[1];
    const VkSwapchainCreateInfoKHR swapchainCreateInfo{
      .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
      .pNext = nullptr,
      .flags = 0,
      .surface = surface,
      .minImageCount = imageCount,
      .imageFormat = surfaceFormat.format,
      .imageColorSpace = surfaceFormat.colorSpace,
      .imageExtent = extent,
      .imageArrayLayers = 1,
      .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
      .imageSharingMode = useConcurrentSharing ? VK_SHARING_MODE_CONCURRENT : VK_SHARING_MODE_EXCLUSIVE,
      .queueFamilyIndexCount = useConcurrentSharing ? 2U : 0U,
      .pQueueFamilyIndices = useConcurrentSharing ? queueFamilyIndices : nullptr,
      .preTransform = surfaceCapabilities.currentTransform,
      .compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
      .presentMode = presentMode,
      .clipped = VK_TRUE,
      .oldSwapchain = VK_NULL_HANDLE,
    };

    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    const VkResult swapchainResult = vkCreateSwapchainKHR(device, &swapchainCreateInfo, nullptr, &swapchain);
    if (swapchainResult != VK_SUCCESS) {
      return destroyAndReturn("vkCreateSwapchainKHR failed with code " + std::to_string(swapchainResult));
    }

    probe.swapchainCreated = true;

    uint32_t swapchainImageCount = 0;
    const VkResult swapchainImageCountResult = vkGetSwapchainImagesKHR(device, swapchain, &swapchainImageCount, nullptr);
    if (swapchainImageCountResult != VK_SUCCESS || swapchainImageCount == 0) {
      vkDestroySwapchainKHR(device, swapchain, nullptr);
      return destroyAndReturn(
        "vkGetSwapchainImagesKHR count query failed with code " + std::to_string(swapchainImageCountResult)
      );
    }

    std::vector<VkImage> swapchainImages(swapchainImageCount);
    const VkResult swapchainImagesResult = vkGetSwapchainImagesKHR(
      device,
      swapchain,
      &swapchainImageCount,
      swapchainImages.data()
    );
    if (swapchainImagesResult != VK_SUCCESS) {
      vkDestroySwapchainKHR(device, swapchain, nullptr);
      return destroyAndReturn("vkGetSwapchainImagesKHR data fetch failed with code " + std::to_string(swapchainImagesResult));
    }

    std::vector<VkImageView> swapchainImageViews;
    swapchainImageViews.reserve(swapchainImages.size());
    for (const VkImage swapchainImage : swapchainImages) {
      const VkImageViewCreateInfo imageViewCreateInfo{
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .image = swapchainImage,
        .viewType = VK_IMAGE_VIEW_TYPE_2D,
        .format = surfaceFormat.format,
        .components = VkComponentMapping{
          .r = VK_COMPONENT_SWIZZLE_IDENTITY,
          .g = VK_COMPONENT_SWIZZLE_IDENTITY,
          .b = VK_COMPONENT_SWIZZLE_IDENTITY,
          .a = VK_COMPONENT_SWIZZLE_IDENTITY,
        },
        .subresourceRange = VkImageSubresourceRange{
          .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
          .baseMipLevel = 0,
          .levelCount = 1,
          .baseArrayLayer = 0,
          .layerCount = 1,
        },
      };

      VkImageView imageView = VK_NULL_HANDLE;
      const VkResult imageViewResult = vkCreateImageView(device, &imageViewCreateInfo, nullptr, &imageView);
      if (imageViewResult != VK_SUCCESS) {
        for (const VkImageView createdImageView : swapchainImageViews) {
          vkDestroyImageView(device, createdImageView, nullptr);
        }

        vkDestroySwapchainKHR(device, swapchain, nullptr);
        return destroyAndReturn("vkCreateImageView failed with code " + std::to_string(imageViewResult));
      }

      swapchainImageViews.push_back(imageView);
    }

    probe.swapchainImageViewsCreated = !swapchainImageViews.empty();
    probe.swapchainImageCount = swapchainImageCount;
    probe.swapchainImageViewCount = static_cast<unsigned int>(swapchainImageViews.size());

    const VkAttachmentDescription colorAttachment{
      .flags = 0,
      .format = surfaceFormat.format,
      .samples = VK_SAMPLE_COUNT_1_BIT,
      .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
      .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
      .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
      .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
      .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
      .finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
    };
    const VkAttachmentReference colorAttachmentReference{
      .attachment = 0,
      .layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
    };
    const VkSubpassDescription subpassDescription{
      .flags = 0,
      .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS,
      .inputAttachmentCount = 0,
      .pInputAttachments = nullptr,
      .colorAttachmentCount = 1,
      .pColorAttachments = &colorAttachmentReference,
      .pResolveAttachments = nullptr,
      .pDepthStencilAttachment = nullptr,
      .preserveAttachmentCount = 0,
      .pPreserveAttachments = nullptr,
    };
    const VkSubpassDependency subpassDependency{
      .srcSubpass = VK_SUBPASS_EXTERNAL,
      .dstSubpass = 0,
      .srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
      .dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
      .srcAccessMask = 0,
      .dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
      .dependencyFlags = 0,
    };
    const VkRenderPassCreateInfo renderPassCreateInfo{
      .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,
      .pNext = nullptr,
      .flags = 0,
      .attachmentCount = 1,
      .pAttachments = &colorAttachment,
      .subpassCount = 1,
      .pSubpasses = &subpassDescription,
      .dependencyCount = 1,
      .pDependencies = &subpassDependency,
    };

    VkRenderPass renderPass = VK_NULL_HANDLE;
    const VkResult renderPassResult = vkCreateRenderPass(device, &renderPassCreateInfo, nullptr, &renderPass);
    if (renderPassResult != VK_SUCCESS) {
      for (const VkImageView imageView : swapchainImageViews) {
        vkDestroyImageView(device, imageView, nullptr);
      }

      vkDestroySwapchainKHR(device, swapchain, nullptr);
      return destroyAndReturn("vkCreateRenderPass failed with code " + std::to_string(renderPassResult));
    }

    probe.renderPassCreated = true;

    std::vector<VkFramebuffer> framebuffers;
    framebuffers.reserve(swapchainImageViews.size());
    for (const VkImageView imageView : swapchainImageViews) {
      const VkImageView framebufferAttachments[] = {imageView};
      const VkFramebufferCreateInfo framebufferCreateInfo{
        .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .renderPass = renderPass,
        .attachmentCount = 1,
        .pAttachments = framebufferAttachments,
        .width = extent.width,
        .height = extent.height,
        .layers = 1,
      };

      VkFramebuffer framebuffer = VK_NULL_HANDLE;
      const VkResult framebufferResult = vkCreateFramebuffer(device, &framebufferCreateInfo, nullptr, &framebuffer);
      if (framebufferResult != VK_SUCCESS) {
        for (const VkFramebuffer createdFramebuffer : framebuffers) {
          vkDestroyFramebuffer(device, createdFramebuffer, nullptr);
        }

        vkDestroyRenderPass(device, renderPass, nullptr);
        for (const VkImageView createdImageView : swapchainImageViews) {
          vkDestroyImageView(device, createdImageView, nullptr);
        }

        vkDestroySwapchainKHR(device, swapchain, nullptr);
        return destroyAndReturn("vkCreateFramebuffer failed with code " + std::to_string(framebufferResult));
      }

      framebuffers.push_back(framebuffer);
    }

    probe.framebuffersCreated = !framebuffers.empty();
    probe.framebufferCount = static_cast<unsigned int>(framebuffers.size());

    PcbInteractionSnapshot interactionSnapshot{};
    SceneDrawPlan sceneDrawPlan = buildSceneDrawPlan(SceneMesh{});
    try {
      interactionSnapshot = buildPcbInteractionSnapshot(
        interactionState,
        static_cast<double>(extent.width),
        static_cast<double>(extent.height)
      );
      sceneDrawPlan = buildSceneDrawPlan(
        static_cast<double>(extent.width),
        static_cast<double>(extent.height),
        interactionSnapshot.workingCircuit.scene,
        interactionSnapshot.workingCircuit.waveform,
        interactionSnapshot.waveformSamples
      );
    } catch (const std::exception& error) {
      for (const VkFramebuffer framebuffer : framebuffers) {
        vkDestroyFramebuffer(device, framebuffer, nullptr);
      }

      vkDestroyRenderPass(device, renderPass, nullptr);
      for (const VkImageView imageView : swapchainImageViews) {
        vkDestroyImageView(device, imageView, nullptr);
      }

      vkDestroySwapchainKHR(device, swapchain, nullptr);
      return destroyAndReturn(std::string("Phase 20 scene rebuild failed: ") + error.what());
    }

    if (keepWindowVisible) {
      std::cout << buildPcbInteractionRuntimeStatus(interactionState, interactionSnapshot) << std::endl;
    }

    std::array<VkBuffer, 2> vertexBuffers{VK_NULL_HANDLE, VK_NULL_HANDLE};
    std::array<VkDeviceMemory, 2> vertexBufferMemory{VK_NULL_HANDLE, VK_NULL_HANDLE};
    auto destroyVertexBuffers = [&]() {
      for (std::size_t index = 0; index < vertexBuffers.size(); index += 1) {
        if (vertexBuffers[index] != VK_NULL_HANDLE) {
          vkDestroyBuffer(device, vertexBuffers[index], nullptr);
        }

        if (vertexBufferMemory[index] != VK_NULL_HANDLE) {
          vkFreeMemory(device, vertexBufferMemory[index], nullptr);
        }
      }
    };

    const std::array<const SceneDrawPass*, 2> drawPasses{
      &sceneDrawPlan.linePass,
      &sceneDrawPlan.trianglePass,
    };
    for (std::size_t index = 0; index < drawPasses.size(); index += 1) {
      const SceneDrawPass& drawPass = *drawPasses[index];
      if (drawPass.vertexBytes.empty()) {
        continue;
      }

      const VkBufferCreateInfo bufferCreateInfo{
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .size = static_cast<VkDeviceSize>(drawPass.vertexBytes.size()),
        .usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .queueFamilyIndexCount = 0,
        .pQueueFamilyIndices = nullptr,
      };
      const VkResult bufferResult = vkCreateBuffer(device, &bufferCreateInfo, nullptr, &vertexBuffers[index]);
      if (bufferResult != VK_SUCCESS) {
        destroyVertexBuffers();
        for (const VkFramebuffer framebuffer : framebuffers) {
          vkDestroyFramebuffer(device, framebuffer, nullptr);
        }

        vkDestroyRenderPass(device, renderPass, nullptr);
        for (const VkImageView imageView : swapchainImageViews) {
          vkDestroyImageView(device, imageView, nullptr);
        }

        vkDestroySwapchainKHR(device, swapchain, nullptr);
        return destroyAndReturn("vkCreateBuffer failed with code " + std::to_string(bufferResult));
      }

      VkMemoryRequirements memoryRequirements{};
      vkGetBufferMemoryRequirements(device, vertexBuffers[index], &memoryRequirements);
      const auto memoryTypeIndex = findMemoryType(
        selectedPhysicalDevice->first,
        memoryRequirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
      );
      if (!memoryTypeIndex.has_value()) {
        destroyVertexBuffers();
        for (const VkFramebuffer framebuffer : framebuffers) {
          vkDestroyFramebuffer(device, framebuffer, nullptr);
        }

        vkDestroyRenderPass(device, renderPass, nullptr);
        for (const VkImageView imageView : swapchainImageViews) {
          vkDestroyImageView(device, imageView, nullptr);
        }

        vkDestroySwapchainKHR(device, swapchain, nullptr);
        return destroyAndReturn("No host-visible Vulkan memory type was found for scene vertex buffers.");
      }

      const VkMemoryAllocateInfo memoryAllocateInfo{
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .pNext = nullptr,
        .allocationSize = memoryRequirements.size,
        .memoryTypeIndex = memoryTypeIndex.value(),
      };
      const VkResult memoryResult = vkAllocateMemory(device, &memoryAllocateInfo, nullptr, &vertexBufferMemory[index]);
      if (memoryResult != VK_SUCCESS) {
        destroyVertexBuffers();
        for (const VkFramebuffer framebuffer : framebuffers) {
          vkDestroyFramebuffer(device, framebuffer, nullptr);
        }

        vkDestroyRenderPass(device, renderPass, nullptr);
        for (const VkImageView imageView : swapchainImageViews) {
          vkDestroyImageView(device, imageView, nullptr);
        }

        vkDestroySwapchainKHR(device, swapchain, nullptr);
        return destroyAndReturn("vkAllocateMemory failed with code " + std::to_string(memoryResult));
      }

      void* mappedMemory = nullptr;
      const VkResult mapMemoryResult = vkMapMemory(
        device,
        vertexBufferMemory[index],
        0,
        static_cast<VkDeviceSize>(drawPass.vertexBytes.size()),
        0,
        &mappedMemory
      );
      if (mapMemoryResult != VK_SUCCESS) {
        destroyVertexBuffers();
        for (const VkFramebuffer framebuffer : framebuffers) {
          vkDestroyFramebuffer(device, framebuffer, nullptr);
        }

        vkDestroyRenderPass(device, renderPass, nullptr);
        for (const VkImageView imageView : swapchainImageViews) {
          vkDestroyImageView(device, imageView, nullptr);
        }

        vkDestroySwapchainKHR(device, swapchain, nullptr);
        return destroyAndReturn("vkMapMemory failed with code " + std::to_string(mapMemoryResult));
      }

      std::memcpy(mappedMemory, drawPass.vertexBytes.data(), drawPass.vertexBytes.size());
      vkUnmapMemory(device, vertexBufferMemory[index]);

      const VkResult bindBufferMemoryResult = vkBindBufferMemory(device, vertexBuffers[index], vertexBufferMemory[index], 0);
      if (bindBufferMemoryResult != VK_SUCCESS) {
        destroyVertexBuffers();
        for (const VkFramebuffer framebuffer : framebuffers) {
          vkDestroyFramebuffer(device, framebuffer, nullptr);
        }

        vkDestroyRenderPass(device, renderPass, nullptr);
        for (const VkImageView imageView : swapchainImageViews) {
          vkDestroyImageView(device, imageView, nullptr);
        }

        vkDestroySwapchainKHR(device, swapchain, nullptr);
        return destroyAndReturn("vkBindBufferMemory failed with code " + std::to_string(bindBufferMemoryResult));
      }
    }

    probe.vertexBuffersCreated = std::count_if(
      vertexBuffers.begin(),
      vertexBuffers.end(),
      [](const VkBuffer buffer) { return buffer != VK_NULL_HANDLE; }
    ) == drawPasses.size();
    probe.vertexBufferCount = static_cast<unsigned int>(std::count_if(
      vertexBuffers.begin(),
      vertexBuffers.end(),
      [](const VkBuffer buffer) { return buffer != VK_NULL_HANDLE; }
    ));

    const VkCommandPoolCreateInfo commandPoolCreateInfo{
      .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
      .pNext = nullptr,
      .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
      .queueFamilyIndex = selectedPhysicalDevice->second.graphicsFamilyIndex.value(),
    };

    VkCommandPool commandPool = VK_NULL_HANDLE;
    const VkResult commandPoolResult = vkCreateCommandPool(device, &commandPoolCreateInfo, nullptr, &commandPool);
    if (commandPoolResult != VK_SUCCESS) {
      destroyVertexBuffers();
      for (const VkFramebuffer framebuffer : framebuffers) {
        vkDestroyFramebuffer(device, framebuffer, nullptr);
      }

      vkDestroyRenderPass(device, renderPass, nullptr);
      for (const VkImageView imageView : swapchainImageViews) {
        vkDestroyImageView(device, imageView, nullptr);
      }

      vkDestroySwapchainKHR(device, swapchain, nullptr);
      return destroyAndReturn("vkCreateCommandPool failed with code " + std::to_string(commandPoolResult));
    }

    probe.commandPoolCreated = true;

    std::vector<VkCommandBuffer> commandBuffers(framebuffers.size(), VK_NULL_HANDLE);
    const VkCommandBufferAllocateInfo commandBufferAllocateInfo{
      .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
      .pNext = nullptr,
      .commandPool = commandPool,
      .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
      .commandBufferCount = static_cast<uint32_t>(commandBuffers.size()),
    };
    const VkResult commandBufferAllocateResult = vkAllocateCommandBuffers(
      device,
      &commandBufferAllocateInfo,
      commandBuffers.data()
    );
    if (commandBufferAllocateResult != VK_SUCCESS) {
      destroyVertexBuffers();
      vkDestroyCommandPool(device, commandPool, nullptr);
      for (const VkFramebuffer framebuffer : framebuffers) {
        vkDestroyFramebuffer(device, framebuffer, nullptr);
      }

      vkDestroyRenderPass(device, renderPass, nullptr);
      for (const VkImageView imageView : swapchainImageViews) {
        vkDestroyImageView(device, imageView, nullptr);
      }

      vkDestroySwapchainKHR(device, swapchain, nullptr);
      return destroyAndReturn("vkAllocateCommandBuffers failed with code " + std::to_string(commandBufferAllocateResult));
    }

    probe.commandBuffersAllocated = !commandBuffers.empty();
    probe.commandBufferCount = static_cast<unsigned int>(commandBuffers.size());

    const VkSemaphoreCreateInfo semaphoreCreateInfo{
      .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
      .pNext = nullptr,
      .flags = 0,
    };
    const VkFenceCreateInfo fenceCreateInfo{
      .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
      .pNext = nullptr,
      .flags = VK_FENCE_CREATE_SIGNALED_BIT,
    };

    VkSemaphore imageAvailableSemaphore = VK_NULL_HANDLE;
    const VkResult imageAvailableSemaphoreResult = vkCreateSemaphore(
      device,
      &semaphoreCreateInfo,
      nullptr,
      &imageAvailableSemaphore
    );
    if (imageAvailableSemaphoreResult != VK_SUCCESS) {
      vkFreeCommandBuffers(device, commandPool, static_cast<uint32_t>(commandBuffers.size()), commandBuffers.data());
      vkDestroyCommandPool(device, commandPool, nullptr);
      for (const VkFramebuffer framebuffer : framebuffers) {
        vkDestroyFramebuffer(device, framebuffer, nullptr);
      }

      vkDestroyRenderPass(device, renderPass, nullptr);
      for (const VkImageView imageView : swapchainImageViews) {
        vkDestroyImageView(device, imageView, nullptr);
      }

      vkDestroySwapchainKHR(device, swapchain, nullptr);
      return destroyAndReturn("vkCreateSemaphore image-available failed with code " + std::to_string(imageAvailableSemaphoreResult));
    }

    VkSemaphore renderFinishedSemaphore = VK_NULL_HANDLE;
    const VkResult renderFinishedSemaphoreResult = vkCreateSemaphore(
      device,
      &semaphoreCreateInfo,
      nullptr,
      &renderFinishedSemaphore
    );
    if (renderFinishedSemaphoreResult != VK_SUCCESS) {
      vkDestroySemaphore(device, imageAvailableSemaphore, nullptr);
      vkFreeCommandBuffers(device, commandPool, static_cast<uint32_t>(commandBuffers.size()), commandBuffers.data());
      vkDestroyCommandPool(device, commandPool, nullptr);
      for (const VkFramebuffer framebuffer : framebuffers) {
        vkDestroyFramebuffer(device, framebuffer, nullptr);
      }

      vkDestroyRenderPass(device, renderPass, nullptr);
      for (const VkImageView imageView : swapchainImageViews) {
        vkDestroyImageView(device, imageView, nullptr);
      }

      vkDestroySwapchainKHR(device, swapchain, nullptr);
      return destroyAndReturn("vkCreateSemaphore render-finished failed with code " + std::to_string(renderFinishedSemaphoreResult));
    }

    VkFence inFlightFence = VK_NULL_HANDLE;
    const VkResult fenceResult = vkCreateFence(device, &fenceCreateInfo, nullptr, &inFlightFence);
    if (fenceResult != VK_SUCCESS) {
      vkDestroySemaphore(device, renderFinishedSemaphore, nullptr);
      vkDestroySemaphore(device, imageAvailableSemaphore, nullptr);
      vkFreeCommandBuffers(device, commandPool, static_cast<uint32_t>(commandBuffers.size()), commandBuffers.data());
      vkDestroyCommandPool(device, commandPool, nullptr);
      for (const VkFramebuffer framebuffer : framebuffers) {
        vkDestroyFramebuffer(device, framebuffer, nullptr);
      }

      vkDestroyRenderPass(device, renderPass, nullptr);
      for (const VkImageView imageView : swapchainImageViews) {
        vkDestroyImageView(device, imageView, nullptr);
      }

      vkDestroySwapchainKHR(device, swapchain, nullptr);
      return destroyAndReturn("vkCreateFence failed with code " + std::to_string(fenceResult));
    }

    probe.synchronizationObjectsCreated = true;

    VkQueue graphicsQueue = VK_NULL_HANDLE;
    vkGetDeviceQueue(
      device,
      selectedPhysicalDevice->second.graphicsFamilyIndex.value(),
      0,
      &graphicsQueue
    );

    VkQueue presentQueue = VK_NULL_HANDLE;
    vkGetDeviceQueue(
      device,
      selectedPhysicalDevice->second.presentFamilyIndex.value(),
      0,
      &presentQueue
    );

    if (graphicsQueue == VK_NULL_HANDLE || presentQueue == VK_NULL_HANDLE) {
      destroyVertexBuffers();
      vkDestroyFence(device, inFlightFence, nullptr);
      vkDestroySemaphore(device, renderFinishedSemaphore, nullptr);
      vkDestroySemaphore(device, imageAvailableSemaphore, nullptr);
      vkFreeCommandBuffers(device, commandPool, static_cast<uint32_t>(commandBuffers.size()), commandBuffers.data());
      vkDestroyCommandPool(device, commandPool, nullptr);
      for (const VkFramebuffer framebuffer : framebuffers) {
        vkDestroyFramebuffer(device, framebuffer, nullptr);
      }

      vkDestroyRenderPass(device, renderPass, nullptr);
      for (const VkImageView imageView : swapchainImageViews) {
        vkDestroyImageView(device, imageView, nullptr);
      }

      vkDestroySwapchainKHR(device, swapchain, nullptr);
      return destroyAndReturn("vkGetDeviceQueue did not return valid graphics and present queues.");
    }
    const auto scenePipelinePlan = buildScenePipelinePlan(sceneDrawPlan, extent, surfaceFormat.format);
    const auto sceneShaderProgram = buildSceneShaderProgramSpec(scenePipelinePlan);

    std::vector<VkShaderModule> shaderModules;
    shaderModules.reserve(sceneShaderProgram.modules.size());
    for (const auto& shaderModuleSpec : sceneShaderProgram.modules) {
      const VkShaderModuleCreateInfo shaderModuleCreateInfo{
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .codeSize = shaderModuleSpec.spirvWords.size() * sizeof(std::uint32_t),
        .pCode = shaderModuleSpec.spirvWords.data(),
      };

      VkShaderModule shaderModule = VK_NULL_HANDLE;
      const VkResult shaderModuleResult = vkCreateShaderModule(device, &shaderModuleCreateInfo, nullptr, &shaderModule);
      if (shaderModuleResult != VK_SUCCESS) {
        for (const VkShaderModule createdShaderModule : shaderModules) {
          vkDestroyShaderModule(device, createdShaderModule, nullptr);
        }

        vkDestroyFence(device, inFlightFence, nullptr);
        vkDestroySemaphore(device, renderFinishedSemaphore, nullptr);
        vkDestroySemaphore(device, imageAvailableSemaphore, nullptr);
        vkFreeCommandBuffers(device, commandPool, static_cast<uint32_t>(commandBuffers.size()), commandBuffers.data());
        vkDestroyCommandPool(device, commandPool, nullptr);
        for (const VkFramebuffer framebuffer : framebuffers) {
          vkDestroyFramebuffer(device, framebuffer, nullptr);
        }

        vkDestroyRenderPass(device, renderPass, nullptr);
        for (const VkImageView imageView : swapchainImageViews) {
          vkDestroyImageView(device, imageView, nullptr);
        }

        vkDestroySwapchainKHR(device, swapchain, nullptr);
        return destroyAndReturn("vkCreateShaderModule failed with code " + std::to_string(shaderModuleResult));
      }

      shaderModules.push_back(shaderModule);
    }

    probe.shaderModulesCreated = shaderModules.size() == sceneShaderProgram.modules.size();
    probe.shaderModuleCount = static_cast<unsigned int>(shaderModules.size());

    const VkPipelineLayoutCreateInfo pipelineLayoutCreateInfo{
      .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
      .pNext = nullptr,
      .flags = 0,
      .setLayoutCount = 0,
      .pSetLayouts = nullptr,
      .pushConstantRangeCount = 0,
      .pPushConstantRanges = nullptr,
    };
    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
    const VkResult pipelineLayoutResult = vkCreatePipelineLayout(device, &pipelineLayoutCreateInfo, nullptr, &pipelineLayout);
    if (pipelineLayoutResult != VK_SUCCESS) {
      for (const VkShaderModule shaderModule : shaderModules) {
        vkDestroyShaderModule(device, shaderModule, nullptr);
      }

      vkDestroyFence(device, inFlightFence, nullptr);
      vkDestroySemaphore(device, renderFinishedSemaphore, nullptr);
      vkDestroySemaphore(device, imageAvailableSemaphore, nullptr);
      vkFreeCommandBuffers(device, commandPool, static_cast<uint32_t>(commandBuffers.size()), commandBuffers.data());
      vkDestroyCommandPool(device, commandPool, nullptr);
      for (const VkFramebuffer framebuffer : framebuffers) {
        vkDestroyFramebuffer(device, framebuffer, nullptr);
      }

      vkDestroyRenderPass(device, renderPass, nullptr);
      for (const VkImageView imageView : swapchainImageViews) {
        vkDestroyImageView(device, imageView, nullptr);
      }

      vkDestroySwapchainKHR(device, swapchain, nullptr);
      return destroyAndReturn("vkCreatePipelineLayout failed with code " + std::to_string(pipelineLayoutResult));
    }

    probe.pipelineLayoutCreated = true;

    const auto vertexBindingDescription = createSceneVertexBindingDescription();
    const auto vertexAttributeDescriptions = createSceneVertexAttributeDescriptions();
    const VkPipelineVertexInputStateCreateInfo vertexInputStateCreateInfo{
      .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
      .pNext = nullptr,
      .flags = 0,
      .vertexBindingDescriptionCount = 1,
      .pVertexBindingDescriptions = &vertexBindingDescription,
      .vertexAttributeDescriptionCount = static_cast<uint32_t>(vertexAttributeDescriptions.size()),
      .pVertexAttributeDescriptions = vertexAttributeDescriptions.data(),
    };
    const VkPipelineViewportStateCreateInfo viewportStateCreateInfo{
      .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
      .pNext = nullptr,
      .flags = 0,
      .viewportCount = 1,
      .pViewports = nullptr,
      .scissorCount = 1,
      .pScissors = nullptr,
    };
    const VkPipelineMultisampleStateCreateInfo multisampleStateCreateInfo{
      .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
      .pNext = nullptr,
      .flags = 0,
      .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
      .sampleShadingEnable = VK_FALSE,
      .minSampleShading = 1.0F,
      .pSampleMask = nullptr,
      .alphaToCoverageEnable = VK_FALSE,
      .alphaToOneEnable = VK_FALSE,
    };
    const VkPipelineColorBlendAttachmentState disabledBlendAttachmentState{
      .blendEnable = VK_FALSE,
      .srcColorBlendFactor = VK_BLEND_FACTOR_ONE,
      .dstColorBlendFactor = VK_BLEND_FACTOR_ZERO,
      .colorBlendOp = VK_BLEND_OP_ADD,
      .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
      .dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO,
      .alphaBlendOp = VK_BLEND_OP_ADD,
      .colorWriteMask = static_cast<VkColorComponentFlags>(
        VK_COLOR_COMPONENT_R_BIT |
        VK_COLOR_COMPONENT_G_BIT |
        VK_COLOR_COMPONENT_B_BIT |
        VK_COLOR_COMPONENT_A_BIT
      ),
    };
    const VkPipelineColorBlendAttachmentState enabledBlendAttachmentState{
      .blendEnable = VK_TRUE,
      .srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA,
      .dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
      .colorBlendOp = VK_BLEND_OP_ADD,
      .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
      .dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
      .alphaBlendOp = VK_BLEND_OP_ADD,
      .colorWriteMask = static_cast<VkColorComponentFlags>(
        VK_COLOR_COMPONENT_R_BIT |
        VK_COLOR_COMPONENT_G_BIT |
        VK_COLOR_COMPONENT_B_BIT |
        VK_COLOR_COMPONENT_A_BIT
      ),
    };
    const std::array<VkDynamicState, 2> dynamicStates{VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    const VkPipelineDynamicStateCreateInfo dynamicStateCreateInfo{
      .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
      .pNext = nullptr,
      .flags = 0,
      .dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()),
      .pDynamicStates = dynamicStates.data(),
    };

    std::vector<VkPipeline> graphicsPipelines;
    graphicsPipelines.reserve(2);
    const std::array<const ScenePipelinePassPlan*, 2> pipelinePasses{
      &scenePipelinePlan.linePass,
      &scenePipelinePlan.trianglePass,
    };
    for (const ScenePipelinePassPlan* pipelinePass : pipelinePasses) {
      const VkPipelineShaderStageCreateInfo shaderStages[] = {
        VkPipelineShaderStageCreateInfo{
          .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
          .pNext = nullptr,
          .flags = 0,
          .stage = sceneShaderProgram.modules[0].stage.stage,
          .module = shaderModules[0],
          .pName = sceneShaderProgram.modules[0].stage.entryPoint.c_str(),
          .pSpecializationInfo = nullptr,
        },
        VkPipelineShaderStageCreateInfo{
          .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
          .pNext = nullptr,
          .flags = 0,
          .stage = sceneShaderProgram.modules[1].stage.stage,
          .module = shaderModules[1],
          .pName = sceneShaderProgram.modules[1].stage.entryPoint.c_str(),
          .pSpecializationInfo = nullptr,
        },
      };
      const VkPipelineInputAssemblyStateCreateInfo inputAssemblyStateCreateInfo{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .topology = pipelinePass->topology,
        .primitiveRestartEnable = VK_FALSE,
      };
      const VkPipelineRasterizationStateCreateInfo rasterizationStateCreateInfo{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .depthClampEnable = VK_FALSE,
        .rasterizerDiscardEnable = VK_FALSE,
        .polygonMode = pipelinePass->polygonMode,
        .cullMode = pipelinePass->cullMode,
        .frontFace = pipelinePass->frontFace,
        .depthBiasEnable = VK_FALSE,
        .depthBiasConstantFactor = 0.0F,
        .depthBiasClamp = 0.0F,
        .depthBiasSlopeFactor = 0.0F,
        .lineWidth = 1.0F,
      };
      const VkPipelineColorBlendAttachmentState& colorBlendAttachmentState =
        pipelinePass->alphaBlendingEnabled ? enabledBlendAttachmentState : disabledBlendAttachmentState;
      const VkPipelineColorBlendStateCreateInfo colorBlendStateCreateInfo{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .logicOpEnable = VK_FALSE,
        .logicOp = VK_LOGIC_OP_COPY,
        .attachmentCount = 1,
        .pAttachments = &colorBlendAttachmentState,
        .blendConstants = {0.0F, 0.0F, 0.0F, 0.0F},
      };
      const VkGraphicsPipelineCreateInfo graphicsPipelineCreateInfo{
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .stageCount = 2,
        .pStages = shaderStages,
        .pVertexInputState = &vertexInputStateCreateInfo,
        .pInputAssemblyState = &inputAssemblyStateCreateInfo,
        .pTessellationState = nullptr,
        .pViewportState = &viewportStateCreateInfo,
        .pRasterizationState = &rasterizationStateCreateInfo,
        .pMultisampleState = &multisampleStateCreateInfo,
        .pDepthStencilState = nullptr,
        .pColorBlendState = &colorBlendStateCreateInfo,
        .pDynamicState = &dynamicStateCreateInfo,
        .layout = pipelineLayout,
        .renderPass = renderPass,
        .subpass = 0,
        .basePipelineHandle = VK_NULL_HANDLE,
        .basePipelineIndex = -1,
      };

      VkPipeline graphicsPipeline = VK_NULL_HANDLE;
      const VkResult graphicsPipelineResult = vkCreateGraphicsPipelines(
        device,
        VK_NULL_HANDLE,
        1,
        &graphicsPipelineCreateInfo,
        nullptr,
        &graphicsPipeline
      );
      if (graphicsPipelineResult != VK_SUCCESS) {
        for (const VkPipeline createdGraphicsPipeline : graphicsPipelines) {
          vkDestroyPipeline(device, createdGraphicsPipeline, nullptr);
        }
        vkDestroyPipelineLayout(device, pipelineLayout, nullptr);
        for (const VkShaderModule shaderModule : shaderModules) {
          vkDestroyShaderModule(device, shaderModule, nullptr);
        }

        vkDestroyFence(device, inFlightFence, nullptr);
        vkDestroySemaphore(device, renderFinishedSemaphore, nullptr);
        vkDestroySemaphore(device, imageAvailableSemaphore, nullptr);
        vkFreeCommandBuffers(device, commandPool, static_cast<uint32_t>(commandBuffers.size()), commandBuffers.data());
        vkDestroyCommandPool(device, commandPool, nullptr);
        for (const VkFramebuffer framebuffer : framebuffers) {
          vkDestroyFramebuffer(device, framebuffer, nullptr);
        }

        vkDestroyRenderPass(device, renderPass, nullptr);
        for (const VkImageView imageView : swapchainImageViews) {
          vkDestroyImageView(device, imageView, nullptr);
        }

        vkDestroySwapchainKHR(device, swapchain, nullptr);
        return destroyAndReturn("vkCreateGraphicsPipelines failed with code " + std::to_string(graphicsPipelineResult));
      }

      graphicsPipelines.push_back(graphicsPipeline);
    }

    probe.graphicsPipelinesCreated = graphicsPipelines.size() == pipelinePasses.size();
    probe.graphicsPipelineCount = static_cast<unsigned int>(graphicsPipelines.size());

    auto destroySceneGraphicsResources = [&]() {
      for (const VkPipeline graphicsPipeline : graphicsPipelines) {
        vkDestroyPipeline(device, graphicsPipeline, nullptr);
      }

      vkDestroyPipelineLayout(device, pipelineLayout, nullptr);
      for (const VkShaderModule shaderModule : shaderModules) {
        vkDestroyShaderModule(device, shaderModule, nullptr);
      }
      destroyVertexBuffers();
    };

    bool recordingSucceeded = true;
    std::string recordingFailureMessage;
    for (std::size_t index = 0; index < commandBuffers.size(); index += 1) {
      const VkCommandBufferBeginInfo commandBufferBeginInfo{
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .pNext = nullptr,
        .flags = 0,
        .pInheritanceInfo = nullptr,
      };
      const VkResult beginResult = vkBeginCommandBuffer(commandBuffers[index], &commandBufferBeginInfo);
      if (beginResult != VK_SUCCESS) {
        recordingSucceeded = false;
        recordingFailureMessage = "vkBeginCommandBuffer failed with code " + std::to_string(beginResult);
        break;
      }

      const VkClearValue clearValue{.color = {{0.05882353F, 0.10980392F, 0.16862746F, 1.0F}}};
      const VkRenderPassBeginInfo renderPassBeginInfo{
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
        .pNext = nullptr,
        .renderPass = renderPass,
        .framebuffer = framebuffers[index],
        .renderArea = VkRect2D{
          .offset = VkOffset2D{0, 0},
          .extent = extent,
        },
        .clearValueCount = 1,
        .pClearValues = &clearValue,
      };
      const VkViewport viewport{
        .x = 0.0F,
        .y = 0.0F,
        .width = static_cast<float>(extent.width),
        .height = static_cast<float>(extent.height),
        .minDepth = 0.0F,
        .maxDepth = 1.0F,
      };
      const VkRect2D scissor{
        .offset = VkOffset2D{0, 0},
        .extent = extent,
      };

      vkCmdBeginRenderPass(commandBuffers[index], &renderPassBeginInfo, VK_SUBPASS_CONTENTS_INLINE);
      vkCmdSetViewport(commandBuffers[index], 0, 1, &viewport);
      vkCmdSetScissor(commandBuffers[index], 0, 1, &scissor);

      if (vertexBuffers[0] != VK_NULL_HANDLE && sceneDrawPlan.linePass.vertexCount > 0) {
        const VkDeviceSize vertexOffset = 0;
        vkCmdBindPipeline(commandBuffers[index], VK_PIPELINE_BIND_POINT_GRAPHICS, graphicsPipelines[0]);
        vkCmdBindVertexBuffers(commandBuffers[index], 0, 1, &vertexBuffers[0], &vertexOffset);
        vkCmdDraw(commandBuffers[index], sceneDrawPlan.linePass.vertexCount, 1, 0, 0);
      }

      if (vertexBuffers[1] != VK_NULL_HANDLE && sceneDrawPlan.trianglePass.vertexCount > 0) {
        const VkDeviceSize vertexOffset = 0;
        vkCmdBindPipeline(commandBuffers[index], VK_PIPELINE_BIND_POINT_GRAPHICS, graphicsPipelines[1]);
        vkCmdBindVertexBuffers(commandBuffers[index], 0, 1, &vertexBuffers[1], &vertexOffset);
        vkCmdDraw(commandBuffers[index], sceneDrawPlan.trianglePass.vertexCount, 1, 0, 0);
      }

      vkCmdEndRenderPass(commandBuffers[index]);

      const VkResult endResult = vkEndCommandBuffer(commandBuffers[index]);
      if (endResult != VK_SUCCESS) {
        recordingSucceeded = false;
        recordingFailureMessage = "vkEndCommandBuffer failed with code " + std::to_string(endResult);
        break;
      }
    }

    if (!recordingSucceeded) {
      destroySceneGraphicsResources();
      vkDestroyFence(device, inFlightFence, nullptr);
      vkDestroySemaphore(device, renderFinishedSemaphore, nullptr);
      vkDestroySemaphore(device, imageAvailableSemaphore, nullptr);
      vkFreeCommandBuffers(device, commandPool, static_cast<uint32_t>(commandBuffers.size()), commandBuffers.data());
      vkDestroyCommandPool(device, commandPool, nullptr);
      for (const VkFramebuffer framebuffer : framebuffers) {
        vkDestroyFramebuffer(device, framebuffer, nullptr);
      }

      vkDestroyRenderPass(device, renderPass, nullptr);
      for (const VkImageView imageView : swapchainImageViews) {
        vkDestroyImageView(device, imageView, nullptr);
      }

      vkDestroySwapchainKHR(device, swapchain, nullptr);
      return destroyAndReturn(recordingFailureMessage);
    }

    probe.commandBuffersRecorded = true;

    constexpr const char* swapchainOutOfDateMessage =
      "Swapchain became out of date during desktop rendering and will be recreated.";
    auto submitSceneFrame = [&]() -> std::optional<std::string> {
      uint32_t acquiredImageIndex = 0;
      const VkResult acquireResult = vkAcquireNextImageKHR(
        device,
        swapchain,
        UINT64_MAX,
        imageAvailableSemaphore,
        VK_NULL_HANDLE,
        &acquiredImageIndex
      );
      if (acquireResult == VK_ERROR_OUT_OF_DATE_KHR) {
        return std::string(swapchainOutOfDateMessage);
      }

      if (acquireResult != VK_SUCCESS && acquireResult != VK_SUBOPTIMAL_KHR) {
        return "vkAcquireNextImageKHR failed with code " + std::to_string(acquireResult);
      }

      probe.frameAcquired = true;
      probe.presentedImageIndex = acquiredImageIndex;

      const VkPipelineStageFlags waitStages[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
      const VkSubmitInfo submitInfo{
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .pNext = nullptr,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = &imageAvailableSemaphore,
        .pWaitDstStageMask = waitStages,
        .commandBufferCount = 1,
        .pCommandBuffers = &commandBuffers[acquiredImageIndex],
        .signalSemaphoreCount = 1,
        .pSignalSemaphores = &renderFinishedSemaphore,
      };

      const VkResult resetFenceResult = vkResetFences(device, 1, &inFlightFence);
      if (resetFenceResult != VK_SUCCESS) {
        return "vkResetFences failed with code " + std::to_string(resetFenceResult);
      }

      const VkResult submitResult = vkQueueSubmit(graphicsQueue, 1, &submitInfo, inFlightFence);
      if (submitResult != VK_SUCCESS) {
        return "vkQueueSubmit failed with code " + std::to_string(submitResult);
      }

      probe.frameSubmitted = true;

      const VkResult waitFenceResult = vkWaitForFences(device, 1, &inFlightFence, VK_TRUE, UINT64_MAX);
      if (waitFenceResult != VK_SUCCESS) {
        return "vkWaitForFences failed with code " + std::to_string(waitFenceResult);
      }

      const VkPresentInfoKHR presentInfo{
        .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
        .pNext = nullptr,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = &renderFinishedSemaphore,
        .swapchainCount = 1,
        .pSwapchains = &swapchain,
        .pImageIndices = &acquiredImageIndex,
        .pResults = nullptr,
      };
      const VkResult presentResult = vkQueuePresentKHR(presentQueue, &presentInfo);
      if (presentResult == VK_ERROR_OUT_OF_DATE_KHR) {
        return std::string(swapchainOutOfDateMessage);
      }

      if (presentResult != VK_SUCCESS && presentResult != VK_SUBOPTIMAL_KHR) {
        return "vkQueuePresentKHR failed with code " + std::to_string(presentResult);
      }

      probe.framePresented = true;

      const VkResult presentQueueIdleResult = vkQueueWaitIdle(presentQueue);
      if (presentQueueIdleResult != VK_SUCCESS) {
        return "vkQueueWaitIdle failed with code " + std::to_string(presentQueueIdleResult);
      }

      return std::nullopt;
    };

    if (const auto frameError = submitSceneFrame(); frameError.has_value()) {
      if (keepWindowVisible && *frameError == swapchainOutOfDateMessage) {
        destroySceneGraphicsResources();
        vkDestroyFence(device, inFlightFence, nullptr);
        vkDestroySemaphore(device, renderFinishedSemaphore, nullptr);
        vkDestroySemaphore(device, imageAvailableSemaphore, nullptr);
        vkFreeCommandBuffers(device, commandPool, static_cast<uint32_t>(commandBuffers.size()), commandBuffers.data());
        vkDestroyCommandPool(device, commandPool, nullptr);
        for (const VkFramebuffer framebuffer : framebuffers) {
          vkDestroyFramebuffer(device, framebuffer, nullptr);
        }

        vkDestroyRenderPass(device, renderPass, nullptr);
        for (const VkImageView imageView : swapchainImageViews) {
          vkDestroyImageView(device, imageView, nullptr);
        }

        vkDestroySwapchainKHR(device, swapchain, nullptr);
        recreateSwapchain = true;
        continue;
      }

      destroySceneGraphicsResources();
      vkDestroyFence(device, inFlightFence, nullptr);
      vkDestroySemaphore(device, renderFinishedSemaphore, nullptr);
      vkDestroySemaphore(device, imageAvailableSemaphore, nullptr);
      vkFreeCommandBuffers(device, commandPool, static_cast<uint32_t>(commandBuffers.size()), commandBuffers.data());
      vkDestroyCommandPool(device, commandPool, nullptr);
      for (const VkFramebuffer framebuffer : framebuffers) {
        vkDestroyFramebuffer(device, framebuffer, nullptr);
      }

      vkDestroyRenderPass(device, renderPass, nullptr);
      for (const VkImageView imageView : swapchainImageViews) {
        vkDestroyImageView(device, imageView, nullptr);
      }

      vkDestroySwapchainKHR(device, swapchain, nullptr);
      return destroyAndReturn(*frameError);
    }

    if (keepWindowVisible) {
      bool isRunning = true;
      while (isRunning) {
        SDL_Event event{};
        while (SDL_PollEvent(&event) != 0) {
          if (event.type == SDL_QUIT) {
            isRunning = false;
          } else if (event.type == SDL_KEYDOWN && event.key.repeat == 0) {
            const auto command = mapInteractionKey(event.key.keysym.sym);
            if (command == InteractionCommand::saveParityPack) {
              try {
                savePcbDesignParityPack(
                  buildPcbExportParityPack(interactionState),
                  exportParityPackPath
                );
                probe.message = "Saved parity pack export to " + exportParityPackPath.string();
              } catch (const std::exception& error) {
                probe.message = std::string("Phase 20 parity pack export failed: ") + error.what();
              }

              std::cout << probe.message << std::endl;
              continue;
            }

            if (command == InteractionCommand::loadSavedParityPack || command == InteractionCommand::reloadSourceParityPack) {
              const auto& nextParityPackPath = command == InteractionCommand::loadSavedParityPack
                ? exportParityPackPath
                : parityPackPath;

              try {
                replacePcbInteractionParityPack(
                  interactionState,
                  loadPcbDesignParityPack(nextParityPackPath)
                );
                recreateSwapchain = true;
                isRunning = false;
                probe.message = command == InteractionCommand::loadSavedParityPack
                  ? "Loaded parity pack export from " + nextParityPackPath.string()
                  : "Reloaded source parity pack from " + nextParityPackPath.string();
              } catch (const std::exception& error) {
                probe.message = std::string("Phase 20 parity pack import failed: ") + error.what();
              }

              std::cout << probe.message << std::endl;
              continue;
            }

            const bool stateChanged = applyPcbInteractionCommand(interactionState, command);
            if (stateChanged) {
              recreateSwapchain = true;
              isRunning = false;
              probe.message = buildPcbInteractionControlsSummary(interactionState);
              std::cout << probe.message << std::endl;
            }
          }
        }

        if (!isRunning) {
          break;
        }

        if (const auto frameError = submitSceneFrame(); frameError.has_value()) {
          if (*frameError == swapchainOutOfDateMessage) {
            recreateSwapchain = true;
            break;
          }

          destroySceneGraphicsResources();
          vkDestroyFence(device, inFlightFence, nullptr);
          vkDestroySemaphore(device, renderFinishedSemaphore, nullptr);
          vkDestroySemaphore(device, imageAvailableSemaphore, nullptr);
          vkFreeCommandBuffers(device, commandPool, static_cast<uint32_t>(commandBuffers.size()), commandBuffers.data());
          vkDestroyCommandPool(device, commandPool, nullptr);
          for (const VkFramebuffer framebuffer : framebuffers) {
            vkDestroyFramebuffer(device, framebuffer, nullptr);
          }

          vkDestroyRenderPass(device, renderPass, nullptr);
          for (const VkImageView imageView : swapchainImageViews) {
            vkDestroyImageView(device, imageView, nullptr);
          }

          vkDestroySwapchainKHR(device, swapchain, nullptr);
          return destroyAndReturn(*frameError);
        }

        SDL_Delay(16);
      }
    }

    destroySceneGraphicsResources();

    vkDestroyFence(device, inFlightFence, nullptr);
    vkDestroySemaphore(device, renderFinishedSemaphore, nullptr);
    vkDestroySemaphore(device, imageAvailableSemaphore, nullptr);
    vkFreeCommandBuffers(device, commandPool, static_cast<uint32_t>(commandBuffers.size()), commandBuffers.data());
    vkDestroyCommandPool(device, commandPool, nullptr);

    for (const VkFramebuffer framebuffer : framebuffers) {
      vkDestroyFramebuffer(device, framebuffer, nullptr);
    }

    vkDestroyRenderPass(device, renderPass, nullptr);

    for (const VkImageView imageView : swapchainImageViews) {
      vkDestroyImageView(device, imageView, nullptr);
    }

    vkDestroySwapchainKHR(device, swapchain, nullptr);
  }

  if (probe.message.empty()) {
    probe.message = buildBootstrapSuccessMessage(
      keepWindowVisible,
      buildPcbInteractionControlsSummary(interactionState)
    );
  }

  vkDestroyDevice(device, nullptr);
  vkDestroySurfaceKHR(instance, surface, nullptr);
  vkDestroyInstance(instance, nullptr);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return probe;
}

VulkanBootstrapProbe runVulkanWindow() {
  return runBootstrap(true, defaultBootstrapParityPackPath());
}

VulkanBootstrapProbe runVulkanWindow(const std::filesystem::path& parityPackPath) {
  return runBootstrap(true, parityPackPath);
}

VulkanBootstrapProbe probeVulkanBootstrap() {
  return runBootstrap(false, defaultBootstrapParityPackPath());
}

}  // namespace visual_electronics_vulkan