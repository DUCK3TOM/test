#include "oglx/device/OglxDevice.hpp"
#include "oglx/vksc/OglxVkCheck.hpp"

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <algorithm>
#include <limits>

namespace {
VkResult CreateDebugUtilsMessengerEXT(
    VkInstance instance,
    const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo,
    const VkAllocationCallbacks* pAllocator,
    VkDebugUtilsMessengerEXT* pDebugMessenger) noexcept {
    const auto func = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));
    if (func == nullptr) {
        return VK_ERROR_EXTENSION_NOT_PRESENT;
    }
    return func(instance, pCreateInfo, pAllocator, pDebugMessenger);
}

void DestroyDebugUtilsMessengerEXT(
    VkInstance instance,
    VkDebugUtilsMessengerEXT debugMessenger,
    const VkAllocationCallbacks* pAllocator) noexcept {
    const auto func = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"));
    if (func != nullptr) {
        func(instance, debugMessenger, pAllocator);
    }
}

struct QueueFamilyIndices final {
    std::optional<uint32_t> graphicsFamily{};
    std::optional<uint32_t> presentFamily{};
    bool IsComplete() const noexcept { return graphicsFamily.has_value() && presentFamily.has_value(); }
};

struct SwapChainSupportDetails final {
    VkSurfaceCapabilitiesKHR capabilities{};
    std::vector<VkSurfaceFormatKHR> formats{};
    std::vector<VkPresentModeKHR> presentModes{};
};

void PopulateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo) noexcept {
    auto debugCallback = [](
        VkDebugUtilsMessageSeverityFlagBitsEXT,
        VkDebugUtilsMessageTypeFlagsEXT,
        const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
        void*) -> VkBool32 {
            (void)pCallbackData;
            return VK_FALSE;
        };

    createInfo = {};
    createInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    createInfo.messageSeverity =
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    createInfo.messageType =
        VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    createInfo.pfnUserCallback = debugCallback;
}

std::vector<const char*> GetRequiredExtensions(bool enableValidationLayers) {
    uint32_t glfwExtensionCount = 0U;
    const char** glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
    std::vector<const char*> extensions(glfwExtensions, glfwExtensions + glfwExtensionCount);
    if (enableValidationLayers) {
        extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    }
    return extensions;
}

bool CheckValidationLayerSupport(const std::vector<const char*>& validationLayers) {
    uint32_t layerCount = 0U;
    if (!oglxVkIsSuccess(vkEnumerateInstanceLayerProperties(&layerCount, nullptr))) {
        return false;
    }
    std::vector<VkLayerProperties> availableLayers(layerCount);
    if (!oglxVkIsSuccess(vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data()))) {
        return false;
    }

    for (const char* layerName : validationLayers) {
        bool layerFound = false;
        for (const auto& layerProperties : availableLayers) {
            if (strcmp(layerName, layerProperties.layerName) == 0) {
                layerFound = true;
                break;
            }
        }
        if (!layerFound) {
            return false;
        }
    }
    return true;
}

bool FindQueueFamilies(VkPhysicalDevice device, VkSurfaceKHR surface, QueueFamilyIndices& outIndices) {
    QueueFamilyIndices indices{};
    uint32_t queueFamilyCount = 0U;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);
    std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, queueFamilies.data());

    for (uint32_t i = 0U; i < queueFamilyCount; ++i) {
        if ((queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0U) {
            indices.graphicsFamily = i;
        }
        VkBool32 presentSupport = VK_FALSE;
        if (!oglxVkIsSuccess(vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface, &presentSupport))) {
            return false;
        }
        if (presentSupport == VK_TRUE) {
            indices.presentFamily = i;
        }
        if (indices.IsComplete()) {
            break;
        }
    }
    outIndices = indices;
    return true;
}

bool CheckDeviceExtensionSupport(VkPhysicalDevice device, const std::vector<const char*>& deviceExtensions) {
    uint32_t extensionCount = 0U;
    if (!oglxVkIsSuccess(vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, nullptr))) {
        return false;
    }
    std::vector<VkExtensionProperties> availableExtensions(extensionCount);
    if (!oglxVkIsSuccess(vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, availableExtensions.data()))) {
        return false;
    }

    std::set<std::string> requiredExtensions(deviceExtensions.begin(), deviceExtensions.end());
    for (const auto& extension : availableExtensions) {
        requiredExtensions.erase(extension.extensionName);
    }
    return requiredExtensions.empty();
}

