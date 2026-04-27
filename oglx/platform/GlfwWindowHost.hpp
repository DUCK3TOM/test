#pragma once

#include <cstdint>

#include "oglx/platform/DesktopWindowHandle.hpp"

namespace oglx::platform {

/// 初始化 GLFW 并设置 Vulkan 无表面、不可调整大小等 hint（与当前 demo 行为一致）。
bool GlfwInitForVulkanSurface() noexcept;
void GlfwShutdown() noexcept;

bool GlfwCreateWindowNoGl(uint32_t width, uint32_t height, const char* title, DesktopWindowHandle* outWindow) noexcept;
void GlfwDestroyWindow(DesktopWindowHandle window) noexcept;

void GlfwGetFramebufferSize(DesktopWindowHandle window, int32_t* outW, int32_t* outH) noexcept;
/// 窗口客户区大小（与 glfwGetCursorPos 同坐标系；高 DPI 下可与 framebuffer 尺寸不同）。
void GlfwGetWindowSize(DesktopWindowHandle window, int32_t* outW, int32_t* outH) noexcept;
void GlfwSetWindowTitle(DesktopWindowHandle window, const char* title) noexcept;
int GlfwWindowShouldClose(DesktopWindowHandle window) noexcept;
void GlfwPollEvents() noexcept;
double GlfwGetTime() noexcept;

/// A–Z：当前帧相对上一帧是否从未按下变为按下（须在 GlfwPollEvents 之后调用）。
bool GlfwKeyPressedEdge(DesktopWindowHandle window, char key) noexcept;
bool GlfwKeyCodePressedEdge(DesktopWindowHandle window, int key_code) noexcept;
bool GlfwMouseLeftPressedEdge(DesktopWindowHandle window) noexcept;
void GlfwGetCursorPos(DesktopWindowHandle window, double* outX, double* outY) noexcept;

} // namespace oglx::platform
