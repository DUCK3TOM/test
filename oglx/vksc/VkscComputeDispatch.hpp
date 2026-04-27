#pragma once

#include "oglx/api/sgl_types.hpp"
#include <vulkan/vulkan.h>

// ============================================================
// VkscComputeDispatch
//
// 职责：管理线段几何 Compute Shader 的调度。
//   - 创建并持有 Compute Pipeline 和 Pipeline Layout
//   - 管理 Compute 描述符集（输入：rawLines + lineTasks；输出：顶点 + 索引）
//   - 录制 vkCmdDispatch 命令
//
// 对应 main.cpp 中的 createComputePipeline 以及帧内 Compute Shader 调度逻辑。
// DO-178C：无动态分配，Compute Pipeline 在初始化阶段 AOT 创建。
// ============================================================

struct ComputeInitParams final {
    VkDevice              device         = VK_NULL_HANDLE;
    const uint32_t*       compSpv        = nullptr;
    uint32_t              compSpvSize    = 0U;
    VkDescriptorSetLayout descSetLayout  = VK_NULL_HANDLE;
    // 阶段2：由清单定义的 push constant 大小（0 表示不使用）
    uint32_t              pushConstantSize = 0U;
};

class VkscComputeDispatch final {
public:
    bool Init(const ComputeInitParams& params) noexcept;
    void Cleanup(VkDevice device) noexcept;

    // 录制 Compute Dispatch（在主命令缓冲中，RenderPass 外调用）
    // lineTaskCount: 线段任务数（每组 workgroup 处理一条线段）
    bool Dispatch(VkCommandBuffer cmd,
                   VkDescriptorSet computeDescSet,
                   uint32_t dispatchGroupCount,
                   uint32_t pushTaskCount) noexcept;

    VkPipeline       GetPipeline() const noexcept { return pipeline_; }
    VkPipelineLayout GetLayout()   const noexcept { return layout_; }

private:
    VkPipeline       pipeline_ = VK_NULL_HANDLE;
    VkPipelineLayout layout_   = VK_NULL_HANDLE;
    uint32_t         pushConstantSize_ = 0U;

    static VkShaderModule CreateShaderModule(VkDevice device,
                                              const uint32_t* spv,
                                              uint32_t sizeBytes) noexcept;
};
