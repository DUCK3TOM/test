#pragma once

#include "oglx/device/OglxMemoryPool.hpp"
#include "oglx/api/sgl_types.hpp"
#include <vulkan/vulkan.h>
#include <array>

// ============================================================
// OglxBufferManager
//
// 职责：管理所有预分配的 Vulkan 缓冲区（per-frame）：
//   - 顶点缓冲（host-visible coherent）
//   - 索引缓冲（host-visible coherent）
//   - SSBO ObjectData 缓冲（host-visible coherent）
//   - 原始线段输入缓冲（host-visible coherent，Compute Shader 读取）
//   - 线段 Compute 任务缓冲（host-visible coherent）
//
// DO-178C：初始化阶段一次性分配，渲染循环零动态分配。
// ============================================================
class OglxBufferManager final {
public:
    struct PerFrameBuffers final {
        VkBuffer   vertexBuffer      = VK_NULL_HANDLE;
        Allocation vertexAlloc{};
        VkBuffer   indexBuffer       = VK_NULL_HANDLE;
        Allocation indexAlloc{};
        VkBuffer   objectDataBuffer  = VK_NULL_HANDLE;
        Allocation objectDataAlloc{};
        VkBuffer   rawLineBuffer     = VK_NULL_HANDLE;
        Allocation rawLineAlloc{};
        VkBuffer   lineTaskBuffer    = VK_NULL_HANDLE;
        Allocation lineTaskAlloc{};
    };

    // ------ 初始化与清理 ------

    // 在初始化阶段调用，memPool 持有 host-visible coherent 内存池
    bool Init(VkDevice device,
              OglxMemoryPool& memPool,
              MemoryPool& hostPool,
              uint32_t framesInFlight) noexcept;

    void Cleanup(VkDevice device) noexcept;

    // ------ 帧数据上传 ------

    bool UploadFrameData(uint32_t frameIdx,
                          const OglxVertex*      vertices,   uint32_t vertexCount,
                          const uint32_t*        indices,    uint32_t indexCount,
                          const ObjectData*      objData,    uint32_t objDataCount,
                          const OglxVertex*      rawLines,   uint32_t rawLineCount,
                          const LineComputeTask* lineTasks,  uint32_t lineTaskCount) noexcept;

    // ------ 访问器 ------

    const PerFrameBuffers& GetFrame(uint32_t idx) const noexcept;
    PerFrameBuffers& GetFrame(uint32_t idx) noexcept;
    uint32_t GetFramesInFlight() const noexcept { return framesInFlight_; }

private:
    std::array<PerFrameBuffers, OGLX_MAX_FRAMES_IN_FLIGHT> frames_{};
    uint32_t framesInFlight_ = 0U;

    bool CreateBuf(VkDevice device,
                    OglxMemoryPool& pool,
                    MemoryPool& memPool,
                    VkDeviceSize size,
                    VkBufferUsageFlags usage,
                    VkBuffer* outBuf,
                    Allocation* outAlloc,
                    std::string& errOut) noexcept;
};
