#include "oglx/platform/VulkanStudyDemoRunner.hpp"

#include <chrono>
#include <cstdlib>
#include <memory>
#include <string>

#include "oglx/api/sgl_api.hpp"
#include "oglx/api/sgl_types.hpp"
#include "oglx/platform/DesktopHostServices.hpp"
#include "oglx/platform/IPresentation.hpp"
#include "oglx/platform/OglxHostDemoApi.hpp"
#include "oglx/platform/GlfwWindowHost.hpp"

namespace demo {
void SetDemoFramebufferPixelSize(int w, int h) noexcept;
}

namespace {

int demo_platform_should_close(void* user) noexcept {
	return oglx::platform::OglxDesktopHostWindowShouldClose(
	    static_cast<oglx::platform::DesktopWindowHandle>(user));
}

void demo_platform_poll(void* user) noexcept {
	(void)user;
	oglx::platform::OglxDesktopHostPollEvents();
}

double demo_platform_get_time(void* user) noexcept {
	(void)user;
	return oglx::platform::OglxDesktopHostGetTime();
}

void demo_platform_set_title(void* user, const char* title) noexcept {
	oglx::platform::OglxDesktopHostSetWindowTitle(
	    static_cast<oglx::platform::DesktopWindowHandle>(user), title);
}

} // namespace

namespace oglx::platform {

int RunVulkanStudyDesktopDemo(const VulkanStudyDemoCallbacks* callbacks) noexcept {
	if (callbacks == nullptr || callbacks->on_frame == nullptr ||
	    callbacks->on_poll_host_input == nullptr) {
		return EXIT_FAILURE;
	}

	sgl_parameters parameter{};
	sglContext* context = sglCreateContext();
	if (context == nullptr) {
		return EXIT_FAILURE;
	}

	DesktopWindowHandle platform_window = nullptr;
	std::unique_ptr<IPresentation> presentation;
	std::string boot_error;
	const uint32_t win_w = 1180U;
	const uint32_t win_h = 860U;
	if (!OglxDesktopHostBootstrap(win_w, win_h, "Vulkan", &platform_window, &presentation, boot_error)) {
		sglDestroyContext(context);
		return EXIT_FAILURE;
	}

	sgl_desktop_host_procs host_procs{};
	host_procs.user = platform_window;
	host_procs.window_should_close = demo_platform_should_close;
	host_procs.poll_events = demo_platform_poll;
	host_procs.get_time = demo_platform_get_time;
	host_procs.set_window_title = demo_platform_set_title;

	if (!oglx::host::AttachDesktopPresentation(context, platform_window, std::move(presentation), &host_procs)) {
		OglxDesktopHostTeardown(&platform_window);
		sglDestroyContext(context);
		return EXIT_FAILURE;
	}

	if (!sglInit(context, &parameter)) {
		OglxDesktopHostTeardown(&platform_window);
		sglDestroyContext(context);
		return EXIT_FAILURE;
	}

	sglViewport(0, 0, static_cast<SGLint>(parameter.ul_screen_width), static_cast<SGLint>(parameter.ul_screen_height));
	sglOrtho(-1000.0f, 1000.0f, 1000.0f, -1000.0f);

	auto lastStatTime = std::chrono::high_resolution_clock::now();

	while (!oglx::host::PlatformWindowShouldClose(context)) {
		if (oglx::host::InternalFatalErrorOccurred(context)) {
			break;
		}

		auto frameStartTime = std::chrono::high_resolution_clock::now();

		oglx::host::PlatformPollEvents(context);

		int32_t fbw = 0;
		int32_t fbh = 0;
		GlfwGetFramebufferSize(platform_window, &fbw, &fbh);
		if (fbw < 1) {
			fbw = 1;
		}
		if (fbh < 1) {
			fbh = 1;
		}
		::demo::SetDemoFramebufferPixelSize(static_cast<int>(fbw), static_cast<int>(fbh));

		sglReset();

		sglViewport(0, 0, static_cast<SGLint>(fbw), static_cast<SGLint>(fbh));
		sglOrtho(-1000.0f, 1000.0f, 1000.0f, -1000.0f);

		// 在正交/视口与本帧 sgl 矩阵状态就绪后再轮询，便于像素→世界点与页签命中与绘制一致。
		callbacks->on_poll_host_input(platform_window);

		const double wallTime = oglx::host::PlatformGetTime(context);
		const float frameTime = static_cast<float>(wallTime);
		callbacks->on_frame(frameTime);

		sglDraw();

		auto frameEndTime = std::chrono::high_resolution_clock::now();
		const double cpuMs = std::chrono::duration<double, std::milli>(frameEndTime - frameStartTime).count();
		oglx::demo::EndFrameCpuTiming(context, cpuMs);

		const auto currentTime = std::chrono::high_resolution_clock::now();
		const double elapsedSeconds = std::chrono::duration<double>(currentTime - lastStatTime).count();
		if (elapsedSeconds >= 1.0) {
			oglx::demo::TickPerformanceStats(context, elapsedSeconds);
			lastStatTime = currentTime;
		}
	}

	{
		sgl_budget_peak bp{};
		oglx::demo::GetBudgetPeak(context, &bp);
		SGLdouble lastCpu = 0.0;
		SGLdouble lastGpu = 0.0;
		oglx::demo::GetLastFrameTimingMs(context, &lastCpu, &lastGpu);
		(void)bp;
		(void)lastCpu;
		(void)lastGpu;
	}

	sglTerminate();
	OglxDesktopHostTeardown(&platform_window);
	sglDestroyContext(context);
	return EXIT_SUCCESS;
}

} // namespace oglx::platform
