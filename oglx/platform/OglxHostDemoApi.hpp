#pragma once

#include <memory>

#include "oglx/api/sgl_types.hpp"
#include "oglx/platform/DesktopWindowHandle.hpp"

class sglContext;
class IPresentation;

namespace oglx::host {

// 将桌面窗口与 presentation 实现绑定到上下文。
bool AttachDesktopPresentation(sglContext* ctx,
                               oglx::platform::DesktopWindowHandle window,
                               std::unique_ptr<IPresentation>&& presentation,
                               const sgl_desktop_host_procs* host_procs) noexcept;

// 查询上下文是否出现不可恢复的内部错误。
bool InternalFatalErrorOccurred(sglContext* ctx) noexcept;

// 查询宿主窗口是否请求关闭。
bool PlatformWindowShouldClose(sglContext* ctx) noexcept;

// 拉取并分发宿主平台事件。
void PlatformPollEvents(sglContext* ctx) noexcept;

// 获取宿主提供的高精度时间戳。
double PlatformGetTime(sglContext* ctx) noexcept;

} // namespace oglx::host

namespace oglx::demo {

// 记录当前帧 CPU 耗时指标。
void EndFrameCpuTiming(sglContext* ctx, double cpu_ms) noexcept;

// 推进演示性能统计窗口。
void TickPerformanceStats(sglContext* ctx, double elapsed_seconds) noexcept;

// 获取预算统计的峰值快照。
void GetBudgetPeak(sglContext* ctx, sgl_budget_peak* out_peak) noexcept;

// 获取上一帧 CPU/GPU 耗时结果。
void GetLastFrameTimingMs(sglContext* ctx, SGLdouble* out_cpu_ms, SGLdouble* out_gpu_ms) noexcept;

} // namespace oglx::demo
