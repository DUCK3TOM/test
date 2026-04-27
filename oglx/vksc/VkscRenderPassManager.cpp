#include "oglx/vksc/VkscRenderPassManager.hpp"
#include "oglx/vksc/OglxVkCheck.hpp"

bool VkscRenderPassManager::CreateRenderPass(VkDevice device,
                                               VkFormat colorFormat) noexcept
{
    if (device == VK_NULL_HANDLE) { return false; }

    const VkAttachmentDescription colorAttach{
        0U,
        colorFormat,
        VK_SAMPLE_COUNT_1_BIT,
        VK_ATTACHMENT_LOAD_OP_CLEAR,
        VK_ATTACHMENT_STORE_OP_STORE,
        VK_ATTACHMENT_LOAD_OP_DONT_CARE,
        VK_ATTACHMENT_STORE_OP_DONT_CARE,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_PRESENT_SRC_KHR
    };

    const VkAttachmentReference colorRef{ 0U, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };

    const VkSubpassDescription subpass{
        0U,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        0U, nullptr,
        1U, &colorRef,
        nullptr, nullptr,
        0U, nullptr
    };

    const VkSubpassDependency dependency{
        VK_SUBPASS_EXTERNAL, 0U,
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        0U,
        VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
        0U
    };

    const VkRenderPassCreateInfo rpInfo{
        VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, nullptr, 0U,
        1U, &colorAttach,
        1U, &subpass,
        1U, &dependency
    };

    OGLX_VK_CHECK_BOOL(vkCreateRenderPass(device, &rpInfo, nullptr, &renderPass_));
    return true;
}

bool VkscRenderPassManager::CreateFramebuffers(VkDevice device,
                                                 const VkImageView* imageViews,
                                                 uint32_t imageCount,
                                                 uint32_t width, uint32_t height) noexcept
{
    if (device == VK_NULL_HANDLE || imageViews == nullptr ||
        imageCount == 0U || imageCount > OGLX_MAX_SWAPCHAIN_IMAGES) { return false; }
    if (renderPass_ == VK_NULL_HANDLE) { return false; }

    framebufferCount_ = imageCount;
    for (uint32_t i = 0U; i < imageCount; ++i) {
        const VkFramebufferCreateInfo fbInfo{
            VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, nullptr, 0U,
            renderPass_, 1U, &imageViews[i],
            width, height, 1U
        };
        OGLX_VK_CHECK_BOOL(vkCreateFramebuffer(device, &fbInfo, nullptr, &framebuffers_[i]));
    }
    return true;
}

void VkscRenderPassManager::DestroyFramebuffers(VkDevice device) noexcept {
    if (device == VK_NULL_HANDLE) { return; }
    for (uint32_t i = 0U; i < framebufferCount_; ++i) {
        if (framebuffers_[i] != VK_NULL_HANDLE) {
            vkDestroyFramebuffer(device, framebuffers_[i], nullptr);
            framebuffers_[i] = VK_NULL_HANDLE;
        }
    }
    framebufferCount_ = 0U;
}

void VkscRenderPassManager::Cleanup(VkDevice device) noexcept {
    DestroyFramebuffers(device);
    if (device != VK_NULL_HANDLE && renderPass_ != VK_NULL_HANDLE) {
        vkDestroyRenderPass(device, renderPass_, nullptr);
        renderPass_ = VK_NULL_HANDLE;
    }
}

VkFramebuffer VkscRenderPassManager::GetFramebuffer(uint32_t idx) const noexcept {
    if (idx >= framebufferCount_) { return VK_NULL_HANDLE; }
    return framebuffers_[idx];
}
