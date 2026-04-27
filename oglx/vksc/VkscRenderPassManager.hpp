#pragma once

#include "oglx/api/sgl_types.hpp"
#include <vulkan/vulkan.h>
#include <array>

// ============================================================
// VkscRenderPassManager
//
// 职责：创建并缓存 Vulkan RenderPass 和 Framebuffer。
//   - 主渲染 RenderPass（颜色附件）
//   - Framebuffer 集合（每个交换链图像一个）
//
// DO-178C：AOT 创建，渲染循环仅查找。
// ============================================================

constexpr uint32_t OGLX_MAX_SWAPCHAIN_IMAGES = 8U;

class VkscRenderPassManager final {
public:
    // 创建 RenderPass（使用交换链颜色格式）
    bool CreateRenderPass(VkDevice device, VkFormat colorFormat) noexcept;

    // 创建 Framebuffer 集合（每个 swapchain image view 对应一个）
    bool CreateFramebuffers(VkDevice device,
                             const VkImageView* imageViews,
                             uint32_t imageCount,
                             uint32_t width, uint32_t height) noexcept;

    // 销毁 Framebuffer（交换链重建时需要先销毁）
    void DestroyFramebuffers(VkDevice device) noexcept;

    void Cleanup(VkDevice device) noexcept;

    // ------ 访问器 ------
    VkRenderPass  GetRenderPass()              const noexcept { return renderPass_; }
    VkFramebuffer GetFramebuffer(uint32_t idx) const noexcept;
    uint32_t      GetFramebufferCount()        const noexcept { return framebufferCount_; }

private:
    VkRenderPass  renderPass_      = VK_NULL_HANDLE;
    std::array<VkFramebuffer, OGLX_MAX_SWAPCHAIN_IMAGES> framebuffers_{};
    uint32_t      framebufferCount_ = 0U;
};
