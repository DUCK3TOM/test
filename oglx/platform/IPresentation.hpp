#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vulkan/vulkan.h>

#include "oglx/platform/DesktopWindowHandle.hpp"

// Presentation abstraction for platform-specific display path.
class IPresentation {
public:
    virtual ~IPresentation() = default;

    virtual bool Initialize(oglx::platform::DesktopWindowHandle window,
                            bool enableValidationLayers,
                            std::string& outError) noexcept = 0;
    virtual void Cleanup(bool enableValidationLayers) noexcept = 0;

    virtual VkInstance GetInstance() const noexcept = 0;
    virtual VkPhysicalDevice GetPhysicalDevice() const noexcept = 0;
    virtual VkDevice GetDevice() const noexcept = 0;
    virtual VkQueue GetGraphicsQueue() const noexcept = 0;
    virtual VkQueue GetPresentQueue() const noexcept = 0;
    virtual VkSurfaceKHR GetSurface() const noexcept = 0;
    virtual float GetGpuTimestampPeriod() const noexcept = 0;

    // 初始化后只读查询
    virtual VkFormat GetColorFormat() const noexcept = 0;
    virtual VkExtent2D GetExtent() const noexcept = 0;
    virtual uint32_t GetImageCount() const noexcept = 0;
    virtual VkImage GetImage(uint32_t index) const noexcept = 0;
    virtual VkFramebuffer GetFramebuffer(uint32_t index) const noexcept = 0;

    virtual bool BuildRenderTargets(VkRenderPass renderPass,
                                    const VkImageView* depthStencilViews,
                                    uint32_t depthStencilViewCount,
                                    std::string& outError) noexcept = 0;
    virtual void DestroyRenderTargets() noexcept = 0;

    // 每帧 acquire / present
    virtual VkResult AcquireNextImage(VkSemaphore imageAvailable, uint32_t& outImageIndex) noexcept = 0;
    virtual VkResult Present(VkQueue presentQueue, uint32_t imageIndex, VkSemaphore renderFinished) noexcept = 0;
};

namespace oglx::platform {
/// 创建桌面验证用 presentation 实例（实现位于 oglx_demo_host，入口仅依赖本头即可持有 `IPresentation`）。
std::unique_ptr<IPresentation> CreateDesktopPresentation() noexcept;
} // namespace oglx::platform
