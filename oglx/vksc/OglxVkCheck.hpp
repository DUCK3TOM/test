#pragma once

#include <vulkan/vulkan.h>
#include <string>

// 安全关键路径：对 VkResult 显式检查（与 .cursorrules 一致）
// 用于返回 bool 的初始化函数：失败时返回 false。
#define OGLX_VK_CHECK_BOOL(expr)                                                               \
    do {                                                                                        \
        const VkResult oglx_vk_r_##__LINE__ = (expr);                                           \
        if (oglx_vk_r_##__LINE__ != VK_SUCCESS) {                                               \
            return false;                                                                       \
        }                                                                                       \
    } while (false)

inline bool oglxVkIsSuccess(VkResult r) noexcept {
    return r == VK_SUCCESS;
}

inline bool oglxVkCheckWithMessage(VkResult r, const char* errMsg, std::string& outError) noexcept {
    if (!oglxVkIsSuccess(r)) {
        outError = (errMsg != nullptr) ? errMsg : "Vulkan call failed.";
        return false;
    }
    return true;
}
