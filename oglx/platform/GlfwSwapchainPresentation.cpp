#include "oglx/platform/GlfwSwapchainPresentation.hpp"
#include "oglx/vksc/OglxVkCheck.hpp"
#include <memory>

bool GlfwSwapchainPresentation::Initialize(oglx::platform::DesktopWindowHandle window, bool enableValidationLayers, std::string& outError) noexcept {
    outError.clear();
    OglxDeviceCreateInfo ci{};
    ci.nativeWindow = window;
    ci.enableValidationLayers = enableValidationLayers;

    // Keep defaults aligned with current main.cpp behavior.
    static const std::vector<const char*> kValidationLayers = { "VK_LAYER_KHRONOS_validation" };
    static const std::vector<const char*> kDeviceExtensions = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };
    ci.validationLayers = &kValidationLayers;
    ci.deviceExtensions = &kDeviceExtensions;

    if (!deviceManager_.Initialize(ci, handles_, outError)) {
        return false;
    }
    externalHandles_ = nullptr;
    return true;
}

void GlfwSwapchainPresentation::Cleanup(bool enableValidationLayers) noexcept {
    DestroyRenderTargets();
    if (externalHandles_ == nullptr) {
        deviceManager_.Cleanup(handles_, enableValidationLayers);
    }
}

VkResult GlfwSwapchainPresentation::AcquireNextImage(VkSemaphore imageAvailable, uint32_t& outImageIndex) noexcept {
    const OglxDeviceHandles& h = activeHandles();
    if (h.device == VK_NULL_HANDLE || h.swapChain == VK_NULL_HANDLE) {
        return VK_ERROR_INITIALIZATION_FAILED;
    }
    const VkResult r = vkAcquireNextImageKHR(h.device, h.swapChain, UINT64_MAX, imageAvailable, VK_NULL_HANDLE, &outImageIndex);
    return r;
}

VkResult GlfwSwapchainPresentation::Present(VkQueue presentQueue, uint32_t imageIndex, VkSemaphore renderFinished) noexcept {
    const OglxDeviceHandles& h = activeHandles();
    if (h.swapChain == VK_NULL_HANDLE) {
        return VK_ERROR_INITIALIZATION_FAILED;
    }
    VkPresentInfoKHR presentInfo{};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    presentInfo.waitSemaphoreCount = 1U;
    presentInfo.pWaitSemaphores = &renderFinished;
    presentInfo.swapchainCount = 1U;
    presentInfo.pSwapchains = &h.swapChain;
    presentInfo.pImageIndices = &imageIndex;
    presentInfo.pResults = nullptr;
    const VkResult r = vkQueuePresentKHR(presentQueue, &presentInfo);
    return r;
}

bool GlfwSwapchainPresentation::BuildRenderTargets(VkRenderPass renderPass,
                                                   const VkImageView* depthStencilViews,
                                                   uint32_t depthStencilViewCount,
                                                   std::string& outError) noexcept {
    outError.clear();
    DestroyRenderTargets();
    const OglxDeviceHandles& h = activeHandles();
    if (h.device == VK_NULL_HANDLE || renderPass == VK_NULL_HANDLE ||
        depthStencilViews == nullptr || depthStencilViewCount != GetImageCount()) {
        outError = "Invalid render target build parameters.";
        return false;
    }

    colorImageViews_.resize(GetImageCount(), VK_NULL_HANDLE);
    for (uint32_t i = 0U; i < GetImageCount(); ++i) {
        VkImageViewCreateInfo viewInfo{};
        viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        viewInfo.image = GetImage(i);
        viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format = GetColorFormat();
        viewInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
        viewInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
        viewInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
        viewInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
        viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        viewInfo.subresourceRange.baseMipLevel = 0U;
        viewInfo.subresourceRange.levelCount = 1U;
        viewInfo.subresourceRange.baseArrayLayer = 0U;
        viewInfo.subresourceRange.layerCount = 1U;
        if (!oglxVkIsSuccess(vkCreateImageView(h.device, &viewInfo, nullptr, &colorImageViews_[i]))) {
            outError = "Failed to create swapchain image view.";
            DestroyRenderTargets();
            return false;
        }
    }

    framebuffers_.resize(GetImageCount(), VK_NULL_HANDLE);
    for (uint32_t i = 0U; i < GetImageCount(); ++i) {
        const VkImageView attachments[] = { colorImageViews_[i], depthStencilViews[i] };
        VkFramebufferCreateInfo framebufferInfo{};
        framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        framebufferInfo.renderPass = renderPass;
        framebufferInfo.attachmentCount = 2U;
        framebufferInfo.pAttachments = attachments;
        framebufferInfo.width = GetExtent().width;
        framebufferInfo.height = GetExtent().height;
        framebufferInfo.layers = 1U;
        if (!oglxVkIsSuccess(vkCreateFramebuffer(h.device, &framebufferInfo, nullptr, &framebuffers_[i]))) {
            outError = "Failed to create swapchain framebuffer.";
            DestroyRenderTargets();
            return false;
        }
    }
    return true;
}

void GlfwSwapchainPresentation::DestroyRenderTargets() noexcept {
    const OglxDeviceHandles& h = activeHandles();
    if (h.device == VK_NULL_HANDLE) {
        framebuffers_.clear();
        colorImageViews_.clear();
        return;
    }
    for (VkFramebuffer fb : framebuffers_) {
        if (fb != VK_NULL_HANDLE) {
            vkDestroyFramebuffer(h.device, fb, nullptr);
        }
    }
    framebuffers_.clear();
    for (VkImageView iv : colorImageViews_) {
        if (iv != VK_NULL_HANDLE) {
            vkDestroyImageView(h.device, iv, nullptr);
        }
    }
    colorImageViews_.clear();
}

namespace oglx::platform {
std::unique_ptr<IPresentation> CreateDesktopPresentation() noexcept {
    return std::make_unique<GlfwSwapchainPresentation>();
}
}

