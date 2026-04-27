#pragma once

#include <vulkan/vulkan.h>
#include <cstdint>

// ============================================================
// OglxVulkanSubmitter
//
// 职责：封装每帧与一次性提交路径上的 Vulkan 录制与提交原语：
//   - Primary Command Buffer：Begin / End / Reset
//   - RenderPass：Begin / End
//   - Queue：Submit（含单 wait/signal 的便捷封装）
//
// 业务级绘制与屏障仍由调用方录制；本类不包含业务逻辑。
// ============================================================
class OglxVulkanSubmitter final {
public:
    static bool BeginPrimaryCommandBuffer(VkCommandBuffer cmd,
                                          VkCommandBufferUsageFlags flags = 0) noexcept;

    static bool EndCommandBuffer(VkCommandBuffer cmd) noexcept;

    static bool ResetCommandBuffer(VkCommandBuffer cmd,
                                   VkCommandBufferResetFlags flags = 0) noexcept;

    static void CmdBeginRenderPass(VkCommandBuffer cmd,
                                   const VkRenderPassBeginInfo& info,
                                   VkSubpassContents contents) noexcept;

    static void CmdEndRenderPass(VkCommandBuffer cmd) noexcept;

    /// 常规 swapchain 帧缓冲：单渲染区 + 若干 clear（通常颜色+深度模板共 2 个）
    static void FillSwapchainRenderPassBeginInfo(VkRenderPassBeginInfo& out,
                                                 VkRenderPass renderPass,
                                                 VkFramebuffer framebuffer,
                                                 VkExtent2D renderExtent,
                                                 VkClearValue* clearValues,
                                                 uint32_t clearValueCount) noexcept;

    static bool QueueSubmit(VkQueue queue,
                            const VkSubmitInfo& submitInfo,
                            VkFence fence) noexcept;

    /// 单 command buffer、单 wait semaphore、单 signal semaphore、单 fence（主渲染提交路径）
    static bool SubmitGraphicsSequential(VkQueue queue,
                                         VkCommandBuffer cmd,
                                         VkSemaphore waitSemaphore,
                                         VkPipelineStageFlags waitDstStageMask,
                                         VkSemaphore signalSemaphore,
                                         VkFence signalFence) noexcept;

    /// 无 wait/signal 的一次性提交（如 executeSetupCommands 使用的 fence 等待路径）
    static bool SubmitOneShotNoSemaphores(VkQueue queue,
                                          VkCommandBuffer cmd,
                                          VkFence fence) noexcept;
};