bool QuerySwapChainSupport(VkPhysicalDevice device, VkSurfaceKHR surface, SwapChainSupportDetails& outDetails) {
    SwapChainSupportDetails details{};
    if (!oglxVkIsSuccess(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface, &details.capabilities))) {
        return false;
    }

    uint32_t formatCount = 0U;
    if (!oglxVkIsSuccess(vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, nullptr))) {
        return false;
    }
    if (formatCount != 0U) {
        details.formats.resize(formatCount);
        if (!oglxVkIsSuccess(vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, details.formats.data()))) {
            return false;
        }
    }

    uint32_t presentModeCount = 0U;
    if (!oglxVkIsSuccess(vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentModeCount, nullptr))) {
        return false;
    }
    if (presentModeCount != 0U) {
        details.presentModes.resize(presentModeCount);
        if (!oglxVkIsSuccess(vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentModeCount, details.presentModes.data()))) {
            return false;
        }
    }
    outDetails = details;
    return true;
}

VkSurfaceFormatKHR ChooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& formats) {
    for (const auto& f : formats) {
        if (f.format == VK_FORMAT_B8G8R8A8_SRGB && f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            return f;
        }
    }
    return formats[0];
}

VkPresentModeKHR ChooseSwapPresentMode(const std::vector<VkPresentModeKHR>& modes) {
    for (const auto mode : modes) {
        if (mode == VK_PRESENT_MODE_IMMEDIATE_KHR) {
            return mode;
        }
    }
    for (const auto mode : modes) {
        if (mode == VK_PRESENT_MODE_MAILBOX_KHR) {
            return mode;
        }
    }
    return VK_PRESENT_MODE_FIFO_KHR;
}

VkExtent2D ChooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities, void* nativeWindow) {
    if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max()) {
        return capabilities.currentExtent;
    }
    int width = 0;
    int height = 0;
    glfwGetFramebufferSize(static_cast<GLFWwindow*>(nativeWindow), &width, &height);
    VkExtent2D actualExtent{
        static_cast<uint32_t>(width),
        static_cast<uint32_t>(height)
    };
    actualExtent.width = std::clamp(actualExtent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
    actualExtent.height = std::clamp(actualExtent.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);
    return actualExtent;
}

} // namespace

