#pragma once

#include <cstddef>
#include <cstdio>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

// 容量达到上限的 90% 时输出提示性日志（stderr + Win32 OutputDebugString），不阻断调用链。
inline void OglxLogBudgetHighWater(const char* tag, std::size_t used, std::size_t cap) noexcept {
    char buf[224];
    (void)std::snprintf(buf, sizeof(buf),
                        "[OGLX][BUDGET] High water (>=90%%): %s used=%zu cap=%zu\n",
                        tag, used, cap);
#ifdef _WIN32
    ::OutputDebugStringA(buf);
#endif
    (void)std::fputs(buf, stderr);
}

// 当 used 处于 [90% cap, cap) 时触发一次告警；cap==0 时不动作。
inline void OglxBudgetMaybeWarn90(std::size_t used, std::size_t cap, bool& warnedOnceFlag,
                                  const char* tag) noexcept {
    if (cap == 0U) {
        return;
    }
    if (used * 10U >= cap * 9U && used < cap) {
        if (!warnedOnceFlag) {
            warnedOnceFlag = true;
            OglxLogBudgetHighWater(tag, used, cap);
        }
    }
}
