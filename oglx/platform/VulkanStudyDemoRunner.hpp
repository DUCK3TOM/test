#pragma once

#include "oglx/platform/DesktopWindowHandle.hpp"

namespace oglx::platform {

// 定义桌面演示所需的输入轮询与逐帧绘制回调。
struct VulkanStudyDemoCallbacks {
	void (*on_poll_host_input)(DesktopWindowHandle window);
	void (*on_frame)(float wall_time_sec);
};

// 运行桌面演示主循环并返回执行结果。
int RunVulkanStudyDesktopDemo(const VulkanStudyDemoCallbacks* callbacks) noexcept;

} // namespace oglx::platform