bool OglxDevice::Initialize(const OglxDeviceCreateInfo& createInfo, OglxDeviceHandles& handles, std::string& fatalError) noexcept {
    fatalError.clear();
    if (createInfo.nativeWindow == nullptr || createInfo.validationLayers == nullptr || createInfo.deviceExtensions == nullptr) {
        fatalError = "Invalid OglxDeviceCreateInfo";
        return false;
    }

    if (createInfo.enableValidationLayers && !CheckValidationLayerSupport(*createInfo.validationLayers)) {
        fatalError = "Validation layers requested, but not available.";
        return false;
    }

    VkApplicationInfo appInfo{};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "OGLX";
    appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.pEngineName = "OGLX";
    appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.apiVersion = VK_API_VERSION_1_0;

    const std::vector<const char*> extensions = GetRequiredExtensions(createInfo.enableValidationLayers);
    VkInstanceCreateInfo instanceCreateInfo{};
    instanceCreateInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    instanceCreateInfo.pApplicationInfo = &appInfo;
    instanceCreateInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
    instanceCreateInfo.ppEnabledExtensionNames = extensions.data();

    VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo{};
    if (createInfo.enableValidationLayers) {
        instanceCreateInfo.enabledLayerCount = static_cast<uint32_t>(createInfo.validationLayers->size());
        instanceCreateInfo.ppEnabledLayerNames = createInfo.validationLayers->data();
        PopulateDebugMessengerCreateInfo(debugCreateInfo);
        instanceCreateInfo.pNext = &debugCreateInfo;
    }

    if (!oglxVkCheckWithMessage(vkCreateInstance(&instanceCreateInfo, nullptr, &handles.instance),
        "Failed to create VkInstance.", fatalError)) {
        return false;
    }

    if (createInfo.enableValidationLayers) {
        PopulateDebugMessengerCreateInfo(debugCreateInfo);
        if (!oglxVkCheckWithMessage(CreateDebugUtilsMessengerEXT(handles.instance, &debugCreateInfo, nullptr, &handles.debugMessenger),
            "Failed to create debug messenger.", fatalError)) {
            return false;
        }
    }

    if (!oglxVkCheckWithMessage(glfwCreateWindowSurface(handles.instance, static_cast<GLFWwindow*>(createInfo.nativeWindow), nullptr, &handles.surface),
        "Failed to create surface.", fatalError)) {
        return false;
    }

    uint32_t deviceCount = 0U;
    if (!oglxVkCheckWithMessage(vkEnumeratePhysicalDevices(handles.instance, &deviceCount, nullptr),
        "Failed to enumerate physical devices (count).", fatalError)) {
        return false;
    }
    if (deviceCount == 0U) {
        fatalError = "No Vulkan physical devices found.";
        return false;
    }
    std::vector<VkPhysicalDevice> devices(deviceCount);
    if (!oglxVkCheckWithMessage(vkEnumeratePhysicalDevices(handles.instance, &deviceCount, devices.data()),
        "Failed to enumerate physical devices (list).", fatalError)) {
        return false;
    }

    for (const auto dev : devices) {
        QueueFamilyIndices indices{};
        if (!FindQueueFamilies(dev, handles.surface, indices)) {
            continue;
        }
        const bool extensionsOk = CheckDeviceExtensionSupport(dev, *createInfo.deviceExtensions);
        bool swapchainOk = false;
        if (extensionsOk) {
            SwapChainSupportDetails details{};
            if (QuerySwapChainSupport(dev, handles.surface, details)) {
                swapchainOk = !details.formats.empty() && !details.presentModes.empty();
            }
        }
        VkPhysicalDeviceFeatures features{};
        vkGetPhysicalDeviceFeatures(dev, &features);
        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(dev, &properties);
        const bool timestampSupport = properties.limits.timestampComputeAndGraphics != 0U;
        if (indices.IsComplete() && extensionsOk && swapchainOk && features.samplerAnisotropy == VK_TRUE && features.wideLines == VK_TRUE && timestampSupport) {
            handles.physicalDevice = dev;
            handles.gpuTimestampPeriod = properties.limits.timestampPeriod;
            break;
        }
    }
    if (handles.physicalDevice == VK_NULL_HANDLE) {
        fatalError = "Failed to select suitable physical device.";
        return false;
    }

    QueueFamilyIndices queueIndices{};
    if (!FindQueueFamilies(handles.physicalDevice, handles.surface, queueIndices)) {
        fatalError = "Failed to query queue families.";
        return false;
    }
    const std::set<uint32_t> uniqueQueueFamilies{queueIndices.graphicsFamily.value(), queueIndices.presentFamily.value()};
    const float queuePriority = 1.0F;
    std::vector<VkDeviceQueueCreateInfo> queueCreateInfos{};
    queueCreateInfos.reserve(uniqueQueueFamilies.size());
    for (const uint32_t family : uniqueQueueFamilies) {
        VkDeviceQueueCreateInfo qci{};
        qci.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        qci.queueFamilyIndex = family;
        qci.queueCount = 1U;
        qci.pQueuePriorities = &queuePriority;
        queueCreateInfos.push_back(qci);
    }

    VkPhysicalDeviceFeatures deviceFeatures{};
    deviceFeatures.samplerAnisotropy = VK_TRUE;
    deviceFeatures.wideLines = VK_TRUE;

    VkDeviceCreateInfo deviceCreateInfo{};
    deviceCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    deviceCreateInfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size());
    deviceCreateInfo.pQueueCreateInfos = queueCreateInfos.data();
    deviceCreateInfo.pEnabledFeatures = &deviceFeatures;
    deviceCreateInfo.enabledExtensionCount = static_cast<uint32_t>(createInfo.deviceExtensions->size());
    deviceCreateInfo.ppEnabledExtensionNames = createInfo.deviceExtensions->data();
    if (createInfo.enableValidationLayers) {
        deviceCreateInfo.enabledLayerCount = static_cast<uint32_t>(createInfo.validationLayers->size());
        deviceCreateInfo.ppEnabledLayerNames = createInfo.validationLayers->data();
    }

    if (!oglxVkCheckWithMessage(vkCreateDevice(handles.physicalDevice, &deviceCreateInfo, nullptr, &handles.device),
        "Failed to create logical device.", fatalError)) {
        return false;
    }
    vkGetDeviceQueue(handles.device, queueIndices.graphicsFamily.value(), 0U, &handles.graphicsQueue);
    vkGetDeviceQueue(handles.device, queueIndices.presentFamily.value(), 0U, &handles.presentQueue);

    SwapChainSupportDetails swapChainSupport{};
    if (!QuerySwapChainSupport(handles.physicalDevice, handles.surface, swapChainSupport)) {
        fatalError = "Failed to query swapchain support details.";
        return false;
    }
    const VkSurfaceFormatKHR surfaceFormat = ChooseSwapSurfaceFormat(swapChainSupport.formats);
    const VkPresentModeKHR presentMode = ChooseSwapPresentMode(swapChainSupport.presentModes);
    const VkExtent2D extent = ChooseSwapExtent(swapChainSupport.capabilities, createInfo.nativeWindow);

    uint32_t imageCount = swapChainSupport.capabilities.minImageCount + 1U;
    if (swapChainSupport.capabilities.maxImageCount > 0U && imageCount > swapChainSupport.capabilities.maxImageCount) {
        imageCount = swapChainSupport.capabilities.maxImageCount;
    }

    VkSwapchainCreateInfoKHR swapchainInfo{};
    swapchainInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    swapchainInfo.surface = handles.surface;
    swapchainInfo.minImageCount = imageCount;
    swapchainInfo.imageFormat = surfaceFormat.format;
    swapchainInfo.imageColorSpace = surfaceFormat.colorSpace;
    swapchainInfo.imageExtent = extent;
    swapchainInfo.imageArrayLayers = 1U;
    swapchainInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

    const uint32_t queueFamilyIndices[] = {queueIndices.graphicsFamily.value(), queueIndices.presentFamily.value()};
    if (queueIndices.graphicsFamily != queueIndices.presentFamily) {
        swapchainInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        swapchainInfo.queueFamilyIndexCount = 2U;
        swapchainInfo.pQueueFamilyIndices = queueFamilyIndices;
    } else {
        swapchainInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }
    swapchainInfo.preTransform = swapChainSupport.capabilities.currentTransform;
    swapchainInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    swapchainInfo.presentMode = presentMode;
    swapchainInfo.clipped = VK_TRUE;
    swapchainInfo.oldSwapchain = VK_NULL_HANDLE;

    if (!oglxVkCheckWithMessage(vkCreateSwapchainKHR(handles.device, &swapchainInfo, nullptr, &handles.swapChain),
        "Failed to create swap chain.", fatalError)) {
        return false;
    }

    if (!oglxVkCheckWithMessage(vkGetSwapchainImagesKHR(handles.device, handles.swapChain, &imageCount, nullptr),
        "Failed to query swapchain image count.", fatalError)) {
        return false;
    }
    handles.swapChainImages.resize(imageCount);
    if (!oglxVkCheckWithMessage(vkGetSwapchainImagesKHR(handles.device, handles.swapChain, &imageCount, handles.swapChainImages.data()),
        "Failed to get swapchain images.", fatalError)) {
        return false;
    }
    handles.swapChainImageFormat = surfaceFormat.format;
    handles.swapChainExtent = extent;
    return true;
}

