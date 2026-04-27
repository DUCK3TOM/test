#include "oglx/device/OglxMemoryPool.hpp"
#include "oglx/vksc/OglxVkCheck.hpp"

namespace {

bool CheckVkMemResult(VkResult result, const char* errMsg, std::string& error) noexcept {
    if (!oglxVkIsSuccess(result)) {
        error = errMsg;
        return false;
    }
    return true;
}

} // namespace

void OglxMemoryPool::Initialize(VkPhysicalDevice physicalDevice, VkDevice device) noexcept {
    physicalDevice_ = physicalDevice;
    device_ = device;
}

bool OglxMemoryPool::AllocatePool(VkDeviceSize size, uint32_t memoryTypeIndex, MemoryPool& pool, std::string& error) noexcept {
    error.clear();
    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = size;
    allocInfo.memoryTypeIndex = memoryTypeIndex;

    if (!CheckVkMemResult(vkAllocateMemory(device_, &allocInfo, nullptr, &pool.memory),
        "Failed to allocate memory pool.", error)) {
        return false;
    }
    pool.size = size;
    pool.currentOffset = 0U;
    pool.highWaterMark = 0U;
    pool.mappedPtr = nullptr;
    return true;
}

bool OglxMemoryPool::AllocateFromPool(MemoryPool& pool, const VkMemoryRequirements& memReq, Allocation& outAllocation) noexcept {
    if (pool.memory == VK_NULL_HANDLE || memReq.size == 0U) {
        return false;
    }
    const VkDeviceSize alignment = (memReq.alignment == 0U) ? 1U : memReq.alignment;
    const VkDeviceSize alignedOffset = (pool.currentOffset + alignment - 1U) & ~(alignment - 1U);
    if (alignedOffset > pool.size) {
        return false;
    }
    const VkDeviceSize remaining = pool.size - alignedOffset;
    if (memReq.size > remaining) {
        return false;
    }
    outAllocation.memory = pool.memory;
    outAllocation.offset = alignedOffset;
    outAllocation.size = memReq.size;
    if (pool.mappedPtr != nullptr) {
        outAllocation.mappedPtr = static_cast<char*>(pool.mappedPtr) + alignedOffset;
    } else {
        outAllocation.mappedPtr = nullptr;
    }
    pool.currentOffset = alignedOffset + memReq.size;
    if (pool.currentOffset > pool.highWaterMark) {
        pool.highWaterMark = pool.currentOffset;
    }
    return true;
}

bool OglxMemoryPool::CreateBufferFromPool(
    VkDeviceSize size,
    VkBufferUsageFlags usage,
    MemoryPool& pool,
    VkBuffer& buffer,
    Allocation& allocation,
    std::string& error) noexcept {
    error.clear();
    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = size;
    bufferInfo.usage = usage;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (!CheckVkMemResult(vkCreateBuffer(device_, &bufferInfo, nullptr, &buffer),
        "Failed to create buffer.", error)) {
        return false;
    }

    VkMemoryRequirements memRequirements{};
    vkGetBufferMemoryRequirements(device_, buffer, &memRequirements);
    if (!AllocateFromPool(pool, memRequirements, allocation)) {
        vkDestroyBuffer(device_, buffer, nullptr);
        error = "Buffer allocation failed from pool.";
        return false;
    }

    if (!CheckVkMemResult(vkBindBufferMemory(device_, buffer, allocation.memory, allocation.offset),
        "Failed to bind buffer memory.", error)) {
        return false;
    }
    return true;
}

std::optional<uint32_t> OglxMemoryPool::FindMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties) const noexcept {
    VkPhysicalDeviceMemoryProperties memProperties{};
    vkGetPhysicalDeviceMemoryProperties(physicalDevice_, &memProperties);
    for (uint32_t i = 0U; i < memProperties.memoryTypeCount; ++i) {
        if ((typeFilter & (1U << i)) != 0U &&
            (memProperties.memoryTypes[i].propertyFlags & properties) == properties) {
            return i;
        }
    }
    return std::nullopt;
}

