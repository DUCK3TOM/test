#include "oglx/vksc/OglxVulkanSubmitter.hpp"
#include "oglx/vksc/OglxVkCheck.hpp"

#include <cstring>

bool OglxVulkanSubmitter::BeginPrimaryCommandBuffer(VkCommandBuffer cmd,
                                                    VkCommandBufferUsageFlags flags) noexcept {
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = flags;
    beginInfo.pInheritanceInfo = nullptr;
    return oglxVkIsSuccess(vkBeginCommandBuffer(cmd, &beginInfo));
}

bool OglxVulkanSubmitter::EndCommandBuffer(VkCommandBuffer cmd) noexcept {
    return oglxVkIsSuccess(vkEndCommandBuffer(cmd));
}

bool OglxVulkanSubmitter::ResetCommandBuffer(VkCommandBuffer cmd,
                                             VkCommandBufferResetFlags flags) noexcept {
    return oglxVkIsSuccess(vkResetCommandBuffer(cmd, flags));
}

void OglxVulkanSubmitter::CmdBeginRenderPass(VkCommandBuffer cmd,
                                             const VkRenderPassBeginInfo& info,
                                             VkSubpassContents contents) noexcept {
    vkCmdBeginRenderPass(cmd, &info, contents);
}

void OglxVulkanSubmitter::CmdEndRenderPass(VkCommandBuffer cmd) noexcept {
    vkCmdEndRenderPass(cmd);
}

void OglxVulkanSubmitter::FillSwapchainRenderPassBeginInfo(VkRenderPassBeginInfo& out,
                                                           VkRenderPass renderPass,
                                                           VkFramebuffer framebuffer,
                                                           VkExtent2D renderExtent,
                                                           VkClearValue* clearValues,
                                                           uint32_t clearValueCount) noexcept {
    std::memset(&out, 0, sizeof(out));
    out.sType           = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    out.renderPass      = renderPass;
    out.framebuffer     = framebuffer;
    out.renderArea.offset = { 0, 0 };
    out.renderArea.extent = renderExtent;
    out.clearValueCount = clearValueCount;
    out.pClearValues    = clearValues;
}

bool OglxVulkanSubmitter::QueueSubmit(VkQueue queue,
                                      const VkSubmitInfo& submitInfo,
                                      VkFence fence) noexcept {
    return oglxVkIsSuccess(vkQueueSubmit(queue, 1, &submitInfo, fence));
}

bool OglxVulkanSubmitter::SubmitGraphicsSequential(VkQueue queue,
                                                   VkCommandBuffer cmd,
                                                   VkSemaphore waitSemaphore,
                                                   VkPipelineStageFlags waitDstStageMask,
                                                   VkSemaphore signalSemaphore,
                                                   VkFence signalFence) noexcept {
    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

    VkSemaphore waitSemaphores[]   = { waitSemaphore };
    VkPipelineStageFlags waitStages[] = { waitDstStageMask };
    submitInfo.waitSemaphoreCount  = 1U;
    submitInfo.pWaitSemaphores      = waitSemaphores;
    submitInfo.pWaitDstStageMask   = waitStages;

    submitInfo.commandBufferCount = 1U;
    submitInfo.pCommandBuffers    = &cmd;

    VkSemaphore signalSemaphores[] = { signalSemaphore };
    submitInfo.signalSemaphoreCount = 1U;
    submitInfo.pSignalSemaphores    = signalSemaphores;

    return QueueSubmit(queue, submitInfo, signalFence);
}

bool OglxVulkanSubmitter::SubmitOneShotNoSemaphores(VkQueue queue,
                                                    VkCommandBuffer cmd,
                                                    VkFence fence) noexcept {
    VkSubmitInfo submitInfo{};
    submitInfo.sType              = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.commandBufferCount = 1U;
    submitInfo.pCommandBuffers    = &cmd;
    return QueueSubmit(queue, submitInfo, fence);
}