void OglxDevice::Cleanup(OglxDeviceHandles& handles, bool enableValidationLayers) noexcept {
    if (handles.swapChain != VK_NULL_HANDLE && handles.device != VK_NULL_HANDLE) {
        vkDestroySwapchainKHR(handles.device, handles.swapChain, nullptr);
        handles.swapChain = VK_NULL_HANDLE;
    }
    if (handles.device != VK_NULL_HANDLE) {
        vkDestroyDevice(handles.device, nullptr);
        handles.device = VK_NULL_HANDLE;
    }
    if (handles.surface != VK_NULL_HANDLE && handles.instance != VK_NULL_HANDLE) {
        vkDestroySurfaceKHR(handles.instance, handles.surface, nullptr);
        handles.surface = VK_NULL_HANDLE;
    }
    if (enableValidationLayers && handles.debugMessenger != VK_NULL_HANDLE && handles.instance != VK_NULL_HANDLE) {
        DestroyDebugUtilsMessengerEXT(handles.instance, handles.debugMessenger, nullptr);
        handles.debugMessenger = VK_NULL_HANDLE;
    }
    if (handles.instance != VK_NULL_HANDLE) {
        vkDestroyInstance(handles.instance, nullptr);
        handles.instance = VK_NULL_HANDLE;
    }
}

