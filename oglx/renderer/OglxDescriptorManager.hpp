#pragma once

#include "oglx/api/sgl_types.hpp"
#include <vulkan/vulkan.h>
#include <array>

// ============================================================
// OglxDescriptorManager
//
// 职责：管理 Vulkan 描述符池和描述符集。
//   - Set 0：ObjectData SSBO（binding=0）
//   - Set 1（可选）：纹理采样器（binding=0）
//
// 对应 main.cpp 中的 descriptorPool、descriptorSets 创建逻辑。
// DO-178C：描述符池大小在初始化阶段固定，渲染循环不分配新描述符。
// ============================================================
class OglxDescriptorManager final {
public:
    // ------ 初始化与清理 ------

    bool Init(VkDevice device,
              VkDescriptorSetLayout graphicsLayout,
              uint32_t framesInFlight) noexcept;

    void Cleanup(VkDevice device) noexcept;

    // ------ 更新描述符集 ------

    // 将 ObjectData SSBO 绑定到对应帧的描述符集
    bool UpdateObjectDataDescriptor(VkDevice device,
                                     uint32_t frameIdx,
                                     VkBuffer objectDataBuffer,
                                     VkDeviceSize bufferSize) noexcept;

    // ------ 访问器 ------

    VkDescriptorSet GetDescriptorSet(uint32_t frameIdx) const noexcept;
    uint32_t        GetFramesInFlight() const noexcept { return framesInFlight_; }

private:
    VkDescriptorPool pool_ = VK_NULL_HANDLE;
    std::array<VkDescriptorSet, OGLX_MAX_FRAMES_IN_FLIGHT> sets_{};
    uint32_t framesInFlight_ = 0U;
};
