#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include "oglx/api/sgl_errors.hpp"

// Fixed-size error queue with no dynamic allocation。
// 已登记错误 ID：guide.pdf 表 2.1 全部条目 + 正文补充（TRANSPARENCY8、ENDMASKDEFINITION 间隙）+ 实现扩展码 129–132。
class OglxErrorQueue final {
public:
    static constexpr std::size_t kRegisteredSglErrorIdCount = 89U;

    static constexpr std::array<SGLulong, kRegisteredSglErrorIdCount> kRegisteredSglErrorIds{{
        1U, 2U, 3U, 4U, 5U, 6U, 7U, 9U, 13U, 15U, 16U, 20U, 26U, 27U, 29U, 31U, 32U, 49U, 50U, 51U, 52U, 53U, 57U, 61U,
        65U, 66U, 67U, 68U, 69U, 70U, 71U, 72U, 73U, 74U, 75U, 76U, 77U, 78U, 79U, 80U, 84U, 85U, 86U, 87U, 88U, 89U,
        90U, 91U, 92U, 93U, 94U, 95U, 96U, 97U, 98U, 99U, 100U, 101U, 102U, 103U, 104U, 105U, 106U, 107U, 108U, 109U,
        110U, 111U, 112U, 113U, 114U, 115U, 116U, 117U, 118U, 119U, 120U, 121U, 122U, 123U, 124U, 125U, 126U, 127U, 128U,
        129U, 130U, 131U, 132U,
    }};

    static bool IsRecognizedSglApiErrorId(SGLulong id) noexcept {
        const auto& a = kRegisteredSglErrorIds;
        return std::binary_search(a.begin(), a.end(), id);
    }

    void Clear() noexcept {
        count_ = 0U;
    }

    void Push(SGLulong errorId, SGLulong argument) noexcept {
        if (count_ < SGL_ERROR_MAX) {
            entries_[count_].errorId = errorId;
            entries_[count_].argument = argument;
            ++count_;
        } else {
            overflowed_ = true;
        }
    }

    // Output layout: [ErrorId0, Arg0, ErrorId1, Arg1, ...]
    SGLbyte GetErrors(SGLulong* par_pul_error_buffer, SGLulong* par_pul_error_number) noexcept {
        if (par_pul_error_number == nullptr) {
            return SGL_ERROR_STACK_UNDERFLOW;
        }

        const SGLulong outCount = count_;
        *par_pul_error_number = outCount;

        if (par_pul_error_buffer != nullptr) {
            for (SGLulong i = 0U; i < outCount; ++i) {
                par_pul_error_buffer[2U * i] = entries_[i].errorId;
                par_pul_error_buffer[2U * i + 1U] = entries_[i].argument;
            }
        }

        if (overflowed_) {
            overflowed_ = false;
            return SGL_ERROR_STACK_OVERFLOW;
        }
        return static_cast<SGLbyte>(0);
    }

    SGLulong Count() const noexcept { return count_; }

private:
    struct Entry final {
        SGLulong errorId = 0U;
        SGLulong argument = 0U;
    };

    Entry entries_[SGL_ERROR_MAX]{};
    SGLulong count_ = 0U;
    bool overflowed_ = false;
};

static_assert(OglxErrorQueue::kRegisteredSglErrorIds.front() == 1U);
static_assert(OglxErrorQueue::kRegisteredSglErrorIds.back() == 132U);
static_assert([] {
    const auto& a = OglxErrorQueue::kRegisteredSglErrorIds;
    for (std::size_t i = 1U; i < a.size(); ++i) {
        if (a[i - 1U] >= a[i]) {
            return false;
        }
    }
    return true;
}(), "kRegisteredSglErrorIds must be strictly sorted");
