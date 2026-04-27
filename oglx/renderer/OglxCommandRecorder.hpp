#pragma once

#include "oglx/api/sgl_types.hpp"
#include <vulkan/vulkan.h>
#include <array>

// ============================================================
// OglxCommandRecorder
//
// 职责：封装每帧命令缓冲录制逻辑。
//   - 管理命令池和命令缓冲（每帧一个主命令缓冲）
//   - 封装 RenderPass begin/end
//   - 封装 Draw call 提交（按 RenderObject 列表录制）
//   - 封装同步原语（信号量、Fence）
//
// 对应 main.cpp 中的 createCommandPool、createCommandBuffers、
//   createSyncObjects 以及帧内录制逻辑。
// DO-178C：无动态分配，预分配固定数量命令缓冲。
// ============================================================

struct DrawFrameParams final {
    VkRenderPass              renderPass     = VK_NULL_HANDLE;
    VkFramebuffer             framebuffer    = VK_NULL_HANDLE;
    VkExtent2D                extent{};
    VkPipelineLayout          pipelineLayout = VK_NULL_HANDLE;
    VkDescriptorSet           descriptorSet  = VK_NULL_HANDLE;
    VkBuffer                  vertexBuffer   = VK_NULL_HANDLE;
    VkBuffer                  indexBuffer    = VK_NULL_HANDLE;
    const RenderObject*       renderObjects  = nullptr;
    uint32_t                  renderObjectCount = 0U;
    // 每个管线对应的 VkPipeline（按 MaterialType 索引）
    const VkPipeline*         pipelines      = nullptr;
    uint32_t                  pipelineCount  = 0U;
    VkViewport                viewport{};
    VkRect2D                  scissor{};
};

class OglxCommandRecorder final {
public:
    // ------ 初始化与清理 ------

    bool Init(VkDevice device, uint32_t queueFamilyIndex,
              uint32_t framesInFlight) noexcept;

    void Cleanup(VkDevice device) noexcept;

    // ------ 帧录制 ------

    // 开始录制当前帧
    bool BeginFrame(VkDevice device, uint32_t frameIdx) noexcept;

    // 录制所有 draw call
    bool RecordDraw(uint32_t frameIdx, const DrawFrameParams& params) noexcept;

    // 结束录制
    bool EndFrame(uint32_t frameIdx) noexcept;

    // ------ 同步原语 ------

    bool Init_SyncObjects(VkDevice device, uint32_t framesInFlight) noexcept;

    VkSemaphore GetImageAvailableSemaphore(uint32_t frameIdx) const noexcept;
    VkSemaphore GetRenderFinishedSemaphore(uint32_t frameIdx) const noexcept;
    VkFence     GetInFlightFence(uint32_t frameIdx) const noexcept;
    VkCommandBuffer GetCommandBuffer(uint32_t frameIdx) const noexcept;

    uint32_t GetFramesInFlight() const noexcept { return framesInFlight_; }

private:
    VkCommandPool pool_ = VK_NULL_HANDLE;

    std::array<VkCommandBuffer, OGLX_MAX_FRAMES_IN_FLIGHT> cmdBufs_{};
    std::array<VkSemaphore,    OGLX_MAX_FRAMES_IN_FLIGHT> imageAvailableSems_{};
    std::array<VkSemaphore,    OGLX_MAX_FRAMES_IN_FLIGHT> renderFinishedSems_{};
    std::array<VkFence,        OGLX_MAX_FRAMES_IN_FLIGHT> inFlightFences_{};

    uint32_t framesInFlight_ = 0U;
};
