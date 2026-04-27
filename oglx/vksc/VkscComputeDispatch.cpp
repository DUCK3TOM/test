#include "oglx/vksc/VkscComputeDispatch.hpp"
#include "oglx/vksc/OglxVkCheck.hpp"

VkShaderModule VkscComputeDispatch::CreateShaderModule(VkDevice device,
                                                         const uint32_t* spv,
                                                         uint32_t sizeBytes) noexcept
{
    if (device == VK_NULL_HANDLE || spv == nullptr || sizeBytes == 0U) {
        return VK_NULL_HANDLE;
    }
    const VkShaderModuleCreateInfo info{
        VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        nullptr, 0U, sizeBytes, spv
    };
    VkShaderModule mod = VK_NULL_HANDLE;
    if (!oglxVkIsSuccess(vkCreateShaderModule(device, &info, nullptr, &mod))) {
        return VK_NULL_HANDLE;
    }
    return mod;
}

bool VkscComputeDispatch::Init(const ComputeInitParams& params) noexcept {
    if (params.device == VK_NULL_HANDLE ||
        params.compSpv == nullptr || params.compSpvSize == 0U ||
        params.descSetLayout == VK_NULL_HANDLE) { return false; }

    // 创建 Pipeline Layout
    VkPushConstantRange pushRange{};
    const VkPushConstantRange* pushPtr = nullptr;
    uint32_t pushCount = 0U;
    if (params.pushConstantSize > 0U) {
        pushRange.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
        pushRange.offset = 0U;
        pushRange.size = params.pushConstantSize;
        pushPtr = &pushRange;
        pushCount = 1U;
    }
    const VkPipelineLayoutCreateInfo layoutInfo{
        VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        nullptr, 0U,
        1U, &params.descSetLayout,
        pushCount, pushPtr
    };
    OGLX_VK_CHECK_BOOL(vkCreatePipelineLayout(params.device, &layoutInfo, nullptr, &layout_));
    pushConstantSize_ = params.pushConstantSize;

    // 创建 Compute Shader Module
    VkShaderModule compMod = CreateShaderModule(params.device,
                                                  params.compSpv,
                                                  params.compSpvSize);
    if (compMod == VK_NULL_HANDLE) { return false; }

    const VkPipelineShaderStageCreateInfo stage{
        VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        nullptr, 0U, VK_SHADER_STAGE_COMPUTE_BIT, compMod, "main", nullptr
    };

    const VkComputePipelineCreateInfo pipelineInfo{
        VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
        nullptr, 0U, stage, layout_, VK_NULL_HANDLE, -1
    };

    const VkResult rc = vkCreateComputePipelines(params.device, VK_NULL_HANDLE,
                                                   1U, &pipelineInfo,
                                                   nullptr, &pipeline_);
    vkDestroyShaderModule(params.device, compMod, nullptr);
    return rc == VK_SUCCESS;
}

void VkscComputeDispatch::Cleanup(VkDevice device) noexcept {
    if (device == VK_NULL_HANDLE) { return; }
    if (pipeline_ != VK_NULL_HANDLE) {
        vkDestroyPipeline(device, pipeline_, nullptr);
        pipeline_ = VK_NULL_HANDLE;
    }
    if (layout_ != VK_NULL_HANDLE) {
        vkDestroyPipelineLayout(device, layout_, nullptr);
        layout_ = VK_NULL_HANDLE;
    }
    pushConstantSize_ = 0U;
}

bool VkscComputeDispatch::Dispatch(VkCommandBuffer cmd,
                                    VkDescriptorSet computeDescSet,
                                    uint32_t dispatchGroupCount,
                                    uint32_t pushTaskCount) noexcept
{
    if (cmd == VK_NULL_HANDLE || pipeline_ == VK_NULL_HANDLE ||
        computeDescSet == VK_NULL_HANDLE || dispatchGroupCount == 0U) { return false; }

    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline_);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE,
                             layout_, 0U, 1U, &computeDescSet, 0U, nullptr);
    if (pushConstantSize_ >= sizeof(uint32_t)) {
        vkCmdPushConstants(cmd, layout_, VK_SHADER_STAGE_COMPUTE_BIT, 0U, sizeof(uint32_t), &pushTaskCount);
    }

    // workgroup = 1 task per group（与 lineshader.comp local_size_x 对齐）
    vkCmdDispatch(cmd, dispatchGroupCount, 1U, 1U);

    // Phase 2 / 2.2：显式依赖 — 等待 CS 的 SHADER_WRITE 完成后再放行 VERTEX_INPUT 的顶点/索引读取（跨平台闪烁）
    VkMemoryBarrier computeToVertexInput{};
    computeToVertexInput.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
    computeToVertexInput.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
    computeToVertexInput.dstAccessMask =
        VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT | VK_ACCESS_INDEX_READ_BIT;
    vkCmdPipelineBarrier(
        cmd,
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_PIPELINE_STAGE_VERTEX_INPUT_BIT,
        0U,
        1U, &computeToVertexInput,
        0U, nullptr,
        0U, nullptr);

    // 暂存区 vkCmdCopyBuffer 路径：同一缓冲上 CS 写 → Transfer 读/写（与上一屏障拆分，避免 stage/access 错配）
    VkMemoryBarrier computeToTransfer{};
    computeToTransfer.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
    computeToTransfer.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
    computeToTransfer.dstAccessMask =
        VK_ACCESS_TRANSFER_READ_BIT | VK_ACCESS_TRANSFER_WRITE_BIT;
    vkCmdPipelineBarrier(
        cmd,
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        0U,
        1U, &computeToTransfer,
        0U, nullptr,
        0U, nullptr);

    return true;
}
