#include "oglx/renderer/OglxDescriptorManager.hpp"
#include <array>
#include "oglx/vksc/OglxVkCheck.hpp"

bool OglxDescriptorManager::Init(VkDevice device,
                                   VkDescriptorSetLayout graphicsLayout,
                                   uint32_t framesInFlight) noexcept
{
    if (device == VK_NULL_HANDLE || graphicsLayout == VK_NULL_HANDLE ||
        framesInFlight == 0U || framesInFlight > OGLX_MAX_FRAMES_IN_FLIGHT) {
        return false;
    }
    framesInFlight_ = framesInFlight;

    // 描述符池：每帧一个 SSBO 描述符
    const VkDescriptorPoolSize poolSize{
        VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
        framesInFlight_
    };
    const VkDescriptorPoolCreateInfo poolInfo{
        VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        nullptr,
        0U,
        framesInFlight_,
        1U,
        &poolSize
    };
    OGLX_VK_CHECK_BOOL(vkCreateDescriptorPool(device, &poolInfo, nullptr, &pool_));

    // 为每一帧分配描述符集
    std::array<VkDescriptorSetLayout, OGLX_MAX_FRAMES_IN_FLIGHT> layouts{};
    for (uint32_t i = 0U; i < framesInFlight_; ++i) {
        layouts[i] = graphicsLayout;
    }
    const VkDescriptorSetAllocateInfo allocInfo{
        VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        nullptr,
        pool_,
        framesInFlight_,
        layouts.data()
    };
    OGLX_VK_CHECK_BOOL(vkAllocateDescriptorSets(device, &allocInfo, sets_.data()));
    return true;
}

void OglxDescriptorManager::Cleanup(VkDevice device) noexcept {
    if (device == VK_NULL_HANDLE) { return; }
    if (pool_ != VK_NULL_HANDLE) {
        vkDestroyDescriptorPool(device, pool_, nullptr);
        pool_ = VK_NULL_HANDLE;
    }
}

bool OglxDescriptorManager::UpdateObjectDataDescriptor(VkDevice device,
                                                         uint32_t frameIdx,
                                                         VkBuffer objectDataBuffer,
                                                         VkDeviceSize bufferSize) noexcept
{
    if (device == VK_NULL_HANDLE || frameIdx >= framesInFlight_) { return false; }
    if (objectDataBuffer == VK_NULL_HANDLE || bufferSize == 0U)  { return false; }

    const VkDescriptorBufferInfo bufferInfo{
        objectDataBuffer,
        0U,
        bufferSize
    };
    const VkWriteDescriptorSet write{
        VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        nullptr,
        sets_[frameIdx],
        0U, // binding = 0 (ObjectData SSBO)
        0U,
        1U,
        VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
        nullptr,
        &bufferInfo,
        nullptr
    };
    vkUpdateDescriptorSets(device, 1U, &write, 0U, nullptr);
    return true;
}

VkDescriptorSet OglxDescriptorManager::GetDescriptorSet(uint32_t frameIdx) const noexcept {
    if (frameIdx >= framesInFlight_) { return VK_NULL_HANDLE; }
    return sets_[frameIdx];
}
