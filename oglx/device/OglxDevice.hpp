#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#define VK_USE_PLATFORM_WIN32_KHR
#include <vulkan/vulkan.h>

#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <vector>

/**
 * @brief Vulkan 设备核心句柄集合。
 *
 * @pre 调用方保证 window 已创建。
 * @post 所有句柄在 Initialize 成功后有效；调用 Cleanup 后重置为 VK_NULL_HANDLE。
 */
struct OglxDeviceHandles final {
    VkInstance instance = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT debugMessenger = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    VkQueue graphicsQueue = VK_NULL_HANDLE;
    VkQueue presentQueue = VK_NULL_HANDLE;
    VkSwapchainKHR swapChain = VK_NULL_HANDLE;
    VkFormat swapChainImageFormat = VK_FORMAT_UNDEFINED;
    VkExtent2D swapChainExtent{0U, 0U};
    float gpuTimestampPeriod = 0.0F;
    std::vector<VkImage> swapChainImages{};
};

/**
 * @brief Vulkan 核心初始化配置。
 */
struct OglxDeviceCreateInfo final {
    /// 桌面验证宿主：须为 GLFW 窗口指针（`GLFWwindow*`）；严格 Vulkan SC 后端由平台注入 surface/设备，不经此字段。
    void* nativeWindow = nullptr;
    bool enableValidationLayers = false;
    const std::vector<const char*>* validationLayers = nullptr;
    const std::vector<const char*>* deviceExtensions = nullptr;
};

/**
 * @brief Vulkan 核心设备管理器。
 *
 * 职责：实例、物理设备、逻辑设备、队列、交换链创建与销毁。
 */
class OglxDevice final {
public:
    /**
     * @brief 初始化 Vulkan 核心对象。
     * @param createInfo 输入配置。
     * @param handles 输出句柄集合。
     * @param fatalError 错误信息输出字符串。
     * @return true 初始化成功；false 失败且 fatalError 已填充。
     *
     * @pre createInfo.nativeWindow != nullptr。
     * @post 成功时 handles 持有有效 Vulkan 核心对象。
     */
    bool Initialize(const OglxDeviceCreateInfo& createInfo, OglxDeviceHandles& handles, std::string& fatalError) noexcept;

    /**
     * @brief 销毁 Vulkan 核心对象。
     * @param handles 句柄集合（就地销毁并复位）。
     * @param enableValidationLayers 是否启用校验层。
     *
     * @pre 可重复调用，允许部分句柄为空。
     * @post handles 所有可控句柄均被复位。
     */
    void Cleanup(OglxDeviceHandles& handles, bool enableValidationLayers) noexcept;
};

