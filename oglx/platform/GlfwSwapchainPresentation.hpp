#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif

#define VK_USE_PLATFORM_WIN32_KHR

#include <string>
#include <vector>

#include "oglx/device/OglxDevice.hpp"
#include "oglx/platform/IPresentation.hpp"

// GLFW + VK_KHR_swapchain presentation implementation for desktop.
class GlfwSwapchainPresentation final : public IPresentation {
public:
    bool Initialize(oglx::platform::DesktopWindowHandle window, bool enableValidationLayers, std::string& outError) noexcept override;
    void Cleanup(bool enableValidationLayers) noexcept override;
    // 将展示层绑定到外部设备句柄（由调用方持有生命周期）。
    void BindExistingHandles(const OglxDeviceHandles* handles) noexcept { externalHandles_ = handles; }

    VkInstance GetInstance() const noexcept override { return activeHandles().instance; }
    VkPhysicalDevice GetPhysicalDevice() const noexcept override { return activeHandles().physicalDevice; }
    VkDevice GetDevice() const noexcept override { return activeHandles().device; }
    VkQueue GetGraphicsQueue() const noexcept override { return activeHandles().graphicsQueue; }
    VkQueue GetPresentQueue() const noexcept override { return activeHandles().presentQueue; }
    VkSurfaceKHR GetSurface() const noexcept override { return activeHandles().surface; }
    float GetGpuTimestampPeriod() const noexcept override { return activeHandles().gpuTimestampPeriod; }

    VkFormat GetColorFormat() const noexcept override { return activeHandles().swapChainImageFormat; }
    VkExtent2D GetExtent() const noexcept override { return activeHandles().swapChainExtent; }
    uint32_t GetImageCount() const noexcept override { return static_cast<uint32_t>(activeHandles().swapChainImages.size()); }
    VkImage GetImage(uint32_t index) const noexcept override { return activeHandles().swapChainImages[index]; }
    VkFramebuffer GetFramebuffer(uint32_t index) const noexcept override {
        return (index < framebuffers_.size()) ? framebuffers_[index] : VK_NULL_HANDLE;
    }

    bool BuildRenderTargets(VkRenderPass renderPass,
                            const VkImageView* depthStencilViews,
                            uint32_t depthStencilViewCount,
                            std::string& outError) noexcept override;
    void DestroyRenderTargets() noexcept override;

    VkResult AcquireNextImage(VkSemaphore imageAvailable, uint32_t& outImageIndex) noexcept override;
    VkResult Present(VkQueue presentQueue, uint32_t imageIndex, VkSemaphore renderFinished) noexcept override;

private:
    const OglxDeviceHandles& activeHandles() const noexcept { return (externalHandles_ != nullptr) ? *externalHandles_ : handles_; }

    OglxDevice deviceManager_{};
    OglxDeviceHandles handles_{};
    const OglxDeviceHandles* externalHandles_ = nullptr;
    std::vector<VkImageView> colorImageViews_{};
    std::vector<VkFramebuffer> framebuffers_{};
};
