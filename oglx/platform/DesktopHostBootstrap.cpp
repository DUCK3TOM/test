#include "oglx/platform/DesktopHostServices.hpp"
#include "oglx/platform/GlfwWindowHost.hpp"
#include "oglx/platform/IPresentation.hpp"

namespace oglx::platform {

bool OglxDesktopHostBootstrap(uint32_t width,
                              uint32_t height,
                              const char* title,
                              DesktopWindowHandle* out_window,
                              std::unique_ptr<IPresentation>* out_presentation,
                              std::string& out_error) noexcept {
    out_error.clear();
    if (out_window == nullptr || out_presentation == nullptr) {
        out_error = "Invalid bootstrap output pointers.";
        return false;
    }
    *out_window = nullptr;
    out_presentation->reset();

    if (!GlfwInitForVulkanSurface()) {
        out_error = "Failed to initialize GLFW";
        return false;
    }
    DesktopWindowHandle w = nullptr;
    if (!GlfwCreateWindowNoGl(width, height, title, &w)) {
        out_error = "Failed to create GLFW window";
        GlfwShutdown();
        return false;
    }
    std::unique_ptr<IPresentation> pres = CreateDesktopPresentation();
    if (!pres) {
        out_error = "Failed to allocate presentation";
        GlfwDestroyWindow(w);
        GlfwShutdown();
        return false;
    }
    *out_window = w;
    *out_presentation = std::move(pres);
    return true;
}

void OglxDesktopHostTeardown(DesktopWindowHandle* window_in_out) noexcept {
    if (window_in_out != nullptr && *window_in_out != nullptr) {
        GlfwDestroyWindow(*window_in_out);
        *window_in_out = nullptr;
    }
    GlfwShutdown();
}

void OglxDesktopHostSetWindowTitle(DesktopWindowHandle window, const char* title) noexcept {
    GlfwSetWindowTitle(window, title);
}

int OglxDesktopHostWindowShouldClose(DesktopWindowHandle window) noexcept {
    return GlfwWindowShouldClose(window);
}

void OglxDesktopHostPollEvents() noexcept {
    GlfwPollEvents();
}

double OglxDesktopHostGetTime() noexcept {
    return GlfwGetTime();
}

bool OglxDesktopHostKeyPressedEdge(DesktopWindowHandle window, char key) noexcept {
    return GlfwKeyPressedEdge(window, key);
}

bool OglxDesktopHostKeyCodePressedEdge(DesktopWindowHandle window, int key_code) noexcept {
    return GlfwKeyCodePressedEdge(window, key_code);
}

bool OglxDesktopHostMouseLeftPressedEdge(DesktopWindowHandle window) noexcept {
    return GlfwMouseLeftPressedEdge(window);
}

void OglxDesktopHostGetCursorPos(DesktopWindowHandle window, double* out_x, double* out_y) noexcept {
    GlfwGetCursorPos(window, out_x, out_y);
}

void OglxDesktopHostGetWindowSize(DesktopWindowHandle window, std::int32_t* out_w, std::int32_t* out_h) noexcept {
    GlfwGetWindowSize(window, out_w, out_h);
}

} // namespace oglx::platform
