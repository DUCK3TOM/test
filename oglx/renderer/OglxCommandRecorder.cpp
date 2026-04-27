#include "oglx/renderer/OglxCommandRecorder.hpp"
#include "oglx/vksc/OglxVkCheck.hpp"

bool OglxCommandRecorder::Init(VkDevice device,
                                 uint32_t queueFamilyIndex,
                                 uint32_t framesInFlight) noexcept
{
    if (device == VK_NULL_HANDLE ||
        framesInFlight == 0U ||
        framesInFlight > OGLX_MAX_FRAMES_IN_FLIGHT) { return false; }
    framesInFlight_ = framesInFlight;

    // 创建命令池
    const VkCommandPoolCreateInfo poolInfo{
        VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        nullptr,
        VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
        queueFamilyIndex
    };
    OGLX_VK_CHECK_BOOL(vkCreateCommandPool(device, &poolInfo, nullptr, &pool_));

    // 分配命令缓冲
    const VkCommandBufferAllocateInfo allocInfo{
        VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        nullptr,
        pool_,
        VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        framesInFlight_
    };
    OGLX_VK_CHECK_BOOL(vkAllocateCommandBuffers(device, &allocInfo, cmdBufs_.data()));

    return Init_SyncObjects(device, framesInFlight);
}

bool OglxCommandRecorder::Init_SyncObjects(VkDevice device,
                                             uint32_t framesInFlight) noexcept
{
    const VkSemaphoreCreateInfo semInfo{
        VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO, nullptr, 0U
    };
    const VkFenceCreateInfo fenceInfo{
        VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, nullptr,
        VK_FENCE_CREATE_SIGNALED_BIT
    };

    for (uint32_t i = 0U; i < framesInFlight; ++i) {
        OGLX_VK_CHECK_BOOL(vkCreateSemaphore(device, &semInfo, nullptr, &imageAvailableSems_[i]));
        OGLX_VK_CHECK_BOOL(vkCreateSemaphore(device, &semInfo, nullptr, &renderFinishedSems_[i]));
        OGLX_VK_CHECK_BOOL(vkCreateFence(device, &fenceInfo, nullptr, &inFlightFences_[i]));
    }
    return true;
}

void OglxCommandRecorder::Cleanup(VkDevice device) noexcept {
    if (device == VK_NULL_HANDLE) { return; }
    for (uint32_t i = 0U; i < framesInFlight_; ++i) {
        if (imageAvailableSems_[i] != VK_NULL_HANDLE) {
            vkDestroySemaphore(device, imageAvailableSems_[i], nullptr);
            imageAvailableSems_[i] = VK_NULL_HANDLE;
        }
        if (renderFinishedSems_[i] != VK_NULL_HANDLE) {
            vkDestroySemaphore(device, renderFinishedSems_[i], nullptr);
            renderFinishedSems_[i] = VK_NULL_HANDLE;
        }
        if (inFlightFences_[i] != VK_NULL_HANDLE) {
            vkDestroyFence(device, inFlightFences_[i], nullptr);
            inFlightFences_[i] = VK_NULL_HANDLE;
        }
    }
    if (pool_ != VK_NULL_HANDLE) {
        vkDestroyCommandPool(device, pool_, nullptr);
        pool_ = VK_NULL_HANDLE;
    }
}

bool OglxCommandRecorder::BeginFrame(VkDevice device, uint32_t frameIdx) noexcept {
    if (frameIdx >= framesInFlight_) { return false; }
    OGLX_VK_CHECK_BOOL(vkResetCommandBuffer(cmdBufs_[frameIdx], 0U));

    const VkCommandBufferBeginInfo beginInfo{
        VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, nullptr,
        VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT, nullptr
    };
    OGLX_VK_CHECK_BOOL(vkBeginCommandBuffer(cmdBufs_[frameIdx], &beginInfo));
    return true;
}

bool OglxCommandRecorder::RecordDraw(uint32_t frameIdx,
                                      const DrawFrameParams& p) noexcept
{
    if (frameIdx >= framesInFlight_) { return false; }
    VkCommandBuffer cmd = cmdBufs_[frameIdx];

    // 清屏颜色（航空显示系统通常为纯黑背景）
    const VkClearValue clearValue{ {{ 0.0f, 0.0f, 0.0f, 1.0f }} };
    const VkRenderPassBeginInfo rpBegin{
        VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, nullptr,
        p.renderPass, p.framebuffer,
        {{ 0, 0 }, p.extent},
        1U, &clearValue
    };
    vkCmdBeginRenderPass(cmd, &rpBegin, VK_SUBPASS_CONTENTS_INLINE);

    vkCmdSetViewport(cmd, 0U, 1U, &p.viewport);
    vkCmdSetScissor(cmd, 0U, 1U, &p.scissor);

    // 绑定顶点/索引缓冲
    const VkDeviceSize offset = 0U;
    vkCmdBindVertexBuffers(cmd, 0U, 1U, &p.vertexBuffer, &offset);
    vkCmdBindIndexBuffer(cmd, p.indexBuffer, 0U, VK_INDEX_TYPE_UINT32);

    // 绑定描述符集（Binding 0 = ObjectData SSBO）
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                             p.pipelineLayout, 0U, 1U, &p.descriptorSet,
                             0U, nullptr);

    // 遍历 RenderObject 列表，按材质类型选择管线
    VkPipeline lastPipeline = VK_NULL_HANDLE;
    for (uint32_t i = 0U; i < p.renderObjectCount; ++i) {
        const RenderObject& ro = p.renderObjects[i];
        const uint32_t pipelineIdx = static_cast<uint32_t>(ro.material);
        if (pipelineIdx >= p.pipelineCount || p.pipelines[pipelineIdx] == VK_NULL_HANDLE) {
            continue;
        }
        const VkPipeline pipeline = p.pipelines[pipelineIdx];
        if (pipeline != lastPipeline) {
            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
            lastPipeline = pipeline;
        }
        vkCmdDrawIndexed(cmd,
                          ro.indexCount, 1U,
                          ro.firstIndex,
                          ro.vertexOffset,
                          0U);
    }

    vkCmdEndRenderPass(cmd);
    return true;
}

bool OglxCommandRecorder::EndFrame(uint32_t frameIdx) noexcept {
    if (frameIdx >= framesInFlight_) { return false; }
    const VkResult rc = vkEndCommandBuffer(cmdBufs_[frameIdx]);
    return rc == VK_SUCCESS;
}

VkSemaphore OglxCommandRecorder::GetImageAvailableSemaphore(uint32_t frameIdx) const noexcept {
    if (frameIdx >= framesInFlight_) { return VK_NULL_HANDLE; }
    return imageAvailableSems_[frameIdx];
}

VkSemaphore OglxCommandRecorder::GetRenderFinishedSemaphore(uint32_t frameIdx) const noexcept {
    if (frameIdx >= framesInFlight_) { return VK_NULL_HANDLE; }
    return renderFinishedSems_[frameIdx];
}

VkFence OglxCommandRecorder::GetInFlightFence(uint32_t frameIdx) const noexcept {
    if (frameIdx >= framesInFlight_) { return VK_NULL_HANDLE; }
    return inFlightFences_[frameIdx];
}

VkCommandBuffer OglxCommandRecorder::GetCommandBuffer(uint32_t frameIdx) const noexcept {
    if (frameIdx >= framesInFlight_) { return VK_NULL_HANDLE; }
    return cmdBufs_[frameIdx];
}
