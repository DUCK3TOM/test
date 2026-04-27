#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#define VK_USE_PLATFORM_WIN32_KHR
#include <vulkan/vulkan.h>

#include <cstdint>
#include <optional>
#include <string>

/**
 * @brief 一次子分配结果。
 */
struct Allocation final {
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkDeviceSize offset = 0U;
    VkDeviceSize size = 0U;
    void* mappedPtr = nullptr;
};

/**
 * @brief 线性静态内存池描述。
 */
struct MemoryPool final {
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkDeviceSize size = 0U;
    VkDeviceSize currentOffset = 0U;
    VkDeviceSize highWaterMark = 0U;
    void* mappedPtr = nullptr;
};

/**
 * @brief Vulkan 静态内存与缓冲管理器（雏形）。
 *
 * 设计目标：所有设备内存在初始化期预分配；渲染循环只做子分配结果使用，不做新分配。
 */
class OglxMemoryPool final {
public:
    /**
     * @brief 绑定设备上下文。
     * @param physicalDevice 物理设备句柄。
     * @param device 逻辑设备句柄。
     *
     * @pre physicalDevice/device 均有效。
     * @post 管理器可进行内存类型查询与分配。
     */
    void Initialize(VkPhysicalDevice physicalDevice, VkDevice device) noexcept;

    /**
     * @brief 分配并初始化一个内存池。
     * @param size 目标池大小。
     * @param memoryTypeIndex 内存类型索引。
     * @param pool 输出池。
     * @param error 错误信息输出。
     * @return true 成功；false 失败。
     */
    bool AllocatePool(VkDeviceSize size, uint32_t memoryTypeIndex, MemoryPool& pool, std::string& error) noexcept;

    /**
     * @brief 从线性池进行一次子分配（仅偏移推进，不释放）。
     * @param pool 目标内存池。
     * @param memReq Vulkan 内存需求。
     * @param outAllocation 输出分配结果。
     * @return true 成功；false 池容量不足。
     */
    bool AllocateFromPool(MemoryPool& pool, const VkMemoryRequirements& memReq, Allocation& outAllocation) noexcept;

    /**
     * @brief 创建缓冲并从指定池绑定内存。
     * @param size 缓冲大小。
     * @param usage 缓冲用途。
     * @param pool 内存池。
     * @param buffer 输出缓冲。
     * @param allocation 输出子分配结果。
     * @param error 错误信息输出。
     * @return true 成功；false 失败。
     */
    bool CreateBufferFromPool(
        VkDeviceSize size,
        VkBufferUsageFlags usage,
        MemoryPool& pool,
        VkBuffer& buffer,
        Allocation& allocation,
        std::string& error) noexcept;

    /**
     * @brief 查找满足条件的内存类型。
     * @param typeFilter Vulkan 提供的 bit mask。
     * @param properties 目标属性位。
     * @return 可用索引；未找到返回 std::nullopt。
     */
    std::optional<uint32_t> FindMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties) const noexcept;

private:
    VkPhysicalDevice physicalDevice_ = VK_NULL_HANDLE;
    VkDevice device_ = VK_NULL_HANDLE;
};

