#pragma once

#include "oglx/platform/DesktopWindowHandle.hpp"

#include <cstdint>
#include <memory>
#include <string>

class IPresentation;

namespace oglx::platform {

/// Desktop validation: GLFW init + window + `IPresentation` factory (implemented in oglx_demo_host).
bool OglxDesktopHostBootstrap(uint32_t width,
                              uint32_t height,
                              const char* title,
                              DesktopWindowHandle* out_window,
                              std::unique_ptr<IPresentation>* out_presentation,
                              std::string& out_error) noexcept;

/// Destroy window created by bootstrap and call GLFW terminate (single-window demo contract).
void OglxDesktopHostTeardown(DesktopWindowHandle* window_in_out) noexcept;

void OglxDesktopHostSetWindowTitle(DesktopWindowHandle window, const char* title) noexcept;
int OglxDesktopHostWindowShouldClose(DesktopWindowHandle window) noexcept;
void OglxDesktopHostPollEvents() noexcept;
double OglxDesktopHostGetTime() noexcept;

/// 桌面验证：按键边沿（A–Z），实现位于 oglx_demo_host；main 不直接包含 GLFW。
bool OglxDesktopHostKeyPressedEdge(DesktopWindowHandle window, char key) noexcept;
bool OglxDesktopHostKeyCodePressedEdge(DesktopWindowHandle window, int key_code) noexcept;
bool OglxDesktopHostMouseLeftPressedEdge(DesktopWindowHandle window) noexcept;
void OglxDesktopHostGetCursorPos(DesktopWindowHandle window, double* out_x, double* out_y) noexcept;
void OglxDesktopHostGetWindowSize(DesktopWindowHandle window, std::int32_t* out_w, std::int32_t* out_h) noexcept;

} // namespace oglx::platform
