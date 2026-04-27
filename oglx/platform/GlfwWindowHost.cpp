#include "oglx/platform/GlfwWindowHost.hpp"

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

namespace oglx::platform {

bool GlfwInitForVulkanSurface() noexcept {
    if (glfwInit() == 0) {
        return false;
    }
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    return true;
}

void GlfwShutdown() noexcept {
    glfwTerminate();
}

bool GlfwCreateWindowNoGl(uint32_t width, uint32_t height, const char* title, DesktopWindowHandle* outWindow) noexcept {
    if (outWindow == nullptr) {
        return false;
    }
    GLFWwindow* w = glfwCreateWindow(static_cast<int>(width), static_cast<int>(height), title, nullptr, nullptr);
    *outWindow = static_cast<DesktopWindowHandle>(w);
    return w != nullptr;
}

void GlfwDestroyWindow(DesktopWindowHandle window) noexcept {
    if (window != nullptr) {
        glfwDestroyWindow(static_cast<GLFWwindow*>(window));
    }
}

void GlfwGetFramebufferSize(DesktopWindowHandle window, int32_t* outW, int32_t* outH) noexcept {
    int iw = 0;
    int ih = 0;
    if (window != nullptr) {
        glfwGetFramebufferSize(static_cast<GLFWwindow*>(window), &iw, &ih);
    }
    if (outW != nullptr) {
        *outW = iw;
    }
    if (outH != nullptr) {
        *outH = ih;
    }
}

void GlfwGetWindowSize(DesktopWindowHandle window, int32_t* outW, int32_t* outH) noexcept {
    int iw = 0;
    int ih = 0;
    if (window != nullptr) {
        glfwGetWindowSize(static_cast<GLFWwindow*>(window), &iw, &ih);
    }
    if (outW != nullptr) {
        *outW = iw;
    }
    if (outH != nullptr) {
        *outH = ih;
    }
}

void GlfwSetWindowTitle(DesktopWindowHandle window, const char* title) noexcept {
    if (window != nullptr && title != nullptr) {
        glfwSetWindowTitle(static_cast<GLFWwindow*>(window), title);
    }
}

int GlfwWindowShouldClose(DesktopWindowHandle window) noexcept {
    if (window == nullptr) {
        return 0;
    }
    return glfwWindowShouldClose(static_cast<GLFWwindow*>(window));
}

void GlfwPollEvents() noexcept {
    glfwPollEvents();
}

double GlfwGetTime() noexcept {
    return glfwGetTime();
}

bool GlfwKeyPressedEdge(DesktopWindowHandle window, char key) noexcept {
    if (window == nullptr) {
        return false;
    }
    char u = key;
    if (u >= 'a' && u <= 'z') {
        u = static_cast<char>(u - 'a' + 'A');
    }
    if (u < 'A' || u > 'Z') {
        return false;
    }
    const int glfw_key = GLFW_KEY_A + (u - 'A');
    const int st = glfwGetKey(static_cast<GLFWwindow*>(window), glfw_key);
    const bool pressed = (st == GLFW_PRESS);
    static bool prev[26] = {};
    const unsigned idx = static_cast<unsigned>(u - 'A');
    const bool edge = pressed && !prev[idx];
    prev[idx] = pressed;
    return edge;
}

bool GlfwKeyCodePressedEdge(DesktopWindowHandle window, int key_code) noexcept {
    if (window == nullptr || key_code < 0 || key_code >= 512) {
        return false;
    }
    const int st = glfwGetKey(static_cast<GLFWwindow*>(window), key_code);
    const bool pressed = (st == GLFW_PRESS);
    static bool prev[512] = {};
    const bool edge = pressed && !prev[key_code];
    prev[key_code] = pressed;
    return edge;
}

bool GlfwMouseLeftPressedEdge(DesktopWindowHandle window) noexcept {
    if (window == nullptr) {
        return false;
    }
    const int st = glfwGetMouseButton(static_cast<GLFWwindow*>(window), GLFW_MOUSE_BUTTON_LEFT);
    const bool pressed = (st == GLFW_PRESS);
    static bool prev_pressed = false;
    const bool edge = pressed && !prev_pressed;
    prev_pressed = pressed;
    return edge;
}

void GlfwGetCursorPos(DesktopWindowHandle window, double* outX, double* outY) noexcept {
    double x = 0.0;
    double y = 0.0;
    if (window != nullptr) {
        glfwGetCursorPos(static_cast<GLFWwindow*>(window), &x, &y);
    }
    if (outX != nullptr) {
        *outX = x;
    }
    if (outY != nullptr) {
        *outY = y;
    }
}

} // namespace oglx::platform
