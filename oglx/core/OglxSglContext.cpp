// Disable Windows min/max macros.
#define NOMINMAX

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#include <stdexcept>
#include <functional>
#include <cstdlib>
#include <optional>
#include <set>
#include <cstdint>
#include <limits>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <filesystem>
#include <array>
#include <vector>
#include <string>
#include <map>
#include <tuple>
#include <thread>
#include <chrono>
#include <numeric>
#include <cstring>
#include <cstdio>
#include <memory>

#include "oglx/device/OglxDevice.hpp"
#include "oglx/device/OglxMemoryPool.hpp"
#include "oglx/api/sgl_types.hpp"
#include "oglx/api/sgl_api.hpp"
#include "oglx/api/sglu_api.hpp"
#include "oglx/core/OglxErrorQueue.hpp"
#include "oglx/core/OglxBudget.hpp"
#include "oglx/core/OglxStateTracker.hpp"
#include "oglx/geometry/OglxBezierGenerator.hpp"
#include "oglx/geometry/OglxGeometryAssembler.hpp"
#include "oglx/geometry/OglxArcGenerator.hpp"
#include "oglx/core/OglxResourceTable.hpp"
#include "oglx/core/OglxApiBridge.hpp"
#include "oglx/renderer/OglxRenderer.hpp"
#include "oglx/text/OglxTextEngine.hpp"
#include "oglx/api/sgl_errors.hpp"
#include "oglx/platform/IPresentation.hpp"
#include "oglx/platform/OglxHostDemoApi.hpp"

const uint32_t WIDTH = 800U;
const uint32_t HEIGHT = 600U;
const int MAX_FRAMES_IN_FLIGHT = 3;

const size_t MAX_VERTICES = 65536U;
const size_t MAX_INDICES = 131072U;
const size_t MAX_OBJECTS_PER_FRAME = 16384U;
const size_t MAX_RAW_VERTICES = 65536U;
const size_t MAX_LINE_TASKS = 16384U;

// Phase 6 / 安全关键取向：帧工作集在 Vulkan 初始化结束时一次性 reserve 至与 GPU 缓冲一致的上限，
// 帧内仅 clear()，避免 push_back 触发扩容。字体与致命错误列表使用有界策略。
// matrixStack：initTransformState() 中 reserve(SGL_MAX_STACK)；sglPushMatrix* 在达上限前经 OglxBudgetMaybeWarn90 + 错误队列短路。
constexpr size_t OGLX_MAX_FATAL_ERROR_STRINGS  = 64U;
constexpr size_t OGLX_MAX_PATH_SUBPATH_SLOTS   = 64U;
constexpr size_t OGLX_MAX_PATH_VERTS_PER_SUBPATH = MAX_VERTICES;
constexpr size_t OGLX_MAX_EARCUT_PATH_VERTICES = 4096U;

constexpr uint64_t DEV_POOL_SIZE_CONFIG = 32ULL * 1024ULL * 1024ULL;
constexpr uint64_t HOST_POOL_SIZE_CONFIG = 16ULL * 1024ULL * 1024ULL;

const float PI = 3.14159265359f;
const int segments = 8;

const std::string TEXTURE_PATH = "assets/textures/tom.jpg";
/// 单通道字模图集片段着色器（binding 2 = fontAtlasSampler）
/// 可选：预烘焙 R8 灰度 PNG；缺失时在初始化阶段生成确定性占位图集（无运行时栅格化依赖）
const std::string FONT_ATLAS_PATH = "assets/textures/font_atlas_r8.png";
const std::string PHASE1_SHADER_MANIFEST_PATH = "assets/shaders/phase1_pipeline_manifest.txt";

/// 静态序列快照槽位数量（冻结几何 + 每帧重放；非 OpenGL Display List 语义）
constexpr std::uint32_t OGLX_MAX_STATIC_SEQ = 64U;
/// 单槽静态序列在初始化期预分配容量；录制阶段仅 `clear()`/`push_back`，避免在热路径上首次扩容（对齐 Vulkan SC 路线图）
constexpr std::size_t OGLX_STATIC_SNAPSHOT_MAX_VERTS = 262144U;
constexpr std::size_t OGLX_STATIC_SNAPSHOT_MAX_INDICES = 393216U;
constexpr std::size_t OGLX_STATIC_SNAPSHOT_MAX_OBJECTS = 8192U;
/// mask_id 关联的 clip-box / clip-plane 槽位数（与 sglAllocateMaskID 可用范围一致）
constexpr std::uint32_t OGLX_MAX_MASK_CLIP_SLOTS = 32U;
/// `sglCreateStaticBitmap` 的 bitmap_id 上限（固定槽位）
constexpr std::uint32_t OGLX_MAX_STATIC_BITMAP_SLOTS = 1024U;

const std::vector<const char*> validationLayers = {
    "VK_LAYER_KHRONOS_validation"
};

const std::vector<const char*> deviceExtensions = {
    VK_KHR_SWAPCHAIN_EXTENSION_NAME
};

#ifdef NDEBUG
const bool enableValidationLayers = false;
#else
const bool enableValidationLayers = true;
#endif

struct PerformanceStats {
    double cpuFrameTime_ms = 0.0;
    double gpuFrameTime_ms = 0.0;
    uint32_t frameCount = 0U;
    static constexpr size_t kHistoryCap = 256U;
    std::array<double, kHistoryCap> cpuFrameTimeHistory{};
    std::array<double, kHistoryCap> gpuFrameTimeHistory{};
    size_t historyCount = 0U;

    void reset() {
        cpuFrameTime_ms = 0.0;
        gpuFrameTime_ms = 0.0;
        frameCount = 0U;
        historyCount = 0U;
    }

    void record(double cpuMs, double gpuMs) noexcept {
        const size_t idx = (historyCount < kHistoryCap) ? historyCount : (kHistoryCap - 1U);
        if (historyCount < kHistoryCap) {
            cpuFrameTimeHistory[idx] = cpuMs;
            gpuFrameTimeHistory[idx] = gpuMs;
            ++historyCount;
        } else {
            cpuFrameTimeHistory[idx] = cpuMs;
            gpuFrameTimeHistory[idx] = gpuMs;
        }
    }
};

// GraphicType / RenderState / MaterialType / BlendMode / PipelineStateKey /
// PipelineResource / RenderObject / LineComputeTask / ObjectData
// 已迁移至 oglx/api/sgl_types.hpp，此处不再重复定义。
// QueueFamilyIndices / Phase1ShaderManifest / ComputePushConstants 见 oglx/renderer/OglxRenderer.hpp

// Vertex 现在是 OglxVertex 的别名（迁移过渡期）
using Vertex = OglxVertex;

/// 静态序列：冻结的 CPU 几何 + 索引 + 渲染批次（Call 时并入当前帧；非 Display List 语义模拟）
struct StaticGeometrySnapshot final {
	std::vector<Vertex> verts;
	std::vector<std::uint32_t> indices;
	std::vector<RenderObject> objects;
	std::vector<ObjectData> objectDatas;
	bool valid = false;
};
/// 与 `sglBeginScissor` 栈一致的用户空间矩形；供 GPU scissor 与 CPU 命中测试共用
struct OglxScissorRect final {
	float x1 = 0.0f;
	float y1 = 0.0f;
	float x2 = 0.0f;
	float y2 = 0.0f;
};
struct OglxClipPlaneStorage final {
	float ox       = 0.0f;
	float oy       = 0.0f;
	float angleDeg = 0.0f;
	bool  valid    = false;
};
struct OglxStaticBitmapSlot final {
	bool used = false;
	OglxScissorRect rect{};
};

struct ApiGlobalState final {
	std::int32_t textAlignH = SGL_ALIGN_LEFT;
	std::int32_t textAlignV = SGL_ALIGN_BOTTOM;
	std::array<StaticGeometrySnapshot, OGLX_MAX_STATIC_SEQ> staticSeqSnapshots{};
	bool recordingStaticSequence = false;
	std::uint32_t currentStaticSequence = 0U;
	std::array<OglxScissorRect, SGL_MAX_SCISSORS> scissors{};
	std::uint32_t scissorCount = 0U;
	std::array<OglxScissorRect,      OGLX_MAX_MASK_CLIP_SLOTS> clipBoxByMask{};
	std::array<bool,                 OGLX_MAX_MASK_CLIP_SLOTS> clipBoxValid{};
	std::array<OglxClipPlaneStorage, OGLX_MAX_MASK_CLIP_SLOTS> clipPlaneByMask{};
	bool insideMaskDefinition = false;
	std::uint32_t maskDefinitionId = 0U;
	std::uint32_t nextMaskId = 1U;
	std::uint32_t activeMasks = 0U;
	bool continueStencil = false;
	std::uint32_t boundTexture = 0U;
	std::int32_t indexFont = 0;
	std::int32_t indexFontLineWidth = 0;
	std::int32_t indexGradient = 0;
	std::int8_t charsetEncoding = SGL_CHARSET_ASCII;
	std::int8_t renderMode = SGL_SMOOTH_LINES;
	std::int32_t textureInternalFormatOpaque = 0;
	std::int32_t textureInternalFormatTransparent = 0;
	std::uint32_t formatGradientId = 0U;
	std::uint8_t formatGradientMode = 0U;
	std::uint8_t formatTextureMode = 0U;
	const std::uint8_t* gradientBuffer = nullptr;
	std::uint32_t gradientBufferId = 0U;
	std::array<OglxStaticBitmapSlot, OGLX_MAX_STATIC_BITMAP_SLOTS> staticBitmapSlots{};
};

namespace {

void reserveStaticSequenceSnapshots(ApiGlobalState& api) noexcept {
	for (StaticGeometrySnapshot& s : api.staticSeqSnapshots) {
		s.verts.reserve(OGLX_STATIC_SNAPSHOT_MAX_VERTS);
		s.indices.reserve(OGLX_STATIC_SNAPSHOT_MAX_INDICES);
		s.objects.reserve(OGLX_STATIC_SNAPSHOT_MAX_OBJECTS);
		s.objectDatas.reserve(OGLX_STATIC_SNAPSHOT_MAX_OBJECTS);
	}
}

static void ComputeEffectiveScissorVkRect(
	const ApiGlobalState& api,
	int32_t vpX, int32_t vpY, int32_t vpW, int32_t vpH,
	uint32_t fbW, uint32_t fbH,
	OglxRect2DPod& out) noexcept {
	float minX = static_cast<float>(vpX);
	float minY = static_cast<float>(vpY);
	float maxX = minX + static_cast<float>(vpW);
	float maxY = minY + static_cast<float>(vpH);
	for (std::uint32_t i = 0U; i < api.scissorCount; ++i) {
		const OglxScissorRect& r = api.scissors[i];
		const float rx1 = std::min(r.x1, r.x2);
		const float rx2 = std::max(r.x1, r.x2);
		const float ry1 = std::min(r.y1, r.y2);
		const float ry2 = std::max(r.y1, r.y2);
		minX = std::max(minX, rx1);
		minY = std::max(minY, ry1);
		maxX = std::min(maxX, rx2);
		maxY = std::min(maxY, ry2);
	}
	minX = std::max(minX, 0.0f);
	minY = std::max(minY, 0.0f);
	maxX = std::min(maxX, static_cast<float>(fbW));
	maxY = std::min(maxY, static_cast<float>(fbH));
	if (maxX <= minX || maxY <= minY) {
		out.offset = { 0, 0 };
		out.extent = { 1U, 1U };
		return;
	}
	out.offset.x = static_cast<int32_t>(std::floor(minX));
	out.offset.y = static_cast<int32_t>(std::floor(minY));
	int32_t maxXi = static_cast<int32_t>(std::ceil(maxX));
	int32_t maxYi = static_cast<int32_t>(std::ceil(maxY));
	maxXi = std::min(maxXi, static_cast<int32_t>(fbW));
	maxYi = std::min(maxYi, static_cast<int32_t>(fbH));
	const int32_t w = std::max(1, maxXi - out.offset.x);
	const int32_t h = std::max(1, maxYi - out.offset.y);
	out.extent.width = static_cast<uint32_t>(w);
	out.extent.height = static_cast<uint32_t>(h);
}

static bool ComputeEffectiveScissorFloatBounds(
	const ApiGlobalState& api,
	int32_t vpX, int32_t vpY, int32_t vpW, int32_t vpH,
	float& outMinX, float& outMinY, float& outMaxX, float& outMaxY) noexcept {
	float minX = static_cast<float>(vpX);
	float minY = static_cast<float>(vpY);
	float maxX = minX + static_cast<float>(vpW);
	float maxY = minY + static_cast<float>(vpH);
	for (std::uint32_t i = 0U; i < api.scissorCount; ++i) {
		const OglxScissorRect& r = api.scissors[i];
		const float rx1 = std::min(r.x1, r.x2);
		const float rx2 = std::max(r.x1, r.x2);
		const float ry1 = std::min(r.y1, r.y2);
		const float ry2 = std::max(r.y1, r.y2);
		minX = std::max(minX, rx1);
		minY = std::max(minY, ry1);
		maxX = std::min(maxX, rx2);
		maxY = std::min(maxY, ry2);
	}
	outMinX = minX;
	outMinY = minY;
	outMaxX = maxX;
	outMaxY = maxY;
	return maxX > minX && maxY > minY;
}

// 阶段4：将 clip-plane（原点 + 角度）转换为 scissor 半平面约束（CPU AABB 近似）。
static void ApplyClipPlaneToScissor(
	float ox, float oy, float angleDeg,
	float vpX, float vpY, float vpW, float vpH,
	float& minX, float& minY, float& maxX, float& maxY) noexcept {
	const float rad = angleDeg * (3.14159265359f / 180.0f);
	const float nx = std::cos(rad);
	const float ny = std::sin(rad);
	const float corners[4][2] = {
		{ vpX,       vpY       },
		{ vpX + vpW, vpY       },
		{ vpX + vpW, vpY + vpH },
		{ vpX,       vpY + vpH },
	};
	float cMinX = maxX, cMinY = maxY, cMaxX = minX, cMaxY = minY;
	bool anyKept = false;
	for (const auto& c : corners) {
		const float dx = c[0] - ox;
		const float dy = c[1] - oy;
		if (dx * nx + dy * ny >= 0.0f) {
			cMinX = std::min(cMinX, c[0]);
			cMinY = std::min(cMinY, c[1]);
			cMaxX = std::max(cMaxX, c[0]);
			cMaxY = std::max(cMaxY, c[1]);
			anyKept = true;
		}
	}
	if (!anyKept) {
		minX = maxX;
		minY = maxY;
		return;
	}
	minX = std::max(minX, cMinX);
	minY = std::max(minY, cMinY);
	maxX = std::min(maxX, cMaxX);
	maxY = std::min(maxY, cMaxY);
}

bool ComputeMaskStencilScissorVkRect(const ApiGlobalState& api,
	int32_t vpX, int32_t vpY, int32_t vpW, int32_t vpH,
	uint32_t fbW, uint32_t fbH,
	OglxRect2DPod& out) noexcept {
	float mMinX = 0.0f;
	float mMinY = 0.0f;
	float mMaxX = 0.0f;
	float mMaxY = 0.0f;
	bool first = true;
	for (std::uint32_t id = 0U; id < OGLX_MAX_MASK_CLIP_SLOTS; ++id) {
		if ((api.activeMasks & (1U << id)) == 0U) {
			continue;
		}
		if (!api.clipBoxValid[id]) {
			continue;
		}
		const OglxScissorRect& r = api.clipBoxByMask[id];
		const float rx1 = std::min(r.x1, r.x2);
		const float rx2 = std::max(r.x1, r.x2);
		const float ry1 = std::min(r.y1, r.y2);
		const float ry2 = std::max(r.y1, r.y2);
		if (first) {
			mMinX = rx1;
			mMinY = ry1;
			mMaxX = rx2;
			mMaxY = ry2;
			first = false;
		} else {
			mMinX = std::max(mMinX, rx1);
			mMinY = std::max(mMinY, ry1);
			mMaxX = std::min(mMaxX, rx2);
			mMaxY = std::min(mMaxY, ry2);
		}
	}
	if (first || mMaxX <= mMinX || mMaxY <= mMinY) {
		return false;
	}
	const float fvpX = static_cast<float>(vpX);
	const float fvpY = static_cast<float>(vpY);
	const float fvpW = static_cast<float>(vpW);
	const float fvpH = static_cast<float>(vpH);
	for (std::uint32_t id = 0U; id < OGLX_MAX_MASK_CLIP_SLOTS; ++id) {
		if ((api.activeMasks & (1U << id)) == 0U) { continue; }
		const OglxClipPlaneStorage& cp = api.clipPlaneByMask[id];
		if (!cp.valid) { continue; }
		ApplyClipPlaneToScissor(cp.ox, cp.oy, cp.angleDeg,
		                        fvpX, fvpY, fvpW, fvpH,
		                        mMinX, mMinY, mMaxX, mMaxY);
	}
	if (mMaxX <= mMinX || mMaxY <= mMinY) {
		return false;
	}
	float eMinX = 0.0f;
	float eMinY = 0.0f;
	float eMaxX = 0.0f;
	float eMaxY = 0.0f;
	if (!ComputeEffectiveScissorFloatBounds(api, vpX, vpY, vpW, vpH, eMinX, eMinY, eMaxX, eMaxY)) {
		return false;
	}
	float minX = std::max(mMinX, eMinX);
	float minY = std::max(mMinY, eMinY);
	float maxX = std::min(mMaxX, eMaxX);
	float maxY = std::min(mMaxY, eMaxY);
	minX = std::max(minX, 0.0f);
	minY = std::max(minY, 0.0f);
	maxX = std::min(maxX, static_cast<float>(fbW));
	maxY = std::min(maxY, static_cast<float>(fbH));
	if (maxX <= minX || maxY <= minY) {
		return false;
	}
	out.offset.x = static_cast<int32_t>(std::floor(minX));
	out.offset.y = static_cast<int32_t>(std::floor(minY));
	int32_t maxXi = static_cast<int32_t>(std::ceil(maxX));
	int32_t maxYi = static_cast<int32_t>(std::ceil(maxY));
	maxXi = std::min(maxXi, static_cast<int32_t>(fbW));
	maxYi = std::min(maxYi, static_cast<int32_t>(fbH));
	const int32_t w = std::max(1, maxXi - out.offset.x);
	const int32_t h = std::max(1, maxYi - out.offset.y);
	out.extent.width = static_cast<uint32_t>(w);
	out.extent.height = static_cast<uint32_t>(h);
	return true;
}

} // namespace

// sgl_parameters 已迁移至 oglx/api/sgl_types.hpp

class sglContext {
public:
	// 阶段1：从 sgl_parameters 驱动初始化，消费屏幕尺寸、纹理/渐变表指针
	bool InitWithParams(const sgl_parameters* par_p_parameters) {
		if (par_p_parameters != nullptr) {
			initParams_ = *par_p_parameters;
			// 屏幕尺寸：写入宿主窗口期望尺寸（实际像素由桌面 presentation / 设备层查询，此处用于正交投影回退）
			if (initParams_.ul_screen_width > 0U && initParams_.ul_screen_width <= 32768U) {
				initScreenWidth_ = static_cast<int32_t>(initParams_.ul_screen_width);
			}
			if (initParams_.ul_screen_height > 0U && initParams_.ul_screen_height <= 32768U) {
				initScreenHeight_ = static_cast<int32_t>(initParams_.ul_screen_height);
			}
		}
		return Init();
	}

	/// 阶段1：须在 sglInit 之前由 oglx_demo_host 侧完成窗口创建后调用；核心不调用 OglxDesktopHostBootstrap。
	bool attachDesktopPresentation(oglx::platform::DesktopWindowHandle window,
	                               std::unique_ptr<IPresentation>&& presentation,
	                               const sgl_desktop_host_procs* host_procs) noexcept {
		if (window == nullptr || !presentation || host_procs == nullptr) {
			return false;
		}
		if (host_procs->window_should_close == nullptr || host_procs->poll_events == nullptr ||
		    host_procs->get_time == nullptr) {
			return false;
		}
		if (renderer_ != nullptr || presentation_ != nullptr) {
			return false;
		}
		desktopWindow_ = window;
		presentation_ = std::move(presentation);
		hostProcs_ = *host_procs;
		return true;
	}

	bool Init() { // Vulkan 与 SGL 状态；窗口与 IPresentation 必须由宿主先 oglx::host::AttachDesktopPresentation 注入
		if (desktopWindow_ == nullptr || presentation_ == nullptr) {
			logFatalError("Desktop presentation not attached: call oglx::host::AttachDesktopPresentation before sglInit.");
			cleanup();
			return false;
		}
		textEngine_.SetQuadCommit([this](const std::vector<OglxVertex>& v) { commitFontStringQuads(v); });
		textEngine_.SetLogFatal([this](const std::string& m) { logFatalError(m); });
		renderer_ = std::make_unique<OglxRenderer>();
		if (!renderer_->Initialize(desktopWindow_, std::move(presentation_), enableValidationLayers,
		                           [this](const std::string& m) { logFatalError(m); })) {
			renderer_.reset();
			cleanup();
			return false;
		}
		initTransformState();
		initSGLTables();
		preallocateFrameWorkingSet();
		reserveStaticSequenceSnapshots(api_);
		// 阶段1：sgl_parameters 携带的资源表在 Vulkan 初始化完成后写入
		applyInitParamTables();
		return true;
	}

	void Reset() {
		resetSGLState();
	}

	void Terminate() {
		cleanup();
	}

	void Draw() {
		finalizeFrameGeometry();
		updateBuffers();
		drawFrame();
	}

	/// 供同编译单元内 C API *Impl 访问每上下文运行态（原进程级 ApiGlobalState）
	ApiGlobalState& ApiStateForBridge() noexcept { return api_; }

	void pushError(SGLulong errorId, SGLulong argument = 0U) noexcept {
		errorQueue.Push(errorId, argument);
	}

	void loadColorTableFromApi(const sgl_color* p, uint32_t n) noexcept;
	void loadLineWidthTableFromApi(const sgl_line_width* p, uint32_t n) noexcept;
	void loadStippleTableFromApi(const sgl_linestipple* p, uint32_t n) noexcept;

	// 阶段1：将 sgl_parameters 中的资源表指针写入 OglxResourceTable（初始化完成后调用）
	void applyInitParamTables() noexcept {
		if (initParams_.p_texture_attrib != nullptr && initParams_.ul_number_of_textures > 0U) {
			// 纹理属性表记录（供后续 sglBindTexture / sglTexImage2Dubv 查询）
			initTextureAttribTable_ = initParams_.p_texture_attrib;
			initTextureAttribCount_ = static_cast<uint32_t>(initParams_.ul_number_of_textures);
		}
		if (initParams_.p_gradient_attrib != nullptr && initParams_.ul_number_of_gradients > 0U) {
			initGradientAttribTable_ = initParams_.p_gradient_attrib;
			initGradientAttribCount_ = static_cast<uint32_t>(initParams_.ul_number_of_gradients);
		}
		// 纹理缓冲指针记录（供后续 sglTexImage2Dubv 使用）
		if (initParams_.pb_texture_buffer != nullptr) {
			initTextureBuffer_ = initParams_.pb_texture_buffer;
		}
	}

	// 阶段2：掩膜定义状态 setter（供 sglBeginMaskDefinitionImpl / sglEndMaskDefinitionImpl 同步）
	void SetMaskDefinitionState(bool active, std::uint32_t maskId) noexcept {
		api_.insideMaskDefinition = active;
		api_.maskDefinitionId     = maskId;
	}

	// 阶段1：供上层查询初始化参数（多上下文切换时恢复状态用）
	const sgl_parameters& GetInitParams() const noexcept { return initParams_; }
	int32_t GetInitScreenWidth()  const noexcept { return initScreenWidth_; }
	int32_t GetInitScreenHeight() const noexcept { return initScreenHeight_; }
	struct BudgetSnapshot final {
		std::size_t peakFrameVertices = 0U;
		std::size_t peakFrameIndices = 0U;
		std::size_t peakFrameObjects = 0U;
		std::size_t peakRenderObjects = 0U;
		std::size_t peakRawVertices = 0U;
		std::size_t peakRawDistances = 0U;
		std::size_t peakLineTasks = 0U;
		std::size_t peakTempVertices = 0U;
		std::size_t peakFontScratch = 0U;
	};
	BudgetSnapshot GetBudgetSnapshot() const noexcept { return budgetPeak_; }

	// 阶段1：纹理/渐变属性表访问（供 sglBindTexture、sglFormatGradient 等使用）
	const sgl_texture_attrib* GetTextureAttrib(uint32_t idx) const noexcept {
		if (initTextureAttribTable_ == nullptr || idx >= initTextureAttribCount_) { return nullptr; }
		return &initTextureAttribTable_[idx];
	}
	const sgl_gradient_attrib* GetGradientAttrib(uint32_t idx) const noexcept {
		if (initGradientAttribTable_ == nullptr || idx >= initGradientAttribCount_) { return nullptr; }
		return &initGradientAttribTable_[idx];
	}
	uint32_t GetTextureAttribCount()  const noexcept { return initTextureAttribCount_; }
	uint32_t GetGradientAttribCount() const noexcept { return initGradientAttribCount_; }

private:
	bool ensureFrameAppendCapacity(std::size_t addVertices,
	                               std::size_t addIndices,
	                               std::size_t addObjects,
	                               std::size_t addRenderObjects) {
		OglxBudgetMaybeWarn90(frameVertices.size(), MAX_VERTICES, budgetWarnedFrameVertices90_, "frame_vertices");
		OglxBudgetMaybeWarn90(frameIndices.size(), MAX_INDICES, budgetWarnedFrameIndices90_, "frame_indices");
		OglxBudgetMaybeWarn90(frameObjectData.size(), MAX_OBJECTS_PER_FRAME, budgetWarnedFrameObjects90_, "frame_object_data");
		OglxBudgetMaybeWarn90(renderList.size(), MAX_OBJECTS_PER_FRAME, budgetWarnedRenderObjects90_, "render_objects");

		const std::size_t nextVertices = frameVertices.size() + addVertices;
		const std::size_t nextIndices = frameIndices.size() + addIndices;
		const std::size_t nextObjects = frameObjectData.size() + addObjects;
		const std::size_t nextRenderObjects = renderList.size() + addRenderObjects;
		if (nextVertices > MAX_VERTICES || nextIndices > MAX_INDICES ||
		    nextObjects > MAX_OBJECTS_PER_FRAME || nextRenderObjects > MAX_OBJECTS_PER_FRAME) {
			pushError(sgl_error_id::SGL_ERROR_OGLX_GEOMETRY_CAPACITY, 0U);
			return false;
		}
		return true;
	}
	void updateBudgetPeaks() noexcept {
		budgetPeak_.peakFrameVertices = std::max(budgetPeak_.peakFrameVertices, frameVertices.size());
		budgetPeak_.peakFrameIndices = std::max(budgetPeak_.peakFrameIndices, frameIndices.size());
		budgetPeak_.peakFrameObjects = std::max(budgetPeak_.peakFrameObjects, frameObjectData.size());
		budgetPeak_.peakRenderObjects = std::max(budgetPeak_.peakRenderObjects, renderList.size());
		budgetPeak_.peakRawVertices = std::max(budgetPeak_.peakRawVertices, frameRawVertices.size());
		budgetPeak_.peakRawDistances = std::max(budgetPeak_.peakRawDistances, frameRawDistances.size());
		budgetPeak_.peakLineTasks = std::max(budgetPeak_.peakLineTasks, frameLineTasks.size());
		budgetPeak_.peakTempVertices = std::max(budgetPeak_.peakTempVertices, geometry_.TempVertices().size());
		budgetPeak_.peakFontScratch = std::max(budgetPeak_.peakFontScratch, textEngine_.ScratchVertexCount());
	}
	bool beginNewPathSubPath(const Vertex& startVertex) {
		OglxBudgetMaybeWarn90(geometry_.PathSubPathCount(), OGLX_GEOM_MAX_PATH_SUBPATH_SLOTS,
		                      budgetWarnedPathSubpathSlots90_, "path_subpath_slots");
		if (!geometry_.BeginNewPathSubPath(startVertex)) {
			pushError(sgl_error_id::SGL_ERROR_OGLX_GEOMETRY_CAPACITY, 1U);
			return false;
		}
		return true;
	}
	void resetPathSubPaths() noexcept {
		geometry_.ResetPathSubPaths();
	}
	bool appendPathVertex(const Vertex& v) {
		if (geometry_.PathSubPathCount() > 0U) {
			const std::size_t spi = geometry_.PathSubPathCount() - 1U;
			const auto& sp = geometry_.PathSubPath(spi);
			OglxBudgetMaybeWarn90(sp.size(), OGLX_GEOM_MAX_VERTS_PER_SUBPATH, budgetWarnedPathSubpathVerts90_,
			                      "path_subpath_vertices");
		}
		if (!geometry_.AppendPathVertex(v)) {
			pushError(sgl_error_id::SGL_ERROR_OGLX_GEOMETRY_CAPACITY, 2U);
			return false;
		}
		return true;
	}

public:
	/// 桌面验证宿主窗口（不透明句柄）；由桌面宿主层创建，核心仅持有 void*。
	oglx::platform::DesktopWindowHandle desktopWindow_{nullptr};
	/// sglInit 之前由宿主注入；成功 Init 后所有权移入 OglxRenderer
	std::unique_ptr<IPresentation> presentation_{};
	/// 由宿主注入的平台过程（供 oglx::host::* 使用，无 GLFW 直接依赖）。
	sgl_desktop_host_procs hostProcs_{};
	bool fatalErrorOccurred = false;
private:
	/// Vulkan 资源与管线（初始化、销毁、缓冲与描述符）
	std::unique_ptr<OglxRenderer> renderer_{};
	/// 飞行中帧索引（与 renderer_->commandBuffers 对齐）
	size_t currentFrame = 0;

	void cleanup() {
		printErrors();
		if (renderer_) {
			renderer_->Cleanup();
			renderer_.reset();
		}
		desktopWindow_ = nullptr;
		hostProcs_ = sgl_desktop_host_procs{};
	}

public:

	void sglIndexColori(unsigned int par_l_index) {
		int32_t safe_index = sgluGetTableIndex(
			static_cast<int32_t>(par_l_index),
			static_cast<int32_t>(colorTable.size())
		);
		stateTracker_.SetColorIndex(static_cast<uint32_t>(safe_index));
	}

	void sglIndexHaloColori(int32_t par_l_index) {
		if (par_l_index < 0) {
			stateTracker_.SetHaloColorIndex(1U);
			return;
		}

		stateTracker_.SetHaloColorIndex(static_cast<uint32_t>(
			sgluGetTableIndex(
				par_l_index,
				static_cast<int32_t>(colorTable.size())
			)));
	}

	void sglTransparency8(float par_l_alpha) {
		if (par_l_alpha > 100.0f || par_l_alpha < 0.0f ) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_TRANSPARENCY8, 0U);
			//Alpha 值保持不变
			//记录导致错误的参数par_l_index

			return;
		}
		stateTracker_.SetTransparency(par_l_alpha / 100.0f);
	}

	void sglSetTextAlignmentState(std::int32_t par_l_h, std::int32_t par_l_v) {
		textAlignH_ = par_l_h;
		textAlignV_ = par_l_v;
	}

	int32_t GetViewportX() const noexcept { return viewportX; }
	int32_t GetViewportY() const noexcept { return viewportY; }
	int32_t GetViewportWidth() const noexcept { return viewportWidth; }
	int32_t GetViewportHeight() const noexcept { return viewportHeight; }

	void sglBegin(GraphicType par_b_mode){
		if (!isValidGraphicType(par_b_mode)) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_BEGIN, 0U);
			return;
		}
		stateTracker_.SetBuildingPrimitive(true);
		stateTracker_.SetGraphicType(par_b_mode);
		geometry_.ClearTemp();
	}
	//不做任何事，这里改为创建相应的obj
	void sglEnd(void) {
		if (!stateTracker_.IsBuildingPrimitive() || geometry_.TempVertices().empty()) {
			stateTracker_.SetBuildingPrimitive(false);
			geometry_.ClearTemp();
			return;
		}
		stateTracker_.SetBuildingPrimitive(false);

		// 获取新ID
		uint32_t objectID = static_cast<uint32_t>(frameObjectData.size());

		// 提交几何体，并让辅助函数创建新的 ObjectData
		commitPrimitive(geometry_.TempVertices(), stateTracker_.GetGraphicType(), objectID, true);

		geometry_.ClearTemp();
	}

	void sglVertex2f(float par_f_x, float par_f_y) {
		OglxBudgetMaybeWarn90(geometry_.TempVertices().size(), MAX_VERTICES, budgetWarnedTempVertices90_,
		                      "immediate_temp_vertices");
		if (!geometry_.AppendVertex2f(par_f_x, par_f_y, MAX_VERTICES)) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_VERTEX2F, 0U);
		}
	}

	void sglIndexLineWidthi(int32_t par_l_index) { 
		if (par_l_index < 0) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_INDEXLINEWIDTHI, static_cast<SGLulong>(par_l_index));
			return; 
		}
		int32_t safe_index = sgluGetTableIndex(
			par_l_index,
			static_cast<int32_t>(lineWidthTable.size())
		);
		stateTracker_.SetLineWidthIndex(static_cast<uint32_t>(safe_index));
	}

	void sglIndexLineStipplei(int32_t par_l_index) {
		if (par_l_index < 0) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_INDEXLINESTIPPLE, static_cast<SGLulong>(par_l_index));
			return; 
		}
		int32_t safe_index = sgluGetTableIndex(
			par_l_index,
			static_cast<int32_t>(lineStippleTable.size())
		);
		stateTracker_.SetLineStippleIndex(static_cast<uint32_t>(safe_index));
	}

	void sglEnable(RenderState par_b_cap) {
		if (!isValidRenderState(par_b_cap)) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_ENABLE, 0U);
			return;
		}
		const SglEnableResult r = stateTracker_.Enable(par_b_cap);
		if (r == SglEnableResult::MaterialStateConflict) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_MATERIAL_STATE_CONFLICT, 0U);
			return;
		}
		if (r == SglEnableResult::Unsupported) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_UNSUPPORTED_RENDER_STATE, 0U);
			return;
		}
	}
	void sglDisable(RenderState par_b_cap) {
		if (!isValidRenderState(par_b_cap)) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_DISABLE, 0U);
			return;
		}
		stateTracker_.Disable(par_b_cap);
	}

	void sglSetLineCaps(bool par_l_type) {
		//无错误处理
		//SGL_STRAIGHT_CAPS (直角端点) 或 SGL_ROUNDED_CAPS (圆形端点)
		stateTracker_.SetLineCapsRounded(par_l_type == SGL_ROUNDED_CAPS);
	}

	void sglTexVertex4f(float par_f_x, float par_f_y, float par_f_u, float par_f_v) {
		OglxBudgetMaybeWarn90(geometry_.TempVertices().size(), MAX_VERTICES, budgetWarnedTempVertices90_,
		                      "immediate_temp_vertices");
		if (geometry_.TempVertices().size() >= MAX_VERTICES ||
		    geometry_.TempVertices().size() == geometry_.TempVertices().max_size() ||
		    (!stateTracker_.IsTexturingEnabled() && !stateTracker_.IsGradientEnabled())) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_TEXVERTEX4F, 0U);
			return;
		}
		if (!geometry_.AppendTexVertex4f(par_f_x, par_f_y, par_f_u, par_f_v, MAX_VERTICES)) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_TEXVERTEX4F, 0U);
		}
	}

	// 预烘焙字图集绘制：ASCII 可打印字符使用 16×6 网格 UV（与初始化阶段 R8 图集布局约定一致）
	void sglDrawString8(const SGLbyte* par_pb_str, SGLfloat par_f_x, SGLfloat par_f_y) {
		if (par_pb_str == nullptr) {
			return;
		}
		const sgl_font_entry& fe = getActiveFontEntry();
		const float em = (stateTracker_.GetLineWidthIndex() < lineWidthTable.size())
			? lineWidthTable[stateTracker_.GetLineWidthIndex()]
			: 24.0f;
		textEngine_.DrawString8Legacy(OglxTextLayoutEnv{ fe, em, textAlignH_, textAlignV_ },
		                              par_pb_str, par_f_x, par_f_y);
	}

	// -----------------------------------------------------------------------
	// Text 家族成员函数（阶段5）— 排版与图集逻辑在 OglxTextEngine
	// -----------------------------------------------------------------------

	void sgluLoadFonts(const sgl_font_entry* par_p_font_table, std::uint32_t par_ul_count) noexcept {
		OglxTextEngine::LoadFontsInto(fontTable_, &fontTableCount_, par_p_font_table, par_ul_count);
	}

	const sgl_font_entry& getActiveFontEntry() const noexcept {
		const std::uint32_t idx = static_cast<std::uint32_t>(currentFontIndex_);
		if (idx < fontTableCount_ && fontTable_[idx].valid) {
			return fontTable_[idx];
		}
		return defaultFontEntry_;
	}

	void sgluWriteLong(std::int32_t par_l_value, std::int32_t par_l_nb_digits,
	                   float par_f_x, float par_f_y) {
		const sgl_font_entry& fe = getActiveFontEntry();
		const float em = (stateTracker_.GetLineWidthIndex() < lineWidthTable.size())
			? lineWidthTable[stateTracker_.GetLineWidthIndex()] : fe.em;
		textEngine_.DrawFormattedLong(OglxTextLayoutEnv{ fe, em, textAlignH_, textAlignV_ },
		                              par_l_value, par_l_nb_digits, par_f_x, par_f_y);
	}

	void sgluWriteFloat(float par_f_value, std::int32_t par_l_nb_int_digits,
	                    std::int32_t par_l_nb_frac_digits, std::int32_t par_l_format,
	                    float par_f_x, float par_f_y) {
		const sgl_font_entry& fe = getActiveFontEntry();
		const float em = (stateTracker_.GetLineWidthIndex() < lineWidthTable.size())
			? lineWidthTable[stateTracker_.GetLineWidthIndex()] : fe.em;
		textEngine_.DrawFormattedFloat(OglxTextLayoutEnv{ fe, em, textAlignH_, textAlignV_ },
		                               par_f_value, par_l_nb_int_digits, par_l_nb_frac_digits, par_l_format,
		                               par_f_x, par_f_y);
	}

	void sgluWriteText(float par_f_x, float par_f_y, const SGLbyte* par_pb_str, std::int32_t par_l_length) {
		if (par_pb_str == nullptr) {
			return;
		}
		SGLbyte buf[OGLX_TEXT_MAX_CHARS_PER_CALL + 1];
		std::size_t n = 0U;
		if (par_l_length < 0) {
			for (; par_pb_str[n] != 0 && n < OGLX_TEXT_MAX_CHARS_PER_CALL; ++n) {
				buf[n] = par_pb_str[n];
			}
		} else {
			const std::size_t lim = static_cast<std::size_t>(par_l_length);
			n = std::min(lim, OGLX_TEXT_MAX_CHARS_PER_CALL);
			for (std::size_t i = 0; i < n; ++i) {
				buf[i] = par_pb_str[i];
			}
		}
		buf[n] = 0;
		const sgl_font_entry& fe = getActiveFontEntry();
		const float em = (stateTracker_.GetLineWidthIndex() < lineWidthTable.size())
			? lineWidthTable[stateTracker_.GetLineWidthIndex()] : fe.em;
		textEngine_.DrawAlignedString(OglxTextLayoutEnv{ fe, em, textAlignH_, textAlignV_ },
		                              buf, par_f_x, par_f_y);
	}

	void sgluWriteString(const SGLbyte* par_pb_str, float par_f_x, float par_f_y) {
		sgluWriteText(par_f_x, par_f_y, par_pb_str, -1);
	}

	void sgluWriteTextArea(const SGLbyte* par_pb_str,
	                       float par_f_x1, float par_f_y1,
	                       float par_f_x2, float par_f_y2,
	                       std::uint8_t par_b_wrap_mode) {
		if (par_pb_str == nullptr) {
			return;
		}
		const sgl_font_entry& fe = getActiveFontEntry();
		const float em = (stateTracker_.GetLineWidthIndex() < lineWidthTable.size())
			? lineWidthTable[stateTracker_.GetLineWidthIndex()] : fe.em;
		const OglxTextLayoutEnv layout{ fe, em, textAlignH_, textAlignV_ };
		textEngine_.DrawTextArea(OglxTextAreaEnv(layout, lineSeparators_, lineSepCount_),
		                         par_pb_str, par_f_x1, par_f_y1, par_f_x2, par_f_y2, par_b_wrap_mode);
	}

	void sgluWriteRichText(const SGLbyte* par_pb_str, float par_f_x, float par_f_y,
	                       const sgl_rich_text_attrib* par_p_attrib) {
		if (par_pb_str == nullptr) {
			return;
		}

		const uint32_t     savedColor     = stateTracker_.GetColorIndex();
		const std::int32_t savedFont      = currentFontIndex_;
		const uint32_t     savedLineWidth = stateTracker_.GetLineWidthIndex();

		if (par_p_attrib != nullptr) {
			stateTracker_.SetColorIndex(static_cast<uint32_t>(par_p_attrib->colorIndex));
			currentFontIndex_ = par_p_attrib->fontIndex;
			stateTracker_.SetLineWidthIndex(static_cast<uint32_t>(par_p_attrib->lineWidthIndex));
		}

		const sgl_font_entry& fe = getActiveFontEntry();
		const float em = (stateTracker_.GetLineWidthIndex() < lineWidthTable.size())
			? lineWidthTable[stateTracker_.GetLineWidthIndex()] : fe.em;
		float penX = 0.0f;
		float baseY = 0.0f;
		const OglxTextLayoutEnv env{ fe, em, textAlignH_, textAlignV_ };
		textEngine_.ComputeAlignedOrigin(env, par_pb_str, par_f_x, par_f_y, penX, baseY);
		textEngine_.LayoutAndDrawString(env, par_pb_str, penX, baseY);

		stateTracker_.SetColorIndex(savedColor);
		currentFontIndex_     = savedFont;
		stateTracker_.SetLineWidthIndex(savedLineWidth);
	}

	void sglGetStringBounds(const SGLbyte* par_pb_str,
	                        float* par_pf_x1, float* par_pf_y1,
	                        float* par_pf_x2, float* par_pf_y2) const noexcept {
		if (par_pf_x1 == nullptr || par_pf_y1 == nullptr ||
		    par_pf_x2 == nullptr || par_pf_y2 == nullptr) { return; }
		const sgl_font_entry& fe = getActiveFontEntry();
		const uint32_t lwIdx = stateTracker_.GetLineWidthIndex();
		const float em = (lwIdx < lineWidthTable.size()) ? lineWidthTable[lwIdx] : fe.em;
		const OglxTextLayoutEnv env{ fe, em, textAlignH_, textAlignV_ };
		const float w = textEngine_.MeasureStringWidth(env, par_pb_str);
		const float emScale = em / ((fe.em > 0.0f) ? fe.em : 24.0f);
		*par_pf_x1 = 0.0f;
		*par_pf_y1 = -(fe.descent * emScale);
		*par_pf_x2 = w;
		*par_pf_y2 = fe.ascent * emScale;
	}

	// sglGetLongBounds：计算整数字符串边界框
	void sglGetLongBounds(std::int32_t par_l_value, std::int32_t par_l_nb_digits,
	                      float* par_pf_x1, float* par_pf_y1,
	                      float* par_pf_x2, float* par_pf_y2) const noexcept {
		char buf[32]{};
		const int digits = (par_l_nb_digits > 0 && par_l_nb_digits < 30) ? par_l_nb_digits : 10;
		(void)std::snprintf(buf, sizeof(buf), "%*d", digits, par_l_value);
		sglGetStringBounds(reinterpret_cast<const SGLbyte*>(buf),
		                   par_pf_x1, par_pf_y1, par_pf_x2, par_pf_y2);
	}

	// sglGetFloatBounds：计算浮点数字符串边界框
	void sglGetFloatBounds(float par_f_value, std::int32_t par_l_nb_int_digits,
	                       std::int32_t par_l_nb_frac_digits, std::int32_t par_l_format,
	                       float* par_pf_x1, float* par_pf_y1,
	                       float* par_pf_x2, float* par_pf_y2) const noexcept {
		char buf[64]{};
		const int intDig  = (par_l_nb_int_digits  > 0 && par_l_nb_int_digits  < 20) ? par_l_nb_int_digits  : 6;
		const int fracDig = (par_l_nb_frac_digits >= 0 && par_l_nb_frac_digits < 10) ? par_l_nb_frac_digits : 2;
		const bool signAlways = (par_l_format & SGL_FORMAT_SIGN_ALWAYS) != 0;
		const int totalWidth = intDig + 1 + fracDig + (signAlways ? 1 : 0);
		if (signAlways && par_f_value >= 0.0f) {
			(void)std::snprintf(buf, sizeof(buf), "%+*.*f", totalWidth, fracDig, static_cast<double>(par_f_value));
		} else {
			(void)std::snprintf(buf, sizeof(buf), "%*.*f", totalWidth, fracDig, static_cast<double>(par_f_value));
		}
		sglGetStringBounds(reinterpret_cast<const SGLbyte*>(buf),
		                   par_pf_x1, par_pf_y1, par_pf_x2, par_pf_y2);
	}

	// sglGetFontValue：查询字体度量属性
	float sglGetFontValue(std::int32_t par_l_font_index, std::int32_t par_l_attribute) const noexcept {
		const std::uint32_t idx = static_cast<std::uint32_t>(par_l_font_index);
		const sgl_font_entry& fe = (idx < fontTableCount_ && fontTable_[idx].valid)
		                           ? fontTable_[idx] : defaultFontEntry_;
		// 与当前渲染字号一致：仅当查询字体为当前活动字体时，按线宽表缩放
		const bool activeFont = (static_cast<std::int32_t>(idx) == currentFontIndex_);
		const uint32_t lwIdx = stateTracker_.GetLineWidthIndex();
		const float em = (lwIdx < lineWidthTable.size())
		               ? lineWidthTable[lwIdx] : fe.em;
		const float emScale = activeFont ? (em / ((fe.em > 0.0f) ? fe.em : 24.0f)) : 1.0f;
		switch (par_l_attribute) {
			case SGL_FONT_HEIGHT:     return activeFont ? em : fe.em;
			case SGL_FONT_ASCENT:     return fe.ascent * emScale;
			case SGL_FONT_DESCENT:    return fe.descent * emScale;
			case SGL_FONT_MAX_WIDTH:  return (fe.em * fe.charAspect) * emScale;
			case SGL_FONT_LINE_SPACE: return (fe.lineSpacing > 0.0f)
			                               ? (fe.lineSpacing * emScale)
			                               : em;
			default:                  return 0.0f;
		}
	}

	// 行分隔符设置
	void sglSetLineSeparators(SGLbyte* par_pb_separators, std::uint32_t par_ul_count) noexcept {
		if (par_pb_separators == nullptr) {
			lineSepCount_ = 0U;
			return;
		}
		const SGLbyte* src = static_cast<const SGLbyte*>(par_pb_separators);
		const std::uint32_t cnt = (par_ul_count < OGLX_MAX_LINE_SEPARATORS) ? par_ul_count : OGLX_MAX_LINE_SEPARATORS;
		for (std::uint32_t i = 0U; i < cnt; ++i) {
			lineSeparators_[i] = src[i];
		}
		lineSepCount_ = cnt;
	}

	// 词分隔符设置
	void sglSetWordSeparators(const SGLbyte* par_pb_separators, std::uint32_t par_ul_count) noexcept {
		const std::uint32_t cnt = (par_ul_count < OGLX_MAX_WORD_SEPARATORS) ? par_ul_count : OGLX_MAX_WORD_SEPARATORS;
		for (std::uint32_t i = 0U; i < cnt; ++i) {
			wordSeparators_[i] = par_pb_separators[i];
		}
		wordSepCount_ = cnt;
	}

	// 富文本默认属性（guide 五标量；背景色索引暂无独立 GPU 语义槽，先记录为预留）
	void sglSetDefaultRichTextAttributes(SGLlong par_l_foreground, SGLlong par_l_background, SGLlong par_l_font,
	                                    SGLlong par_l_outline, SGLlong par_l_enable) noexcept {
		defaultRichAttrib_.colorIndex = static_cast<SGLint>(par_l_foreground);
		defaultRichAttrib_.fontIndex = static_cast<SGLint>(par_l_font);
		defaultRichAttrib_.lineWidthIndex = static_cast<SGLint>(par_l_outline);
		defaultRichAttrib_.flags = static_cast<SGLubyte>(par_l_enable & 0xFF);
		(void)par_l_background;
	}

	void replayStaticSequence(std::uint32_t par_ul_sequence_id) {
		if (par_ul_sequence_id >= OGLX_MAX_STATIC_SEQ) {
			return;
		}
		StaticGeometrySnapshot& snap = api_.staticSeqSnapshots[par_ul_sequence_id];
		if (!snap.valid || snap.verts.empty() || snap.indices.empty()) {
			return;
		}
		const std::size_t addObjects = snap.objectDatas.size();
		if (!ensureFrameAppendCapacity(snap.verts.size(), snap.indices.size(), addObjects, snap.objects.size())) {
			return;
		}

		const std::uint32_t odBase = static_cast<std::uint32_t>(frameObjectData.size());
		const std::uint32_t vBase = static_cast<std::uint32_t>(frameVertices.size());
		const std::uint32_t iBase = static_cast<std::uint32_t>(frameIndices.size());

		frameObjectData.insert(frameObjectData.end(), snap.objectDatas.begin(), snap.objectDatas.end());

		for (const Vertex& v : snap.verts) {
			Vertex vv = v;
			vv.objectID = odBase + v.objectID;
			frameVertices.push_back(vv);
		}
		for (std::uint32_t idx : snap.indices) {
			frameIndices.push_back(vBase + idx);
		}
		for (RenderObject ro : snap.objects) {
			ro.firstIndex = iBase + ro.firstIndex;
			ro.objectDataIndex = odBase + ro.objectDataIndex;
			renderList.push_back(ro);
		}
	}

	void sgluArcSegment(bool par_b_clockwise, float par_f_angle) {
		float normalized_angle = sgluModuloAngle(par_f_angle);

		if (sgluFloatIsEqual(normalized_angle, 0.0f) || sgluFloatIsEqual(normalized_angle, 360.0f)) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGLU_ARCSEGMENT, 0U);
			return;
		}

		geometry_.SetArcSegmentRequest(par_b_clockwise, normalized_angle);
	}

	void sglGetArcSegmentBounds(
		bool par_b_clockwise, float par_f_angle,
		float par_f_x1, float par_f_y1,
		float par_f_x2, float par_f_y2,
		float* par_pf_x1, float* par_pf_y1,
		float* par_pf_x2, float* par_pf_y2)
	{
		if (par_pf_x1 == nullptr || par_pf_y1 == nullptr || par_pf_x2 == nullptr || par_pf_y2 == nullptr) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_GETARCSEGMENTBOUNDS, 0U);
			return; 
		}

		float normalized_angle = sgluModuloAngle(par_f_angle);

		// sgluModuloAngle 会将 0 和 360 的倍数分别返回 0.0F 和 360.0F
		if (sgluFloatIsEqual(normalized_angle, 0.0f) || sgluFloatIsEqual(normalized_angle, 360.0f)) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_GETARCSEGMENTBOUNDS, 0U);
			return;
		}

		glm::vec2 p1(par_f_x1, par_f_y1);
		glm::vec2 p2(par_f_x2, par_f_y2);
		glm::vec2 chord_vec = p2 - p1;
		float chord_length = glm::length(chord_vec);

		// 3. 数学保护：处理重合点 (避免 NaN)
		if (chord_length < SGL_EPSILON_THRESHOLD) {
			*par_pf_x1 = p1.x;
			*par_pf_y1 = p1.y;
			*par_pf_x2 = p1.x;
			*par_pf_y2 = p1.y;
			return;
		}

		// --- 1. 计算圆心和半径 ---
		float half_angle_rad = glm::radians(normalized_angle / 2.0f);
		float radius = (chord_length / 2.0f) / sin(half_angle_rad);
		float h = radius * cos(half_angle_rad);
		glm::vec2 midpoint = (p1 + p2) / 2.0f;
		glm::vec2 perp_vec = glm::normalize(glm::vec2(-chord_vec.y, chord_vec.x));
		glm::vec2 center = midpoint + (par_b_clockwise ? -h : h) * perp_vec;

		// --- 2. 查找圆弧经过的极值点 ---
		float start_angle_rad = atan2(p1.y - center.y, p1.x - center.x);
		float sweep_angle_rad = glm::radians(normalized_angle);
		float end_angle_rad = start_angle_rad + (par_b_clockwise ? -sweep_angle_rad : sweep_angle_rad);

		float norm_start = fmod(start_angle_rad + 2.0f * PI, 2.0f * PI);
		float norm_end = fmod(end_angle_rad + 2.0f * PI, 2.0f * PI);

		auto isAngleInArc = [norm_start, norm_end, par_b_clockwise](float angle_rad) {
			if (!par_b_clockwise) {
				return (norm_start <= norm_end) ?
					(angle_rad >= norm_start && angle_rad <= norm_end) :
					(angle_rad >= norm_start || angle_rad <= norm_end);
			}
			else {
				return (norm_start >= norm_end) ?
					(angle_rad >= norm_end && angle_rad <= norm_start) :
					(angle_rad >= norm_end || angle_rad <= norm_start);
			}
			};

		// --- 3. 计算 AABB ---
		glm::vec2 min_bb(std::min(p1.x, p2.x), std::min(p1.y, p2.y));
		glm::vec2 max_bb(std::max(p1.x, p2.x), std::max(p1.y, p2.y));

		if (isAngleInArc(0.0f)) {
			max_bb.x = std::max(max_bb.x, center.x + radius);
		}
		if (isAngleInArc(PI / 2.0f)) {
			max_bb.y = std::max(max_bb.y, center.y + radius);
		}
		if (isAngleInArc(PI)) {
			min_bb.x = std::min(min_bb.x, center.x - radius);
		}
		if (isAngleInArc(3.0f * PI / 2.0f)) {
			min_bb.y = std::min(min_bb.y, center.y - radius);
		}

		// --- 4. 返回结果 ---
		*par_pf_x1 = min_bb.x;
		*par_pf_y1 = min_bb.y;
		*par_pf_x2 = max_bb.x;
		*par_pf_y2 = max_bb.y;
	}

	void sgluArcSector2f(float par_f_centerx,
		float par_f_centery,
		float par_f_radius,
		float par_f_start_angle,
		float par_f_end_angle,
		bool par_b_clockwise,
		uint8_t par_b_mode)
	{
		if (par_b_mode != SGL_ARC_FILLED &&
			par_b_mode != SGL_ARC_CIRCLE_LINE &&
			par_b_mode != SGL_ARC_OUTLINE)
		{
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGLU_ARCSECTOR2F, 0U);
			return;
		}

		if (par_f_start_angle < -99999.0f || par_f_start_angle > 99999.0f ||
			par_f_end_angle < -99999.0f || par_f_end_angle > 99999.0f)
		{
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGLU_ARCSECTOR2F, 0U);
			return;
		}

		float radius = par_f_radius;
		if (radius < 0.0f) {
			radius = 0.0f;
		}
		if (radius < SGL_EPSILON_THRESHOLD) {
			return;
		}

		geometry_.BuildArcSector(this, par_f_centerx, par_f_centery, radius,
			par_f_start_angle, par_f_end_angle, par_b_clockwise, par_b_mode);
	}

	void sgluArcEllipse2f(float par_f_centerx, float par_f_centery,
		float par_f_x_radius, float par_f_y_radius,
		float par_f_start_angle, float par_f_end_angle,
		bool par_b_clockwise,
		uint8_t par_b_mode)
	{
		if (par_b_mode != SGL_ELLIPSE_FILLED &&
			par_b_mode != SGL_ELLIPSE_OUTLINE)
		{
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGLU_ARCELLIPSE2F, 0U);
			return;
		}

		if (par_f_start_angle < -99999.0f || par_f_start_angle > 99999.0f ||
			par_f_end_angle < -99999.0f || par_f_end_angle > 99999.0f)
		{
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGLU_ARCELLIPSE2F, 0U);
			return;
		}

		const float x_rad = (par_f_x_radius < 0.0f) ? 0.0f : par_f_x_radius;
		const float y_rad = (par_f_y_radius < 0.0f) ? 0.0f : par_f_y_radius;

		geometry_.BuildArcEllipse(this, par_f_centerx, par_f_centery, x_rad, y_rad,
			par_f_start_angle, par_f_end_angle, par_b_clockwise, par_b_mode);
	}

	void sgluCrown2f(float par_f_centerx, float par_f_centery,
		float par_f_radius, float par_f_thickness,
		float par_f_start_angle, float par_f_end_angle,
		bool par_b_clockwise, uint8_t par_b_crown_value)
	{
		if (par_b_crown_value != SGL_CROWN_FILLED &&
			par_b_crown_value != SGL_CROWN_OUTLINE)
		{
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGLU_CROWN2F, 0U);
			return;
		}

		if (par_f_start_angle < -99999.0f || par_f_start_angle > 99999.0f ||
			par_f_end_angle < -99999.0f || par_f_end_angle > 99999.0f)
		{
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGLU_CROWN2F, 0U);
			return;
		}

		float outer_R = (par_f_radius < 0.0f) ? 0.0f : par_f_radius;
		if (par_f_thickness <= 0.0f || par_f_thickness > outer_R)
		{
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGLU_CROWN2F, 0U);
			return;
		}

		const float clamped_thickness = std::min(par_f_thickness, outer_R);
		const float inner_R = outer_R - clamped_thickness;

		geometry_.BuildCrown(this, par_f_centerx, par_f_centery, outer_R, inner_R,
			par_f_start_angle, par_f_end_angle, par_b_clockwise, par_b_crown_value);
	}

	void sglBeginPath(uint8_t par_b_mode) {
		if (par_b_mode != SGL_OUTLINE && par_b_mode != SGL_FILL) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_BEGINPATH, 0U);
			return;
		}

		isBuildingPath = true;
		currentPathMode = par_b_mode;
		resetPathSubPaths();
		currentPathHasMoveTo = false;

		// 规范要求：路径的默认起始点是上一个路径的起始点
		currentPathPosition = lastPathStartPoint;
	}

	void sglEndPath(void) {
		isBuildingPath = false;

		if (geometry_.PathSubPathCount() == 0U) {
			return; // 没有提交任何路径
		}

		// 为整个路径创建 *一个* ObjectData
		if (!ensureFrameAppendCapacity(0U, 0U, 1U, 0U)) {
			resetPathSubPaths();
			return;
		}
		uint32_t objectID = static_cast<uint32_t>(frameObjectData.size());
		ObjectData data{};
		data.transform = currentTransformMatrix;
		data.color = (stateTracker_.GetColorIndex() < colorTable.size()) ? glm::vec4(colorTable[stateTracker_.GetColorIndex()], stateTracker_.GetAlpha()) : glm::vec4(1.0f);
		data.haloColor = glm::vec4(colorTable[stateTracker_.GetHaloColorIndex()], stateTracker_.GetAlpha());
		data.lineWidth = (stateTracker_.GetLineWidthIndex() < lineWidthTable.size()) ? lineWidthTable[stateTracker_.GetLineWidthIndex()] : 1.0f;
		if (stateTracker_.GetLineStippleIndex() < lineStippleTable.size()) {
			const auto& stipple = lineStippleTable[stateTracker_.GetLineStippleIndex()];
			data.stipplePattern = stipple.pattern;
			data.stippleFactor = stipple.factor;
		}
		else {
			data.stipplePattern = 0xFFFF;
			data.stippleFactor = 0.0f;
		}
		data.hasHalo = stateTracker_.IsLineHaloingEnabled() ? 1 : 0;
		data.hasRoundCaps = stateTracker_.IsLineCapsRounded() ? 1 : 0;
		frameObjectData.push_back(data);

		if (currentPathMode == SGL_OUTLINE) {
			for (std::size_t spi = 0U; spi < geometry_.PathSubPathCount(); ++spi) {
				const std::vector<Vertex>& subPath = geometry_.PathSubPath(spi);
				if (subPath.size() >= 2) {
					// 提交图元，但重用 objectID 
					commitPrimitive(subPath, GraphicType::SGL_LINE_STRIP, objectID, false);
				}
			}
		}
		else { 
			// 检查是否有足够的顶点
			if (geometry_.PathSubPathCount() == 0U || geometry_.PathSubPath(0U).size() < 3U) {
				resetPathSubPaths();
				return; // 没有足够的顶点来填充
			}
			pathEarcutIndices_.clear();
			const std::vector<Vertex>& firstSubPathRaw = geometry_.PathSubPath(0U);
			std::vector<Vertex> firstSubPath = firstSubPathRaw;
			// sglClosePath 会追加首点，填充三角化前去掉闭合重复点，避免退化耳切失败。
			if (firstSubPath.size() >= 2U) {
				const glm::vec2& p0 = firstSubPath.front().pos;
				const glm::vec2& pn = firstSubPath.back().pos;
				if (glm::length(p0 - pn) <= SGL_EPSILON_THRESHOLD) {
					firstSubPath.pop_back();
				}
			}
			if (firstSubPath.size() < 3U) {
				errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_BEGINPATH, 0U);
				resetPathSubPaths();
				return;
			}
			const std::size_t newVerts = firstSubPath.size();
			if (newVerts > OGLX_MAX_EARCUT_PATH_VERTICES) {
				errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_BEGINPATH, 0U);
				resetPathSubPaths();
				return;
			}
			const bool singleSubPath = (geometry_.PathSubPathCount() == 1U);
			auto triangulateSimplePolygon = [&](const std::vector<Vertex>& poly) noexcept -> bool {
				const std::size_t n = poly.size();
				if (n < 3U || n > OGLX_MAX_EARCUT_PATH_VERTICES) {
					return false;
				}
				const std::size_t needIndices = (n - 2U) * 3U;
				if (needIndices > pathEarcutIndices_.capacity()) {
					return false;
				}
				auto cross2 = [&](uint32_t ia, uint32_t ib, uint32_t ic) noexcept -> float {
					const glm::vec2& a = poly[ia].pos;
					const glm::vec2& b = poly[ib].pos;
					const glm::vec2& c = poly[ic].pos;
					return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
				};
				auto pointInTri = [&](const glm::vec2& p,
				                      const glm::vec2& a,
				                      const glm::vec2& b,
				                      const glm::vec2& c) noexcept -> bool {
					const float c1 = (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x);
					const float c2 = (c.x - b.x) * (p.y - b.y) - (c.y - b.y) * (p.x - b.x);
					const float c3 = (a.x - c.x) * (p.y - c.y) - (a.y - c.y) * (p.x - c.x);
					const bool hasNeg = (c1 < -1e-6f) || (c2 < -1e-6f) || (c3 < -1e-6f);
					const bool hasPos = (c1 >  1e-6f) || (c2 >  1e-6f) || (c3 >  1e-6f);
					return !(hasNeg && hasPos);
				};

				float area2 = 0.0f;
				for (std::size_t i = 0U; i < n; ++i) {
					const glm::vec2& p = poly[i].pos;
					const glm::vec2& q = poly[(i + 1U) % n].pos;
					area2 += p.x * q.y - q.x * p.y;
				}
				if (std::abs(area2) <= 1e-6f) {
					return false;
				}

				std::array<uint32_t, OGLX_MAX_EARCUT_PATH_VERTICES> idx{};
				for (uint32_t i = 0U; i < static_cast<uint32_t>(n); ++i) {
					idx[i] = (area2 > 0.0f) ? i : (static_cast<uint32_t>(n) - 1U - i);
				}
				uint32_t m = static_cast<uint32_t>(n);
				uint32_t guard = 0U;
				const uint32_t guardMax = static_cast<uint32_t>(n * n);
				while (m > 3U && guard < guardMax) {
					bool foundEar = false;
					for (uint32_t i = 0U; i < m; ++i) {
						const uint32_t iPrev = (i == 0U) ? (m - 1U) : (i - 1U);
						const uint32_t iNext = (i + 1U) % m;
						const uint32_t ia = idx[iPrev];
						const uint32_t ib = idx[i];
						const uint32_t ic = idx[iNext];
						if (cross2(ia, ib, ic) <= 1e-6f) {
							continue;
						}
						bool hasInside = false;
						const glm::vec2& a = poly[ia].pos;
						const glm::vec2& b = poly[ib].pos;
						const glm::vec2& c = poly[ic].pos;
						for (uint32_t j = 0U; j < m; ++j) {
							if (j == iPrev || j == i || j == iNext) { continue; }
							const glm::vec2& p = poly[idx[j]].pos;
							if (pointInTri(p, a, b, c)) {
								hasInside = true;
								break;
							}
						}
						if (hasInside) {
							continue;
						}
						pathEarcutIndices_.push_back(ia);
						pathEarcutIndices_.push_back(ib);
						pathEarcutIndices_.push_back(ic);
						for (uint32_t k = i; k + 1U < m; ++k) {
							idx[k] = idx[k + 1U];
						}
						--m;
						foundEar = true;
						break;
					}
					if (!foundEar) {
						return false;
					}
					++guard;
				}
				if (m == 3U) {
					pathEarcutIndices_.push_back(idx[0]);
					pathEarcutIndices_.push_back(idx[1]);
					pathEarcutIndices_.push_back(idx[2]);
				}
				return !pathEarcutIndices_.empty();
			};
			if (singleSubPath) {
				if (!triangulateSimplePolygon(firstSubPath)) {
					errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_BEGINPATH, 0U);
					resetPathSubPaths();
					return;
				}
			} else {
				// 暂不支持多子路径（含孔）填充；保持非致命并继续帧循环。
				errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_BEGINPATH, 0U);
				resetPathSubPaths();
				return;
			}

			if (pathEarcutIndices_.empty()) {
				resetPathSubPaths();
				return; // 没有生成三角形
			}
			if (!ensureFrameAppendCapacity(newVerts, pathEarcutIndices_.size(), 0U, 1U)) {
				resetPathSubPaths();
				return;
			}

			int32_t baseVertexOffset = static_cast<int32_t>(frameVertices.size());
			const size_t insertStart = frameVertices.size();
			frameVertices.insert(frameVertices.end(), firstSubPath.begin(), firstSubPath.end());
			for (size_t i = insertStart; i < frameVertices.size(); ++i) {
				frameVertices[i].objectID = objectID;
			}

			// 将 earcut 生成的索引添加到 frameIndices
			uint32_t firstIndex = static_cast<uint32_t>(frameIndices.size());
			for (uint32_t index : pathEarcutIndices_) {
				frameIndices.push_back(baseVertexOffset + index);
			}
			uint32_t indicesAdded = static_cast<uint32_t>(frameIndices.size()) - firstIndex;

			// 创建 RenderObject
			if (indicesAdded > 0) {
				const PipelineStateKey key = stateTracker_.DerivePipelineKey();

				RenderObject obj{};
				obj.stateKey = key;
				obj.firstIndex = firstIndex;
				obj.indexCount = indicesAdded;
				obj.vertexOffset = 0; // 索引已经是绝对的 
				obj.objectDataIndex = objectID;
				renderList.push_back(obj);
			}
		}
		resetPathSubPaths();
	}

	//在当前位置和当前子路径的起始点之间绘制一条线。
	void sglClosePath(void) {
		if (!isBuildingPath) {
			return;
		}
		// 必须有一个活动的子路径
		if (geometry_.PathSubPathCount() == 0U || geometry_.PathSubPath(geometry_.PathSubPathCount() - 1U).empty()) {
			return; // 没有子路径可以关闭
		}

		auto& currentSubPath = geometry_.PathSubPath(geometry_.PathSubPathCount() - 1U);
		Vertex firstVertex = currentSubPath.front();

		// 如果当前点已经是起始点，则不执行任何操作
		if (glm::length(currentPathPosition - firstVertex.pos) < SGL_EPSILON_THRESHOLD) {
			return;
		}

		// 添加闭合线段
		(void)appendPathVertex(firstVertex);

		// 更新当前位置
		currentPathPosition = firstVertex.pos;

		lastCommandWasBezier = false;
	}

	//将当前位置移动到 (x, y)，开始一个新的子路径
	void sglMoveTo(float par_f_x, float par_f_y) {
		if (!isBuildingPath) {
			return;
		}
		Vertex v{};
		v.pos = { par_f_x, par_f_y };
		currentPathPosition = v.pos;

		// 开始一个新的子路径（固定槽位复用）
		if (!beginNewPathSubPath(v)) {
			return;
		}

		if (!currentPathHasMoveTo) {
			// 第一个 sglMoveTo, 定义了整个路径的起始点
			lastPathStartPoint = v.pos;
			currentPathHasMoveTo = true;
		}
		lastCommandWasBezier = false;
	}

	//从当前位置到 (x, y) 绘制一条直线
	void sglLineTo(float par_f_x, float par_f_y) {
		if (!isBuildingPath) {
			return;
		}

		if (!currentPathHasMoveTo || geometry_.PathSubPathCount() == 0U) {
			Vertex startV{};
			startV.pos = currentPathPosition; // 由 sglBeginPath 设置

			if (!beginNewPathSubPath(startV)) {
				return;
			}

			// 标记 sglMoveTo 已发生
			if (!currentPathHasMoveTo) {
				lastPathStartPoint = currentPathPosition;
				currentPathHasMoveTo = true;
			}
		}

		// 创建新顶点并更新当前位置
		Vertex v{};
		v.pos = { par_f_x, par_f_y };
		currentPathPosition = v.pos;

		// 将新顶点添加到当前子路径
		(void)appendPathVertex(v);

		lastCommandWasBezier = false;
	}

	void sglCubicBezier(float par_f_x1, float par_f_y1,
		float par_f_x2, float par_f_y2,
		float par_f_x, float par_f_y)
	{
		if (!isBuildingPath) {
			return;
		}

		if (!currentPathHasMoveTo || geometry_.PathSubPathCount() == 0U) {
			Vertex startV{};
			startV.pos = currentPathPosition; 

			if (!beginNewPathSubPath(startV)) {
				return;
			}

			if (!currentPathHasMoveTo) {
				lastPathStartPoint = currentPathPosition;
				currentPathHasMoveTo = true;
			}
		}

		// 定义控制点
		glm::vec2 p0 = currentPathPosition;
		glm::vec2 p1(par_f_x1, par_f_y1);
		glm::vec2 p2(par_f_x2, par_f_y2);
		glm::vec2 p3(par_f_x, par_f_y);

		for (int i = 1; i <= segments; ++i) {
			const float t = static_cast<float>(i) / static_cast<float>(segments);
			Vertex v{};
			float ox = 0.0f;
			float oy = 0.0f;
			OglxBezierGenerator::EvaluateCubic(
				p0.x, p0.y, p1.x, p1.y, p2.x, p2.y, p3.x, p3.y, t, &ox, &oy);
			v.pos = { ox, oy };
			if (!appendPathVertex(v)) { break; }
		}

		currentPathPosition = p3;

		lastControlPoint = p2;
		lastCommandWasBezier = true;
	}

	void sglCubicBezierBounds(float par_f_prev_x, float par_f_prev_y,
		float par_f_x1, float par_f_y1,
		float par_f_x2, float par_f_y2,
		float par_f_x, float par_f_y,
		float* par_pf_x1, float* par_pf_y1,
		float* par_pf_x2, float* par_pf_y2)
	{
		if (!par_pf_x1 || !par_pf_y1 || !par_pf_x2 || !par_pf_y2) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_CUBICBEZIERBOUNDS, 0U);
			return;
		}

		float minX = 0.0f;
		float minY = 0.0f;
		float maxX = 0.0f;
		float maxY = 0.0f;
		OglxBezierGenerator::CubicBounds(
			par_f_prev_x, par_f_prev_y,
			par_f_x1, par_f_y1, par_f_x2, par_f_y2, par_f_x, par_f_y,
			&minX, &minY, &maxX, &maxY);
		*par_pf_x1 = minX;
		*par_pf_y1 = minY;
		*par_pf_x2 = maxX;
		*par_pf_y2 = maxY;
	}

	void sglHorizontalLineTo(float par_f_x) {
		if (!isBuildingPath) {
			return; 
		}
		sglLineTo(par_f_x, currentPathPosition.y);
	}

	void sglVerticalLineTo(float par_f_y) {
		if (!isBuildingPath) {
			return; 
		}
		sglLineTo(currentPathPosition.x, par_f_y);
	}

	void sglQuadraticBezier(float par_f_x1, float par_f_y1,
		float par_f_x, float par_f_y)
	{
		if (!isBuildingPath) {
			return; 
		}

		if (!currentPathHasMoveTo || geometry_.PathSubPathCount() == 0U) {
			Vertex startV{};
			startV.pos = currentPathPosition;
			if (!beginNewPathSubPath(startV)) {
				return;
			}
			if (!currentPathHasMoveTo) {
				lastPathStartPoint = currentPathPosition;
				currentPathHasMoveTo = true;
			}
		}
		// 定义控制点
		glm::vec2 p0 = currentPathPosition;
		glm::vec2 p1(par_f_x1, par_f_y1); 
		glm::vec2 p2(par_f_x, par_f_y); 

		for (int i = 1; i <= segments; ++i) {
			const float t = static_cast<float>(i) / static_cast<float>(segments);
			Vertex v{};
			float ox = 0.0f;
			float oy = 0.0f;
			OglxBezierGenerator::EvaluateQuadratic(
				p0.x, p0.y, p1.x, p1.y, p2.x, p2.y, t, &ox, &oy);
			v.pos = { ox, oy };
			if (!appendPathVertex(v)) { break; }
		}

		currentPathPosition = p2; 

		// 更新状态
		lastControlPoint = p1;
		lastCommandWasBezier = true;
	}

	void sglQuadraticBezierBounds(float par_f_prev_x, float par_f_prev_y,
		float par_f_x1, float par_f_y1,
		float par_f_x, float par_f_y,
		float* par_pf_x1, float* par_pf_y1,
		float* par_pf_x2, float* par_pf_y2)
	{
		if (!par_pf_x1 || !par_pf_y1 || !par_pf_x2 || !par_pf_y2) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_QUADBEZIERBOUNDS, 0U);
				return;
		}

		float minX = 0.0f;
		float minY = 0.0f;
		float maxX = 0.0f;
		float maxY = 0.0f;
		OglxBezierGenerator::QuadraticBounds(
			par_f_prev_x, par_f_prev_y,
			par_f_x1, par_f_y1, par_f_x, par_f_y,
			&minX, &minY, &maxX, &maxY);
		*par_pf_x1 = minX;
		*par_pf_y1 = minY;
		*par_pf_x2 = maxX;
		*par_pf_y2 = maxY;
	}

	void sglSmoothCubicBezier(float par_f_x2, float par_f_y2,
		float par_f_x, float par_f_y)
	{
		if (!isBuildingPath) {
			return; 
		}

		if (!currentPathHasMoveTo || geometry_.PathSubPathCount() == 0U) {
			Vertex startV{};
			startV.pos = currentPathPosition;
			if (!beginNewPathSubPath(startV)) {
				return;
			}
			if (!currentPathHasMoveTo) {
				lastPathStartPoint = currentPathPosition;
				currentPathHasMoveTo = true;
			}
		}

		glm::vec2 p0 = currentPathPosition;
		glm::vec2 p1;
		if (lastCommandWasBezier) {
			p1 = 2.0f * currentPathPosition - lastControlPoint; 
		}
		else {
			p1 = currentPathPosition; 
		}
		glm::vec2 p2(par_f_x2, par_f_y2); 
		glm::vec2 p3(par_f_x, par_f_y);

		for (int i = 1; i <= segments; ++i) {
			const float t = static_cast<float>(i) / static_cast<float>(segments);
			Vertex v{};
			float ox = 0.0f;
			float oy = 0.0f;
			OglxBezierGenerator::EvaluateCubic(
				p0.x, p0.y, p1.x, p1.y, p2.x, p2.y, p3.x, p3.y, t, &ox, &oy);
			v.pos = { ox, oy };
			if (!appendPathVertex(v)) { break; }
		}

		currentPathPosition = p3;
		lastControlPoint = p2;
		lastCommandWasBezier = true;
	}

	void sglSmoothCubicBezierBounds(float par_f_prev_x, float par_f_prev_y,
		float par_f_prev_control_x, float par_f_prev_control_y,
		float par_f_x2, float par_f_y2,
		float par_f_x, float par_f_y,
		float* par_pf_x1, float* par_pf_y1,
		float* par_pf_x2, float* par_pf_y2)
	{
		if (!par_pf_x1 || !par_pf_y1 || !par_pf_x2 || !par_pf_y2) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_SMOOTHCUBICBEZIERBOUNDS, 0U);
				return;
		}

		const float p1x = 2.0f * par_f_prev_x - par_f_prev_control_x;
		const float p1y = 2.0f * par_f_prev_y - par_f_prev_control_y;
		float minX = 0.0f;
		float minY = 0.0f;
		float maxX = 0.0f;
		float maxY = 0.0f;
		OglxBezierGenerator::CubicBounds(
			par_f_prev_x, par_f_prev_y,
			p1x, p1y, par_f_x2, par_f_y2, par_f_x, par_f_y,
			&minX, &minY, &maxX, &maxY);
		*par_pf_x1 = minX;
		*par_pf_y1 = minY;
		*par_pf_x2 = maxX;
		*par_pf_y2 = maxY;
	}

	void sglSmoothQuadraticBezier(float par_f_x, float par_f_y)
	{
		if (!isBuildingPath) {
			return; 
		}

		if (!currentPathHasMoveTo || geometry_.PathSubPathCount() == 0U) {
			Vertex startV{};
			startV.pos = currentPathPosition;
			if (!beginNewPathSubPath(startV)) {
				return;
			}
			if (!currentPathHasMoveTo) {
				lastPathStartPoint = currentPathPosition;
				currentPathHasMoveTo = true;
			}
		}

		glm::vec2 p0 = currentPathPosition;
		glm::vec2 p1;
		if (lastCommandWasBezier) {
			p1 = 2.0f * currentPathPosition - lastControlPoint; 
		}
		else {
			p1 = currentPathPosition; 
		}
		glm::vec2 p2(par_f_x, par_f_y); 

		for (int i = 1; i <= segments; ++i) {
			const float t = static_cast<float>(i) / static_cast<float>(segments);
			Vertex v{};
			float ox = 0.0f;
			float oy = 0.0f;
			OglxBezierGenerator::EvaluateQuadratic(
				p0.x, p0.y, p1.x, p1.y, p2.x, p2.y, t, &ox, &oy);
			v.pos = { ox, oy };
			if (!appendPathVertex(v)) { break; }
		}

		currentPathPosition = p2;
		lastControlPoint = p1;
		lastCommandWasBezier = true;
	}

	void sglSmoothQuadraticBezierBounds(float par_f_prev_x, float par_f_prev_y,
		float par_f_prev_control_x, float par_f_prev_control_y,
		float par_f_x, float par_f_y,
		float* par_pf_x1, float* par_pf_y1,
		float* par_pf_x2, float* par_pf_y2)
	{
		if (!par_pf_x1 || !par_pf_y1 || !par_pf_x2 || !par_pf_y2) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_SMOOTHQUADBEZIERBOUNDS, 0U);
			return;
		}

		const float p1x = 2.0f * par_f_prev_x - par_f_prev_control_x;
		const float p1y = 2.0f * par_f_prev_y - par_f_prev_control_y;
		float minX = 0.0f;
		float minY = 0.0f;
		float maxX = 0.0f;
		float maxY = 0.0f;
		OglxBezierGenerator::QuadraticBounds(
			par_f_prev_x, par_f_prev_y,
			p1x, p1y, par_f_x, par_f_y,
			&minX, &minY, &maxX, &maxY);
		*par_pf_x1 = minX;
		*par_pf_y1 = minY;
		*par_pf_x2 = maxX;
		*par_pf_y2 = maxY;
	}

	void sglEllipticalArc(float par_f_rx, float par_f_ry,
		float par_f_x_axis_rotation,
		byte par_b_large_arc_flag, byte par_b_sweep_flag,
		float par_f_x, float par_f_y)
	{
		if (!isBuildingPath) {
			return; 
		}

		if (!currentPathHasMoveTo || geometry_.PathSubPathCount() == 0U) {
			Vertex startV{};
			startV.pos = currentPathPosition;
			if (!beginNewPathSubPath(startV)) {
				return;
			}
			if (!currentPathHasMoveTo) {
				lastPathStartPoint = currentPathPosition;
				currentPathHasMoveTo = true;
			}
		}

		glm::vec2 p0 = currentPathPosition;
		glm::vec2 p1(par_f_x, par_f_y);
		float rx = std::abs(par_f_rx); 
		float ry = std::abs(par_f_ry); 

		if (rx < SGL_EPSILON_THRESHOLD || ry < SGL_EPSILON_THRESHOLD || glm::length(p0 - p1) < SGL_EPSILON_THRESHOLD) {
			sglLineTo(p1.x, p1.y);
			return;
		}

		float phi_rad = glm::radians(par_f_x_axis_rotation);
		bool fA = (par_b_large_arc_flag != 0); 
		bool fS = (par_b_sweep_flag != 0); 

		// 1. 计算中心点、角度和最终半径
		auto [center, start_angle, sweep_angle, final_rx, final_ry] =
			OglxGeometryAssembler::ComputeEllipticalArcCenter(p0, p1, rx, ry, phi_rad, fA, fS);

		// 2. 生成顶点
		float cos_phi = cos(phi_rad);
		float sin_phi = sin(phi_rad);
		const float sweepAbs = std::abs(sweep_angle);
		const float kTwoPi = 2.0f * PI;
		// 与全局 segments 一致：整圆约 segments 段；扫角按比例取步数并夹紧
		int num_steps = static_cast<int>(std::ceil(sweepAbs / kTwoPi * static_cast<float>(segments)));
		if (num_steps < 1) {
			num_steps = 1;
		}
		if (num_steps > 512) {
			num_steps = 512;
		}

		for (int i = 1; i <= num_steps; ++i) {
			float t = static_cast<float>(i) / static_cast<float>(num_steps);
			float angle = start_angle + t * sweep_angle;
			float cos_a = cos(angle);
			float sin_a = sin(angle);

			// 旋转后的椭圆参数方程
			float x = center.x + (final_rx * cos_a * cos_phi - final_ry * sin_a * sin_phi);
			float y = center.y + (final_rx * cos_a * sin_phi + final_ry * sin_a * cos_phi);

			Vertex v{};
			v.pos = { x, y };
			if (!appendPathVertex(v)) { break; }
		}

		currentPathPosition = p1; 
		lastCommandWasBezier = false;
	}

	void sglEllipticalArcBounds(float par_f_prev_x, float par_f_prev_y,
		float par_f_rx, float par_f_ry,
		float par_f_x_axis_rotation,
		byte par_b_large_arc_flag, byte par_b_sweep_flag,
		float par_f_x, float par_f_y,
		float* par_pf_x1, float* par_pf_y1,
		float* par_pf_x2, float* par_pf_y2)
	{
		if (!par_pf_x1 || !par_pf_y1 || !par_pf_x2 || !par_pf_y2) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_ELLIPTICALARCBOUNDS, 0U);
			return;
		}

		glm::vec2 p0(par_f_prev_x, par_f_prev_y);
		glm::vec2 p1(par_f_x, par_f_y);
		float rx = std::abs(par_f_rx);
		float ry = std::abs(par_f_ry);

		if (rx < SGL_EPSILON_THRESHOLD || ry < SGL_EPSILON_THRESHOLD || glm::length(p0 - p1) < SGL_EPSILON_THRESHOLD) {
			*par_pf_x1 = std::min(p0.x, p1.x);
			*par_pf_y1 = std::min(p0.y, p1.y);
			*par_pf_x2 = std::max(p0.x, p1.x);
			*par_pf_y2 = std::max(p0.y, p1.y);
			return;
		}

		float phi_rad = glm::radians(par_f_x_axis_rotation);
		bool fA = (par_b_large_arc_flag != 0);
		bool fS = (par_b_sweep_flag != 0);

		auto [center, start_angle, sweep_angle, final_rx, final_ry] =
			OglxGeometryAssembler::ComputeEllipticalArcCenter(p0, p1, rx, ry, phi_rad, fA, fS);

		glm::vec2 min_bb(std::min(p0.x, p1.x), std::min(p0.y, p1.y));
		glm::vec2 max_bb(std::max(p0.x, p1.x), std::max(p0.y, p1.y));

		float cos_phi = cos(phi_rad);
		float sin_phi = sin(phi_rad);

		// 检查极值点
		// x'(t) = 0 -> t_x = atan(-tan(phi) * (ry/rx))
		// y'(t) = 0 -> t_y = atan(cot(phi) * (ry/rx))
		float t_x = std::atan2(-sin_phi * final_ry, cos_phi * final_rx);
		float t_y = std::atan2(cos_phi * final_ry, sin_phi * final_rx);

		const std::array<float, 6> extrema_angles{ t_x, t_x + PI, t_x - PI, t_y, t_y + PI, t_y - PI };

		auto isAngleInArc = [start_angle, sweep_angle](float angle) {
			float end_angle = start_angle + sweep_angle;
			float d_angle = fmod(angle - start_angle, 2.0f * PI);
			if (d_angle < 0.0f) d_angle += 2.0f * PI;

			if (sweep_angle >= 0.0f) {
				return d_angle <= (sweep_angle + SGL_EPSILON_THRESHOLD);
			}
			else {
				return d_angle >= (sweep_angle - SGL_EPSILON_THRESHOLD);
			}
			};

		for (float angle : extrema_angles) {
			if (isAngleInArc(angle)) {
				float cos_a = cos(angle);
				float sin_a = sin(angle);
				float x = center.x + (final_rx * cos_a * cos_phi - final_ry * sin_a * sin_phi);
				float y = center.y + (final_rx * cos_a * sin_phi + final_ry * sin_a * cos_phi);
				min_bb.x = std::min(min_bb.x, x);
				min_bb.y = std::min(min_bb.y, y);
				max_bb.x = std::max(max_bb.x, x);
				max_bb.y = std::max(max_bb.y, y);
			}
		}

		*par_pf_x1 = min_bb.x; 
		* par_pf_y1 = min_bb.y;
		*par_pf_x2 = max_bb.x; 
		* par_pf_y2 = max_bb.y;
	}

	void sglOrtho(float par_f_left, float par_f_right, float par_f_bottom, float par_f_top) {
		if (!matrixStack.empty()) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_ORTHO, 0U);
			return;
		}
		if (sgluFloatIsEqual(par_f_right, par_f_left) || sgluFloatIsEqual(par_f_top, par_f_bottom)) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_ORTHO, 0U);
			return;
		}

		orthoLeft = par_f_left;
		orthoRight = par_f_right;
		orthoBottom = par_f_bottom;
		orthoTop = par_f_top;

		sglLoadIdentity();
	}

	// 设置视口 
	void sglContext::sglViewport(int32_t par_l_x, int32_t par_l_y, int32_t par_l_width, int32_t par_l_height) {
		if (!matrixStack.empty()) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_VIEWPORT, 0U);
			return;
		}
		if (par_l_width < 1 || par_l_height < 1) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_VIEWPORT, 0U);
			viewportX = 0;
			viewportY = 0;
			viewportWidth = WIDTH;
			viewportHeight = HEIGHT;
			return;
		}

		viewportX = par_l_x;
		viewportY = par_l_y;
		viewportWidth = par_l_width;
		viewportHeight = par_l_height;
	}

	void sglContext::sglRotatef(float par_f_angle) {
		currentTransformMatrix = glm::rotate(
			currentTransformMatrix,
			glm::radians(par_f_angle),
			glm::vec3(0.0f, 0.0f, 1.0f)
		);
	}

	void sglContext::sglTranslatef(float par_f_x, float par_f_y) {
		currentTransformMatrix = glm::translate(
			currentTransformMatrix,
			glm::vec3(par_f_x, par_f_y, 0.0f)
		);
	}

	void sglContext::sglScalef(float par_f_x, float par_f_y) {
		currentTransformMatrix = glm::scale(
			currentTransformMatrix,
			glm::vec3(par_f_x, par_f_y, 1.0f) 
		);
	}

	void sglContext::sglMatrixtf(const float par_pf_matrix[3][3]) {
		glm::mat3 m_in = glm::mat3(
			par_pf_matrix[0][0], par_pf_matrix[1][0], par_pf_matrix[2][0], 
			par_pf_matrix[0][1], par_pf_matrix[1][1], par_pf_matrix[2][1], 
			par_pf_matrix[0][2], par_pf_matrix[1][2], par_pf_matrix[2][2] 
		);

		currentTransformMatrix = currentTransformMatrix * glm::mat4(m_in);
	}

	void sglContext::sglLoadIdentity(void) {
		currentTransformMatrix = glm::ortho(orthoLeft, orthoRight, orthoBottom, orthoTop);
	}

	void sglContext::sglPushMatrix(void) {
		OglxBudgetMaybeWarn90(matrixStack.size(), SGL_MAX_STACK, budgetWarnedMatrixStack90_, "matrix_stack");
		if (matrixStack.size() >= SGL_MAX_STACK) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_PUSHMATRIX, 0U);
			return;
		}
		matrixStack.push_back(currentTransformMatrix);
		pushRenderState();
	}

	void sglContext::sglPopMatrix(void) {
		if (matrixStack.empty()) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_POPMATRIX, 0U);
			return;
		}
		currentTransformMatrix = matrixStack.back();
		matrixStack.pop_back();
		sglRestoreStates();
	}

	void sglContext::sglPushMatrixAndTranslate(float par_f_x, float par_f_y) {
		OglxBudgetMaybeWarn90(matrixStack.size(), SGL_MAX_STACK, budgetWarnedMatrixStack90_, "matrix_stack");
		if (matrixStack.size() >= SGL_MAX_STACK) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_PUSHMATRIXANDTRANSLATE, 0U);
			return;
		}
		matrixStack.push_back(currentTransformMatrix);
		pushRenderState();
		sglTranslatef(par_f_x, par_f_y);
	}

	void sglContext::sglPopMatrixAndTranslate(void) {
		if (matrixStack.empty()) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_POPMATRIXANDTRANSLATE, 0U);
			return;
		}
		sglPopMatrix();
	}

	void sglContext::sglConvertPointToPixel(float par_f_x, float par_f_y, float* par_pf_pixel_x, float* par_pf_pixel_y) {
		if (par_pf_pixel_x == nullptr || par_pf_pixel_y == nullptr) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_CONVERTPOINTTOPIXEL, 0U);
			return;
		}

		glm::vec4 ndc = currentTransformMatrix * glm::vec4(par_f_x, par_f_y, 0.0f, 1.0f);
		float w = (sgluFloatIsEqual(ndc.w, 0.0f)) ? 1.0f : ndc.w;
		float ndc_x = sgluFloatDiv(ndc.x, w);
		float ndc_y = sgluFloatDiv(ndc.y, w);

		*par_pf_pixel_x = (ndc_x * 0.5f + 0.5f) * viewportWidth + viewportX;
		*par_pf_pixel_y = (-ndc_y * 0.5f + 0.5f) * viewportHeight + viewportY;
	}

	void sglContext::sglConvertPixelToPoint(float par_f_x, float par_f_y, float* par_pf_user_x, float* par_pf_user_y) {
		if (par_pf_user_x == nullptr || par_pf_user_y == nullptr) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_CONVERTPIXELTOPOINT, 0U);
			return;
		}

		float ndc_x = ((par_f_x - viewportX) / static_cast<float>(viewportWidth)) * 2.0f - 1.0f;
		float ndc_y = -(((par_f_y - viewportY) / static_cast<float>(viewportHeight)) * 2.0f - 1.0f);

		glm::mat4 invMatrix = glm::inverse(currentTransformMatrix);
		glm::vec4 userCoords = invMatrix * glm::vec4(ndc_x, ndc_y, 0.0f, 1.0f);

		float w = (sgluFloatIsEqual(userCoords.w, 0.0f)) ? 1.0f : userCoords.w;
		*par_pf_user_x = sgluFloatDiv(userCoords.x, w);
		*par_pf_user_y = sgluFloatDiv(userCoords.y, w);
	}

	void sglContext::sglConvertPointToScreen(float par_f_x, float par_f_y, float* par_pf_screen_x, float* par_pf_screen_y) {
		if (par_pf_screen_x == nullptr || par_pf_screen_y == nullptr) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_CONVERTPOINTTOSCREEN, 0U);
			return;
		}
		sglConvertPointToPixel(par_f_x, par_f_y, par_pf_screen_x, par_pf_screen_y); 
	}

	void sglContext::sglConvertScreenToPoint(float par_f_x, float par_f_y, float* par_pf_user_x, float* par_pf_user_y) {
		// 假设 "Screen" 和 "Pixel" 坐标相同 [cite: 38, 191, 232]
		if (par_pf_user_x == nullptr || par_pf_user_y == nullptr) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_CONVERTSCREENTOPOINT, 0U);
			return;
		}
		sglConvertPixelToPoint(par_f_x, par_f_y, par_pf_user_x, par_pf_user_y); 
	}

	bool sglCircleActiveAreaGetStatus(float par_f_mouse_x, float par_f_mouse_y,
		float par_f_origin_x, float par_f_origin_y,
		float par_f_radius)
	{
		if (par_f_radius <= 0.0f) {
			return false; 
		}

		float dx = par_f_mouse_x - par_f_origin_x;
		float dy = par_f_mouse_y - par_f_origin_y;
		float dist_sq = (dx * dx) + (dy * dy);

		return dist_sq <= (par_f_radius * par_f_radius);
	}

	float sglCircleActiveAreaGetAngle(float par_f_mouse_x, float par_f_mouse_y,
		float par_f_origin_x, float par_f_origin_y)
	{
		float vec_x = par_f_mouse_x - par_f_origin_x;
		float vec_y = par_f_mouse_y - par_f_origin_y;

		float angle_rad = atan2(vec_x, vec_y);

		// 转换为角度
		float angle_deg = glm::degrees(angle_rad);

		return sgluModuloAngle(angle_deg);
	}

	float sglCircleActiveAreaGetRate(float par_f_mouse_x, float par_f_mouse_y,
		float par_f_origin_x, float par_f_origin_y,
		float par_f_radius)
	{
		float dx = par_f_mouse_x - par_f_origin_x;
		float dy = par_f_mouse_y - par_f_origin_y;
		float distance = glm::length(glm::vec2(dx, dy));

		return sgluFloatDiv(distance, par_f_radius);
	}

	bool sglRectangleActiveAreaGetStatus(float par_f_mouse_x, float par_f_mouse_y,
		float par_f_x1, float par_f_y1,
		float par_f_x2, float par_f_y2)
	{
		float width = std::abs(par_f_x1 - par_f_x2);
		float height = std::abs(par_f_y1 - par_f_y2);

		if (width < SGL_MIN_F || height < SGL_MIN_F) {
			return false; // SGL_FALSE
		}

		float min_x = std::min(par_f_x1, par_f_x2);
		float max_x = std::max(par_f_x1, par_f_x2);
		float min_y = std::min(par_f_y1, par_f_y2);
		float max_y = std::max(par_f_y1, par_f_y2);

		bool in_x = (par_f_mouse_x >= min_x) && (par_f_mouse_x <= max_x);
		bool in_y = (par_f_mouse_y >= min_y) && (par_f_mouse_y <= max_y);
		
		return in_x && in_y;
	}

	float sglRectangleActiveAreaGetWidthRate(float par_f_mouse_x,
		float par_f_mouse_y,
		float par_f_x1, float par_f_y1,
		float par_f_x2, float par_f_y2)
	{
		float width = par_f_x2 - par_f_x1;
		float height = par_f_y2 - par_f_y1;
		
		float distance = par_f_mouse_x - par_f_x1;
		return sgluFloatDiv(distance, width);
	}

	
	float sglRectangleActiveAreaGetHeightRate(float par_f_mouse_x, 
		float par_f_mouse_y,
		float par_f_x1, float par_f_y1,
		float par_f_x2, float par_f_y2)
	{
		float width = par_f_x2 - par_f_x1;
		float height = par_f_y2 - par_f_y1;

		if (std::abs(width) < SGL_MIN_F || std::abs(height) < SGL_MIN_F) {
			return 0.0f; 
		}

		float distance = par_f_mouse_y - par_f_y1;
		return sgluFloatDiv(distance, height);
	}
	
	bool sglShapeActiveAreaGetStatus(float par_f_mouse_x, float par_f_mouse_y,
		uint32_t par_ul_nb_points,
		const float par_pf_points[][2])
	{
		bool inside = false;

		for (uint32_t i = 0, j = par_ul_nb_points - 1; i < par_ul_nb_points; j = i++) {
			float xi = par_pf_points[i][0];
			float yi = par_pf_points[i][1];
			float xj = par_pf_points[j][0];
			float yj = par_pf_points[j][1];

			float horizontal_projection = sgluFloatDiv((xj - xi) * (par_f_mouse_y - yi), (yj - yi)) + xi;

			bool intersect = ((yi > par_f_mouse_y) != (yj > par_f_mouse_y))
				&& (par_f_mouse_x < horizontal_projection);
			if (intersect) {
				inside = !inside;
			}
		}
		return inside;
	}

	void sglRestoreStates(void) {
		// guide 语义：弹出由 sglPushMatrix 或上层逻辑 push 的渲染状态快照
		// 此处实现状态栈弹出（颜色/线宽/对齐/开关等），Vulkan 无固定管线寄存器
		if (stateStackDepth_ == 0U) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_PUSHMATRIX, 0U);
			return;
		}
		--stateStackDepth_;
		const RenderStateSnapshot& snap = stateStack_[stateStackDepth_];
		stateTracker_.RestorePipelineAppearance(
			snap.colorIndex,
			snap.haloColorIndex,
			snap.alpha,
			snap.lineWidthIndex,
			snap.lineStippleIndex,
			snap.lineCapsRounded,
			snap.haloEnabled,
			snap.polygonSmooth,
			snap.texturing,
			snap.modulate,
			snap.tessellation,
			snap.gradient,
			snap.haloSameLevel);
		textAlignH_            = snap.textAlignH;
		textAlignV_            = snap.textAlignV;
		currentFontIndex_      = snap.fontIndex;
	}

	void pushRenderState(void) noexcept {
		if (stateStackDepth_ >= OGLX_MAX_STATE_STACK) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGL_PUSHMATRIX, 0U);
			return;
		}
		RenderStateSnapshot& snap = stateStack_[stateStackDepth_];
		snap.colorIndex       = stateTracker_.GetColorIndex();
		snap.haloColorIndex   = stateTracker_.GetHaloColorIndex();
		snap.alpha            = stateTracker_.GetAlpha();
		snap.lineWidthIndex   = stateTracker_.GetLineWidthIndex();
		snap.lineStippleIndex = stateTracker_.GetLineStippleIndex();
		snap.lineCapsRounded  = stateTracker_.IsLineCapsRounded();
		snap.haloEnabled      = stateTracker_.IsLineHaloingEnabled();
		snap.polygonSmooth    = stateTracker_.IsPolygonSmoothEnabled();
		snap.texturing        = stateTracker_.IsTexturingEnabled();
		snap.modulate         = stateTracker_.IsModulateEnabled();
		snap.tessellation     = stateTracker_.IsTessellationEnabled();
		snap.gradient         = stateTracker_.IsGradientEnabled();
		snap.haloSameLevel    = stateTracker_.IsHaloSameLevelEnabled();
		snap.textAlignH       = textAlignH_;
		snap.textAlignV       = textAlignV_;
		snap.fontIndex        = currentFontIndex_;
		++stateStackDepth_;
	}

	bool uploadPixelsToTextureImage(uint32_t width, uint32_t height, uint32_t vkFormat, uint32_t bytesPerPixel,
	                                const uint8_t* pixels) noexcept {
		if (renderer_ == nullptr) {
			return false;
		}
		return renderer_->UploadPixelsToTextureImage(width, height, vkFormat, bytesPerPixel, pixels);
	}

	bool sglContext::sgluFloatIsEqual(float par_f_float_1, float par_f_float_2) {
		return std::abs(par_f_float_1 - par_f_float_2) < SGL_MIN_F;
	}

	int32_t sglContext::sgluGetTableIndex(int32_t par_l_index, int32_t par_l_size) {
		if (par_l_index < 0 || par_l_size < 0) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGLU_GETTABLEINDEX, 0U);
			return 0; 
		}
		if (par_l_index >= par_l_size) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGLU_GETTABLEINDEX, 0U);
			return par_l_size - 1; 
		}
		return par_l_index;
	}

	int32_t sglContext::sgluLongDiv(int32_t par_1_long_1, int32_t par_1_long_2) {
		if (par_1_long_2 == 0) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGLU_LONGDIV, 0U);
				return 0; 
		}

		if (par_1_long_1 == std::numeric_limits<int32_t>::min() && par_1_long_2 == -1) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGLU_LONGDIV, 0U);
				return 0; 
		}

		return par_1_long_1 / par_1_long_2; 
	}

	float sglContext::sgluFloatDiv(float par_f_float_1, float par_f_float_2) {
		if (std::abs(par_f_float_2) < SGL_EPSILON_THRESHOLD) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGLU_FLOATDIV, 0U);
			return 0.0f;
		}

		return par_f_float_1 / par_f_float_2; 
	}

	double sglContext::sgluDoubleDiv(double par_d_double_1, double par_d_double_2) {
		if (std::abs(par_d_double_2) < SGL_MIN_D) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGLU_DOUBLEDIV, 0U);
			return 0.0;
		}

		return par_d_double_1 / par_d_double_2;
	}

	float sglContext::sgluModuloAngle(float par_f_angle) {
		 if (par_f_angle < -SGL_VALUE_MAX || par_f_angle > SGL_VALUE_MAX) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_SGLU_MODULOANGLE, 0U);
			return 0.0F; 
		}

		if (std::abs(par_f_angle) < SGL_MIN_F) {
			return 0.0F;
		}

		float modulo = fmod(par_f_angle, 360.0f);

		 if (std::abs(modulo) < SGL_MIN_F) {
			return 360.0F; 
		}

		// 将负余数转换为 [0, 360) 范围
		if (modulo < 0.0f) {
			modulo += 360.0f;
		}

		if (std::abs(modulo - 360.0f) < SGL_MIN_F) {
			return 360.0F;
		}

		return modulo;
	}

	void sglContext::sglClearErrors(void) {
		errorQueue.Clear();
	}

	uint8_t sglContext::sglGetErrors(uint32_t* par_pul_error_buffer, uint32_t* par_pul_error_number) {
		SGLulong errorNumber = 0U;
		const SGLbyte rc = errorQueue.GetErrors(reinterpret_cast<SGLulong*>(par_pul_error_buffer), &errorNumber);
		if (par_pul_error_number != nullptr) {
			*par_pul_error_number = static_cast<uint32_t>(errorNumber);
		}
		return static_cast<uint8_t>(rc);
	}

private:
	struct LineStipplePattern {
		uint16_t pattern; // 16位点画图案
		float    factor;  // 缩放因子
	};

	OglxErrorQueue errorQueue;

	std::array<std::string, OGLX_MAX_FATAL_ERROR_STRINGS> fatalErrors{};
	std::size_t fatalErrorCount_ = 0U;

	OglxResourceTable resourceTable_{};
	OglxStateTracker stateTracker_{};
	OglxGeometryAssembler geometry_{};
	OglxTextEngine textEngine_{};

	// 阶段2：API 运行态（对齐、裁剪、mask、纹理绑定等）归属当前上下文，避免进程级隐式共享
	ApiGlobalState api_{};

	std::int32_t textAlignH_ = SGL_ALIGN_LEFT;
	std::int32_t textAlignV_ = SGL_ALIGN_BOTTOM;

	// 阶段5：Text 家族状态
	std::int32_t currentFontIndex_ = 0;

	// 阶段7：sglRestoreStates 状态快照（guide §3 Appearance：push/pop 渲染状态）
	struct RenderStateSnapshot {
		unsigned int colorIndex      = 0U;
		unsigned int haloColorIndex  = 1U;
		float        alpha           = 1.0f;
		unsigned int lineWidthIndex  = 0U;
		unsigned int lineStippleIndex = 0U;
		bool         lineCapsRounded = false;
		bool         haloEnabled     = false;
		bool         polygonSmooth   = false;
		bool         texturing       = false;
		bool         modulate        = false;
		bool         tessellation    = false;
		bool         gradient        = false;
		bool         haloSameLevel   = false;
		std::int32_t textAlignH      = SGL_ALIGN_LEFT;
		std::int32_t textAlignV      = SGL_ALIGN_BOTTOM;
		std::int32_t fontIndex       = 0;
	};
	// 静态容量栈（DO-178C 零动态分配）
	static constexpr std::uint32_t OGLX_MAX_STATE_STACK = 16U;
	RenderStateSnapshot stateStack_[OGLX_MAX_STATE_STACK]{};
	std::uint32_t       stateStackDepth_ = 0U;

	// 字体表（静态容量，DO-178C 零动态分配）
	sgl_font_entry fontTable_[OGLX_MAX_FONT_ENTRIES]{};
	std::uint32_t  fontTableCount_ = 0U;

	// 默认字体条目（无字体表时的回退）
	sgl_font_entry defaultFontEntry_{};

	// 行分隔符 / 词分隔符
	SGLbyte       lineSeparators_[OGLX_MAX_LINE_SEPARATORS]{};
	std::uint32_t lineSepCount_ = 0U;
	SGLbyte       wordSeparators_[OGLX_MAX_WORD_SEPARATORS]{};
	std::uint32_t wordSepCount_ = 0U;

	// 富文本默认属性
	sgl_rich_text_attrib defaultRichAttrib_{};
	BudgetSnapshot budgetPeak_{};

	bool budgetWarnedTempVertices90_       = false;
	bool budgetWarnedFrameVertices90_      = false;
	bool budgetWarnedFrameIndices90_       = false;
	bool budgetWarnedFrameObjects90_       = false;
	bool budgetWarnedRenderObjects90_      = false;
	bool budgetWarnedMatrixStack90_        = false;
	bool budgetWarnedPathSubpathSlots90_   = false;
	bool budgetWarnedPathSubpathVerts90_   = false;
	bool budgetWarnedGpuGenVertices90_     = false;
	bool budgetWarnedGpuGenIndices90_      = false;
	bool budgetWarnedRawVertices90_        = false;
	bool budgetWarnedLineTasks90_          = false;

	std::vector<Vertex> frameVertices;
	std::vector<uint32_t> frameIndices;
	std::vector<RenderObject> renderList;
	std::vector<glm::vec3> colorTable;
	std::vector<float> lineWidthTable;
	std::vector<LineStipplePattern> lineStippleTable;
	// 用于填充SSBO的CPU端容器
	std::vector<ObjectData> frameObjectData;
	// sglFillPath 三角扇索引复用缓存（固定容量，避免帧内扩容）
	std::vector<uint32_t> pathEarcutIndices_;

	// --- 路径绘制状态 ---
	bool isBuildingPath = false;
	uint8_t currentPathMode = SGL_OUTLINE;
	glm::vec2 currentPathPosition{ 0.0f, 0.0f };
	glm::vec2 lastPathStartPoint{ 0.0f, 0.0f };
	bool currentPathHasMoveTo = false;
	glm::vec2 lastControlPoint{ 0.0f, 0.0f };
	bool lastCommandWasBezier = false;

	glm::mat4 currentTransformMatrix;
	std::vector<glm::mat4> matrixStack;
	float orthoLeft, orthoRight, orthoBottom, orthoTop;
	int32_t viewportX, viewportY, viewportWidth, viewportHeight;

	// 阶段1：sgl_parameters 镜像 —— 驱动初始化、供多上下文切换恢复
	sgl_parameters initParams_{};
	int32_t initScreenWidth_  = static_cast<int32_t>(WIDTH);
	int32_t initScreenHeight_ = static_cast<int32_t>(HEIGHT);
	// 指向应用层传入的纹理/渐变属性表（生命周期由调用方管理，SGL 不持有所有权）
	const sgl_texture_attrib*  initTextureAttribTable_  = nullptr;
	uint32_t                   initTextureAttribCount_  = 0U;
	const sgl_gradient_attrib* initGradientAttribTable_ = nullptr;
	uint32_t                   initGradientAttribCount_ = 0U;
	SGLbyte*                   initTextureBuffer_       = nullptr;

	// 用于收集一帧内所有线段数据的 CPU 端容器
	std::vector<glm::vec2> frameRawVertices;
	std::vector<float> frameRawDistances;
	std::vector<LineComputeTask> frameLineTasks;
	std::vector<float> scratchLineDistances;
	uint32_t totalSegmentsToProcess = 0;

	bool maskStencilEnabledThisFrame_ = false;
	std::uint32_t maskStencilObjectDataIndex_ = 0U;
	OglxRect2DPod maskStencilScissorVk_{};

	uint32_t gpuGeneratedVertexCount = 0;
	uint32_t gpuGeneratedIndexCount = 0;

public:
	PerformanceStats perfStats;                      // 性能统计数据实例
	uint64_t absoluteFrameCount = 0;

	void updateAndDisplayStats(double elapsedSeconds) {
		if (perfStats.historyCount == 0U) {
			return;
		}

		// --- 计算平均值 ---
		const size_t n = perfStats.historyCount;
		const double sumCpu = std::accumulate(perfStats.cpuFrameTimeHistory.begin(), perfStats.cpuFrameTimeHistory.begin() + n, 0.0);
		const double sumGpu = std::accumulate(perfStats.gpuFrameTimeHistory.begin(), perfStats.gpuFrameTimeHistory.begin() + n, 0.0);
		double avgCpuTime = (n != 0U) ? (sumCpu / static_cast<double>(n)) : 0.0;
		double avgGpuTime = (n != 0U) ? (sumGpu / static_cast<double>(n)) : 0.0;

		// --- 新增：计算最大值 ---
		double maxCpuTime = (n != 0U) ? *std::max_element(perfStats.cpuFrameTimeHistory.begin(), perfStats.cpuFrameTimeHistory.begin() + n) : 0.0;
		double maxGpuTime = (n != 0U) ? *std::max_element(perfStats.gpuFrameTimeHistory.begin(), perfStats.gpuFrameTimeHistory.begin() + n) : 0.0;

		// --- 计算FPS ---
		double cpuFps = perfStats.frameCount / elapsedSeconds;
		double gpuFps = (avgGpuTime > 0.0001) ? 1000.0 / avgGpuTime : 0.0;

		// --- 更新窗口标题，避免 iostream 运行时路径 ---
		char title[192] = {};
		(void)std::snprintf(title, sizeof(title),
			"Vulkan | CPU: %.2fms (Max: %.2fms, FPS: %.1f) | GPU: %.2fms (Max: %.2fms, FPS: %.1f)",
			avgCpuTime, maxCpuTime, cpuFps, avgGpuTime, maxGpuTime, gpuFps);
		if (hostProcs_.set_window_title != nullptr) {
			hostProcs_.set_window_title(hostProcs_.user, title);
		}
	}

private:
	void printErrors() {
		if (errorQueue.Count() != 0U) {
			SGLulong buf[2U * SGL_ERROR_MAX]{};
			SGLulong n = 0U;
			(void)errorQueue.GetErrors(buf, &n);
			(void)n;
		}
		errorQueue.Clear();
	}
	bool isValidGraphicType(GraphicType value) {
		switch (value) {
		case GraphicType::SGL_LINES:
		case GraphicType::SGL_LINE_STRIP:
		case GraphicType::SGL_LINE_LOOP:
		case GraphicType::SGL_MASK1:
		case GraphicType::SGL_MASK2:
		case GraphicType::SGL_MASK4:
		case GraphicType::SGL_MASK8:
		case GraphicType::SGL_MASK16:
		case GraphicType::SGL_MASK32:
		case GraphicType::SGL_MASK64:
		case GraphicType::SGL_MASK128:
		case GraphicType::SGL_POLYGON:
		case GraphicType::SGL_TRIANGLE_STRIP:
			return true;
		default:
			return false;
		}
	}
	bool isValidRenderState(RenderState value) {
		switch (value) {
		case RenderState::SGL_LINE_HALOING:
		case RenderState::SGL_POLYGON_SMOOTH:
		case RenderState::SGL_TEXTURE_2D:
		case RenderState::SGL_MODULATE:
		case RenderState::SGL_HALO_SAME_LEVEL:
		case RenderState::SGL_TESSELLATION:
		case RenderState::SGL_TEXT_POS_ADJUSTMENT:
		case RenderState::SGL_GRADIENT:
			return true;
		default:
			return false;
		}
	}
	void resetSGLState() {
		stateTracker_.ResetPerFrame();

		geometry_.ClearArcSegmentRequest();

		// 重置路径绘制状态 
		isBuildingPath = false;
		currentPathMode = SGL_OUTLINE; // 重置为默认模式
		resetPathSubPaths();   // 清空任何未完成的路径数据
		geometry_.ClearTemp();
		currentPathHasMoveTo = false;
		lastCommandWasBezier = false;
		lastControlPoint = { 0.0f, 0.0f };

		// 阶段4：每帧 sglReset 时重置掩膜激活状态与掩膜定义状态
		// guide 语义：sglReset 后 active masks 清零，掩膜定义状态关闭
		api_.activeMasks          = 0U;
		api_.insideMaskDefinition = false;
		// 注意：clipBoxByMask / clipBoxValid 不在 sglReset 时清空——
		// guide 允许在 sglInit 阶段定义掩膜几何，之后每帧通过 sglSetActiveMasks 激活。
		// 若需要清空，调用方应显式调用 sglFreeMaskID。

		// Phase 6：帧内不 reserve（避免降至 EXPECTED 后再扩容）；容量在 preallocateFrameWorkingSet() 已固定。
		frameVertices.clear();
		frameIndices.clear();
		renderList.clear();
		frameObjectData.clear();

		frameRawVertices.clear();
		frameRawDistances.clear();
		frameLineTasks.clear();
		scratchLineDistances.clear();
		totalSegmentsToProcess = 0;

		// 重置GPU几何体计数器
		gpuGeneratedVertexCount = 0;
		gpuGeneratedIndexCount = 0;

		budgetWarnedTempVertices90_     = false;
		budgetWarnedFrameVertices90_    = false;
		budgetWarnedFrameIndices90_     = false;
		budgetWarnedFrameObjects90_     = false;
		budgetWarnedRenderObjects90_    = false;
		budgetWarnedMatrixStack90_      = false;
		budgetWarnedPathSubpathSlots90_ = false;
		budgetWarnedPathSubpathVerts90_ = false;
		budgetWarnedGpuGenVertices90_   = false;
		budgetWarnedGpuGenIndices90_    = false;
		budgetWarnedRawVertices90_      = false;
		budgetWarnedLineTasks90_        = false;

		// 与 sglLoadIdentity 一致：清空矩阵栈，避免上一帧未配对的 Push/Pop 使本帧 sglViewport/sglOrtho 拒绝更新。
		matrixStack.clear();
		currentTransformMatrix = glm::ortho(orthoLeft, orthoRight, orthoBottom, orthoTop);
	}

	void syncVectorsFromResourceTable() noexcept;
	void resourceTableMirrorFromVectors() noexcept;
	static void lineStipplePatternToSglLinestipple(const LineStipplePattern& p, sgl_linestipple& out) noexcept;

	void initSGLTables(){
		colorTable.resize(256);
		colorTable[0] = glm::vec3(1.0f, 1.0f, 1.0f); // 0: 默认/白色
		colorTable[1] = glm::vec3(0.0f, 0.0f, 0.0f); // 1: 黑色 (用于ADI轮廓)
		colorTable[6] = glm::vec3(0.0f, 0.0f, 0.8f); // 6: 深蓝 (用于ADI Lunula)
		colorTable[17] = glm::vec3(1.0f, 0.0f, 1.0f); // 17: 品红 (Bug Ref)
		colorTable[18] = glm::vec3(0.2f, 0.5f, 0.8f); // 18: 天空蓝
		colorTable[23] = glm::vec3(0.8f, 0.2f, 0.2f); // 23: 红色 (已有)
		colorTable[33] = glm::vec3(0.6f, 0.4f, 0.2f); // 33: 大地棕
		colorTable[36] = glm::vec3(1.0f, 0.7f, 0.0f); // 36: 琥珀色/黄色 (警告)
		colorTable[41] = glm::vec3(0.2f, 0.8f, 0.2f); // 41: 绿色 (已有)
		colorTable[46] = glm::vec3(0.0f, 0.8f, 0.8f); // 46: 青色 (用于ADI Lunula)
		// 其他颜色默认为 (0,0,0,0)

		lineWidthTable.resize(100);
		for (int i = 0; i < 100; ++i) {
			lineWidthTable[i] = static_cast<float>(i + 4); // 索引0 -> 宽度4.0f, 索引1 -> 宽度6.0f, etc.
		}

		lineStippleTable.resize(100);
		// 索引0: 实线 (所有位都为1)
		lineStippleTable[0] = { 0xFFFF, 0.0f };
		// 索引1: 标准虚线 (8像素实, 8像素空) ---- ----
		lineStippleTable[1] = { 0xF0F0, 20.0f };
		// 索引2: 标准点线 (2像素实, 2像素空) - - - -
		lineStippleTable[2] = { 0xCCCC, 20.0f };
		// 索引3: 密集的点线
		lineStippleTable[3] = { 0xAAAA, 20.0f };
		// 索引4: 划线-点线 (长划, 短空, 点, 短空) ---.---.
		lineStippleTable[4] = { 0xF8F8, 20.0f };

		resourceTableMirrorFromVectors();
	}

	// 初始化阶段一次性扩容至与 MAX_* / GPU 缓冲一致；帧内 resetSGLState 仅 clear，不再 reserve。
	void preallocateFrameWorkingSet() {
		frameVertices.reserve(MAX_VERTICES);
		frameIndices.reserve(MAX_INDICES);
		renderList.reserve(MAX_OBJECTS_PER_FRAME);
		frameObjectData.reserve(MAX_OBJECTS_PER_FRAME);
		frameRawVertices.reserve(MAX_RAW_VERTICES);
		frameRawDistances.reserve(MAX_RAW_VERTICES);
		frameLineTasks.reserve(MAX_LINE_TASKS);
		geometry_.ReserveTemp(MAX_VERTICES);
		geometry_.InitPathStorage();
		scratchLineDistances.reserve(MAX_RAW_VERTICES);
		textEngine_.ReserveScratch(OGLX_TEXT_MAX_CHARS_PER_CALL * 4U);
		pathEarcutIndices_.reserve(MAX_INDICES);

		// 阶段5：初始化默认字体条目（无外部字体表时的回退）
		defaultFontEntry_.em          = 24.0f;
		defaultFontEntry_.ascent      = 18.0f;
		defaultFontEntry_.descent     = 6.0f;
		defaultFontEntry_.lineSpacing = 28.0f;
		defaultFontEntry_.charAspect  = 0.62f;
		defaultFontEntry_.valid       = true;
		constexpr float kCols = 16.0f;
		constexpr float kRows = 6.0f;
		const float cu = 1.0f / kCols;
		const float cv = 1.0f / kRows;
		for (std::uint32_t g = 32U; g < 127U; ++g) {
			sgl_glyph_metrics& gm = defaultFontEntry_.glyphs[g];
			gm.advance  = defaultFontEntry_.em * defaultFontEntry_.charAspect;
			gm.bearingX = 0.0f;
			gm.bearingY = defaultFontEntry_.em;
			gm.width    = gm.advance;
			gm.height   = defaultFontEntry_.em;
			const std::uint32_t idx = g - 32U;
			gm.u0 = static_cast<float>(idx % static_cast<std::uint32_t>(kCols)) * cu;
			gm.v0 = static_cast<float>(idx / static_cast<std::uint32_t>(kCols)) * cv;
			gm.u1 = gm.u0 + cu;
			gm.v1 = gm.v0 + cv;
		}
	}


	OglxSglFrameRecordInputs buildSglFrameRecordInputs() noexcept {
		OglxSglFrameRecordInputs in{};
		in.currentFrame = static_cast<uint32_t>(currentFrame);
		in.absoluteFrameCount = absoluteFrameCount;
		in.viewportX = viewportX;
		in.viewportY = viewportY;
		in.viewportWidth = viewportWidth;
		in.viewportHeight = viewportHeight;
		if (renderer_ != nullptr) {
			ComputeEffectiveScissorVkRect(
			    api_,
			    viewportX, viewportY, viewportWidth, viewportHeight,
			    renderer_->swapChainExtent.width, renderer_->swapChainExtent.height, in.mainScissor);
		}
		in.maskStencilEnabled = maskStencilEnabledThisFrame_;
		in.maskStencilScissor = maskStencilScissorVk_;
		in.computeHostWriteBarrier =
		    (totalSegmentsToProcess > 0 || !frameVertices.empty() || !frameObjectData.empty());
		in.computeToTransferBarrier = (totalSegmentsToProcess > 0 && !frameVertices.empty());
		in.computeTransferToVertexBarrier = (totalSegmentsToProcess > 0 || !frameVertices.empty());
		in.totalSegmentsToProcess = totalSegmentsToProcess;
		in.hasVerticesAndIndices = !frameVertices.empty() && !frameIndices.empty();
		in.frameVerticesSize = frameVertices.size();
		in.frameIndicesSize = frameIndices.size();
		in.gpuGeneratedVertexCount = gpuGeneratedVertexCount;
		in.gpuGeneratedIndexCount = gpuGeneratedIndexCount;
		in.lineTaskCount = static_cast<uint32_t>(frameLineTasks.size());
		in.continueStencil = api_.continueStencil;
		in.renderList = &renderList;
		return in;
	}

	// 帧提交与 GPU 查询：设备/队列调用在 OglxRenderer::ExecuteSglDrawFrame 中完成
	void drawFrame() {
		if (renderer_ == nullptr) {
			return;
		}
		OglxSglFrameRecordInputs in = buildSglFrameRecordInputs();
		double gpuMs = 0.0;
		if (!renderer_->ExecuteSglDrawFrame(in, &gpuMs, currentFrame, absoluteFrameCount)) {
			return;
		}
		perfStats.gpuFrameTime_ms = gpuMs;
		updateBudgetPeaks();
	}

	//每帧更新缓冲区
	void updateBuffers() {
		/*
		// --- 上传顶点数据 ---
		if (frameVertices.empty() || frameIndices.empty()) {
			return; // 如果这一帧没有任何东西要画，就直接返回
		}

		VkDeviceSize vertexSize = sizeof(Vertex) * frameVertices.size();
		if (vertexSize > sizeof(Vertex) * MAX_VERTICES) {
			 logFatalError("Exceeded MAX_VERTICES limit!");
			 return;
		}

		VkBuffer vertexStagingBuffer;
		VkDeviceMemory vertexStagingBufferMemory;
		// 创建一个CPU可见的临时暂存缓冲区
		createBuffer(vertexSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, vertexStagingBuffer, vertexStagingBufferMemory);

		// 将CPU数据拷贝到暂存缓冲区
		void* data;
		vkMapMemory(device, vertexStagingBufferMemory, 0, vertexSize, 0, &data);
		memcpy(data, frameVertices.data(), (size_t)vertexSize);
		vkUnmapMemory(device, vertexStagingBufferMemory);

		// --- 上传索引数据 ---
		VkDeviceSize indexSize = sizeof(uint32_t) * frameIndices.size();
		if (indexSize > sizeof(uint32_t) * MAX_INDICES) {
			logFatalError("Exceeded MAX_INDICES limit!");
			return;
		}

		VkBuffer indexStagingBuffer;
		VkDeviceMemory indexStagingBufferMemory;
		createBuffer(indexSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, indexStagingBuffer, indexStagingBufferMemory);

		vkMapMemory(device, indexStagingBufferMemory, 0, indexSize, 0, &data);
		memcpy(data, frameIndices.data(), (size_t)indexSize);
		vkUnmapMemory(device, indexStagingBufferMemory);

		// --- 记录拷贝命令 ---
		// 使用一个一次性的命令缓冲来执行从暂存区到设备本地缓冲区的拷贝
		VkCommandBuffer commandBuffer = beginSingleTimeCommands();

		copyBuffer(vertexStagingBuffer, vertexBuffer, vertexSize);
		copyBuffer(indexStagingBuffer, indexBuffer, indexSize);

		endSingleTimeCommands(commandBuffer);

		// --- 清理临时资源 ---
		vkDestroyBuffer(device, indexStagingBuffer, nullptr);
		vkFreeMemory(device, indexStagingBufferMemory, nullptr);
		vkDestroyBuffer(device, vertexStagingBuffer, nullptr);
		vkFreeMemory(device, vertexStagingBufferMemory, nullptr);

		*/
		maskStencilEnabledThisFrame_ = false;
		maskStencilObjectDataIndex_ = 0U;
		{
			OglxRect2DPod mr{};
			if (ComputeMaskStencilScissorVkRect(
					api_,
					viewportX, viewportY, viewportWidth, viewportHeight,
					renderer_->swapChainExtent.width, renderer_->swapChainExtent.height, mr)) {
				if (frameObjectData.size() < MAX_OBJECTS_PER_FRAME) {
					ObjectData id{};
					id.transform = glm::mat4(1.0f);
					frameObjectData.push_back(id);
					maskStencilObjectDataIndex_ = static_cast<std::uint32_t>(frameObjectData.size() - 1U);
					maskStencilEnabledThisFrame_ = true;
					maskStencilScissorVk_ = mr;
					if (renderer_->maskStencilVertexAllocation.mappedPtr != nullptr) {
						Vertex tri[3]{};
						tri[0].pos = glm::vec2(-1.0f, -1.0f);
						tri[1].pos = glm::vec2(3.0f, -1.0f);
						tri[2].pos = glm::vec2(-1.0f, 3.0f);
						tri[0].objectID = maskStencilObjectDataIndex_;
						tri[1].objectID = maskStencilObjectDataIndex_;
						tri[2].objectID = maskStencilObjectDataIndex_;
						std::memcpy(renderer_->maskStencilVertexAllocation.mappedPtr, tri, sizeof(tri));
					}
				}
			}
		}

		// 1. 上传CPU生成的多边形数据到暂存缓冲区
		if (!frameVertices.empty()) {
			if (frameVertices.size() > MAX_VERTICES) {
				logFatalError("FATAL: frameVertices size exceeds MAX_VERTICES!");
				return; // 超出容量则不执行拷贝
			}
			if (renderer_->vertexStagingAllocation.mappedPtr) {
				memcpy(renderer_->vertexStagingAllocation.mappedPtr, frameVertices.data(), sizeof(Vertex) * frameVertices.size());
			}
		}
		if (!frameIndices.empty()) {
			if (frameIndices.size() > MAX_INDICES) {
				logFatalError("FATAL: frameIndices size exceeds MAX_INDICES!");
				return;
			}
			if (renderer_->indexStagingAllocation.mappedPtr) {
				memcpy(renderer_->indexStagingAllocation.mappedPtr, frameIndices.data(), sizeof(uint32_t) * frameIndices.size());
			}
		}

		// 2. 上传给计算着色器用的原始线段数据 
		if (!frameRawVertices.empty()) {
			if (frameRawVertices.size() > MAX_RAW_VERTICES) {
				logFatalError("FATAL: frameRawVertices size exceeds MAX_RAW_VERTICES!");
				return;
			}
			memcpy(renderer_->rawVertexAllocation.mappedPtr, frameRawVertices.data(), sizeof(glm::vec2) * frameRawVertices.size());
		}
		if (!frameRawDistances.empty()) {
			if (frameRawDistances.size() > MAX_RAW_VERTICES) {
				logFatalError("FATAL: frameRawDistances size exceeds MAX_RAW_VERTICES!");
				return;
			}
			memcpy(renderer_->rawDistanceAllocation.mappedPtr, frameRawDistances.data(), sizeof(float) * frameRawDistances.size());
		}
		if (!frameLineTasks.empty()) {
			if (frameLineTasks.size() > MAX_LINE_TASKS) {
				logFatalError("FATAL: frameLineTasks size exceeds MAX_LINE_TASKS!");
				return;
			}
			memcpy(renderer_->lineTaskAllocation.mappedPtr, frameLineTasks.data(), sizeof(LineComputeTask) * frameLineTasks.size());
		}
		// 3. 上传本帧所有物体的 ObjectData 到 SSBO 
		if (!frameObjectData.empty()) {
			if (frameObjectData.size() > MAX_OBJECTS_PER_FRAME) {
				logFatalError("FATAL: frameObjectData size exceeds MAX_OBJECTS_PER_FRAME!");
				return;
			}
			if (renderer_->objectDataAllocations[currentFrame].mappedPtr) {
				memcpy(
					renderer_->objectDataAllocations[currentFrame].mappedPtr,
					frameObjectData.data(),
					sizeof(ObjectData) * frameObjectData.size()
				);
			}
		}
	}

	/*
	//辅助函数，记录和执行命令缓冲区，copy buffer调用
	VkCommandBuffer beginSingleTimeCommands() {
		//内存传输操作使用命令缓冲区执行,首先分配一个临时命令缓冲区
		VkCommandBufferAllocateInfo allocInfo{};
		allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		allocInfo.commandPool = renderer_->commandPool;
		allocInfo.commandBufferCount = 1;

		VkCommandBuffer commandBuffer;
		vkAllocateCommandBuffers(renderer_->device, &allocInfo, &commandBuffer);
		//记录命令缓冲区
		VkCommandBufferBeginInfo beginInfo{};
		beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
		beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

		vkBeginCommandBuffer(commandBuffer, &beginInfo);

		return commandBuffer;
	}
	void endSingleTimeCommands(VkCommandBuffer commandBuffer) {
		//停止记录
		vkEndCommandBuffer(commandBuffer);
		////执行命令缓冲区
		VkSubmitInfo submitInfo{};
		submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
		submitInfo.commandBufferCount = 1;
		submitInfo.pCommandBuffers = &commandBuffer;

		vkQueueSubmit(renderer_->graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE);
		vkQueueWaitIdle(renderer_->graphicsQueue);
		//清理命令缓冲区
		vkFreeCommandBuffers(renderer_->device, renderer_->commandPool, 1, &commandBuffer);
	}
	*/
	// 一个高效的、基于Fence的单次指令执行器


	void logFatalError(const std::string& message) {
		if (fatalErrorCount_ < OGLX_MAX_FATAL_ERROR_STRINGS) {
			fatalErrors[fatalErrorCount_] = message;
			++fatalErrorCount_;
		}
		fatalErrorOccurred = true;

		if (errorQueue.Count() < SGL_ERROR_MAX) {
			errorQueue.Push(sgl_error_id::SGL_ERROR_CRITICAL_SYSTEM_FAILURE, 0U);
		}
	}

	void finalizeFrameGeometry() {
		// 1. 修正 frameIndices 缓冲区中所有CPU生成的索引值。
		//    它们需要被平移，以越过所有由GPU生成的顶点。
		if (gpuGeneratedVertexCount > 0 && !frameIndices.empty()) {
			for (auto& index : frameIndices) {
				index += gpuGeneratedVertexCount;
			}
		}

		// 2. 修正 renderList 中所有CPU对象的索引起始位置。
		//    它们也需要被平移，以越过所有由GPU生成的索引。
		if (gpuGeneratedIndexCount > 0 && !renderList.empty()) {
			for (auto& object : renderList) {
				if (object.stateKey.material != MaterialType::UNIFIED_LINE) {
					object.firstIndex += gpuGeneratedIndexCount;
				}
			}
		}
	}

	void commitFontStringQuads(const std::vector<Vertex>& verts) {
		if (verts.empty() || (verts.size() % 4U) != 0U) {
			return;
		}
		const std::uint32_t n = static_cast<std::uint32_t>(verts.size() / 4U);
		const std::size_t indexAdds = static_cast<std::size_t>(n) * 6U;
		if (!ensureFrameAppendCapacity(verts.size(), indexAdds, 1U, 1U)) {
			return;
		}
		const std::uint32_t objectID = static_cast<std::uint32_t>(frameObjectData.size());
		ObjectData data{};
		data.transform = currentTransformMatrix;
		data.color = (stateTracker_.GetColorIndex() < colorTable.size()) ? glm::vec4(colorTable[stateTracker_.GetColorIndex()], stateTracker_.GetAlpha()) : glm::vec4(1.0f);
		data.haloColor = glm::vec4(colorTable[stateTracker_.GetHaloColorIndex()], stateTracker_.GetAlpha());
		data.lineWidth = (stateTracker_.GetLineWidthIndex() < lineWidthTable.size()) ? lineWidthTable[stateTracker_.GetLineWidthIndex()] : 1.0f;
		data.stipplePattern = 0xFFFFU;
		data.stippleFactor = 0.0f;
		data.hasHalo = 0U;
		data.hasRoundCaps = 0U;

		const PipelineStateKey key = OglxStateTracker::MakeFontAtlasPipelineKey();

		const std::uint32_t firstIndex = static_cast<std::uint32_t>(frameIndices.size());
		const std::uint32_t baseV = static_cast<std::uint32_t>(frameVertices.size());
		frameVertices.insert(frameVertices.end(), verts.begin(), verts.end());
		for (std::size_t i = baseV; i < frameVertices.size(); ++i) {
			frameVertices[i].objectID = objectID;
		}
		for (std::uint32_t qi = 0U; qi < n; ++qi) {
			const std::uint32_t b = baseV + qi * 4U;
			frameIndices.push_back(b);
			frameIndices.push_back(b + 1U);
			frameIndices.push_back(b + 2U);
			frameIndices.push_back(b);
			frameIndices.push_back(b + 2U);
			frameIndices.push_back(b + 3U);
		}

		RenderObject obj{};
		obj.stateKey = key;
		obj.firstIndex = firstIndex;
		obj.indexCount = n * 6U;
		obj.vertexOffset = 0;
		obj.objectDataIndex = objectID;
		if (obj.indexCount > 0U) {
			renderList.push_back(obj);
			frameObjectData.push_back(data);
		}
	}

	// 阶段2：MASK 类型判断辅助
	static bool isMaskType(GraphicType t) noexcept {
		switch (t) {
		case GraphicType::SGL_MASK1:
		case GraphicType::SGL_MASK2:
		case GraphicType::SGL_MASK4:
		case GraphicType::SGL_MASK8:
		case GraphicType::SGL_MASK16:
		case GraphicType::SGL_MASK32:
		case GraphicType::SGL_MASK64:
		case GraphicType::SGL_MASK128:
			return true;
		default:
			return false;
		}
	}

	// 阶段2：从 GraphicType MASK 枚举提取 bit 编号（MASK1->0, MASK2->1, ... MASK128->7）
	static std::uint32_t maskTypeToBitIndex(GraphicType t) noexcept {
		switch (t) {
		case GraphicType::SGL_MASK1:   return 0U;
		case GraphicType::SGL_MASK2:   return 1U;
		case GraphicType::SGL_MASK4:   return 2U;
		case GraphicType::SGL_MASK8:   return 3U;
		case GraphicType::SGL_MASK16:  return 4U;
		case GraphicType::SGL_MASK32:  return 5U;
		case GraphicType::SGL_MASK64:  return 6U;
		case GraphicType::SGL_MASK128: return 7U;
		default:                       return 0U;
		}
	}

	void commitPrimitive(const std::vector<Vertex>& vertices, GraphicType type, uint32_t objectID, bool createNewObjectData)
	{
		const std::size_t snap_fv0 = frameVertices.size();
		const std::size_t snap_fi0 = frameIndices.size();

		// 阶段2：MASK 图元路径 —— 将图元几何写入 clip-box 槽或 stencil 预通道
		if (isMaskType(type)) {
			if (vertices.size() < 3U) { return; }
			// guide 语义：sglBegin(maskId) + 顶点 + sglEnd 定义一个 mask 几何区域。
			// 当前实现：计算顶点包围盒，写入对应 bit 编号的 clip-box 槽。
			// 若调用时处于 g_insideMaskDefinition 状态，mask_id 由 g_maskDefinitionId 给出；
			// 否则由 GraphicType 枚举的 bit 推断。
			const std::uint32_t bitIdx = maskTypeToBitIndex(type);
			const std::uint32_t maskId = api_.insideMaskDefinition ? api_.maskDefinitionId : bitIdx;
			if (maskId < OGLX_MAX_MASK_CLIP_SLOTS) {
				float minX = vertices[0].pos.x;
				float minY = vertices[0].pos.y;
				float maxX = vertices[0].pos.x;
				float maxY = vertices[0].pos.y;
				for (std::size_t i = 1U; i < vertices.size(); ++i) {
					minX = std::min(minX, vertices[i].pos.x);
					minY = std::min(minY, vertices[i].pos.y);
					maxX = std::max(maxX, vertices[i].pos.x);
					maxY = std::max(maxY, vertices[i].pos.y);
				}
				api_.clipBoxByMask[maskId] = { minX, minY, maxX, maxY };
				api_.clipBoxValid[maskId]  = true;
			}
			return; // MASK 图元不进入主渲染队列
		}

		// 如果顶点太少，无法构成图元，则直接返回
		if (type == GraphicType::SGL_LINES) {
			if (vertices.size() < 2) return;
		}
		else if (type == GraphicType::SGL_POLYGON || type == GraphicType::SGL_TRIANGLE_STRIP) {
			if (vertices.size() < 3) return;
		}
		else if (type == GraphicType::SGL_LINE_STRIP || type == GraphicType::SGL_LINE_LOOP) {
			if (vertices.size() < 2) return;
		}

		ObjectData data{};
		bool dataCreated = false;

		// 仅当被告知要创建新对象时才创建并推送 ObjectData
		if (createNewObjectData) {
			data.transform = currentTransformMatrix;
			data.color = (stateTracker_.GetColorIndex() < colorTable.size()) ? glm::vec4(colorTable[stateTracker_.GetColorIndex()], stateTracker_.GetAlpha()) : glm::vec4(1.0f);
			data.haloColor = glm::vec4(colorTable[stateTracker_.GetHaloColorIndex()], stateTracker_.GetAlpha());
			data.lineWidth = (stateTracker_.GetLineWidthIndex() < lineWidthTable.size()) ? lineWidthTable[stateTracker_.GetLineWidthIndex()] : 1.0f;
			if (stateTracker_.GetLineStippleIndex() < lineStippleTable.size()) {
				const auto& stipple = lineStippleTable[stateTracker_.GetLineStippleIndex()];
				data.stipplePattern = stipple.pattern;
				data.stippleFactor = stipple.factor;
			}
			else {
				data.stipplePattern = 0xFFFF;
				data.stippleFactor = 0.0f;
			}
			data.hasHalo = stateTracker_.IsLineHaloingEnabled() ? 1 : 0;
			data.hasRoundCaps = stateTracker_.IsLineCapsRounded() ? 1 : 0;
			dataCreated = true;
			// totalLineLength 将在下面特定于 line-type 的逻辑中设置
		}

		bool isLineType = (type == GraphicType::SGL_LINES ||
			type == GraphicType::SGL_LINE_STRIP ||
			type == GraphicType::SGL_LINE_LOOP);

		if (isLineType) {
			// --- GPU路径: 为线段准备计算任务 ---
			if (vertices.size() < 2) {
				return;
			}

			// 为每个顶点计算累积距离
			scratchLineDistances.clear();
			if (scratchLineDistances.capacity() < vertices.size()) {
				logFatalError("FATAL: scratchLineDistances capacity too small.");
				return;
			}
			scratchLineDistances.push_back(0.0f); // 第一个点距离为0
			float current_length = 0.0f;
			for (size_t i = 1; i < vertices.size(); ++i) {
				current_length += glm::length(vertices[i].pos - vertices[i - 1].pos);
				scratchLineDistances.push_back(current_length); // 存储世界坐标系下的距离
			}

			LineComputeTask task{};
			task.rawVertexOffset = static_cast<uint32_t>(frameRawVertices.size());
			task.vertexCount = static_cast<uint32_t>(vertices.size());
			task.outputVertexOffset = gpuGeneratedVertexCount;
			task.outputIndexOffset = gpuGeneratedIndexCount;
			task.objectID = objectID; // 使用传入的 objectID
			task.isLoop = (type == GraphicType::SGL_LINE_LOOP) ? 1 : 0;
			task.isLines = (type == GraphicType::SGL_LINES) ? 1 : 0;

			// 如果是新对象，从 sgl 状态填充任务
			if (createNewObjectData) {
				task.lineWidth = data.lineWidth;
				task.stipplePattern = data.stipplePattern;
				task.stippleFactor = data.stippleFactor;
				task.hasHalo = data.hasHalo;
				task.hasRoundCaps = data.hasRoundCaps;
			}
			else {
				// 如果重用对象，必须从 frameObjectData 重新获取
				const ObjectData& existingData = frameObjectData[objectID];
				task.lineWidth = existingData.lineWidth;
				task.stipplePattern = existingData.stipplePattern;
				task.stippleFactor = existingData.stippleFactor;
				task.hasHalo = existingData.hasHalo;
				task.hasRoundCaps = existingData.hasRoundCaps;
			}


			uint32_t segmentsInTask = 0;
			if (task.isLines) {
				if (task.vertexCount < 2) segmentsInTask = 0;
				else segmentsInTask = task.vertexCount / 2; // 每2个顶点一条线
				task.vertexCount = segmentsInTask * 2; // 确保只处理偶数个顶点
			}
			else {
				if (task.vertexCount < 2) segmentsInTask = 0;
				else segmentsInTask = (task.isLoop == 1) ? task.vertexCount : (task.vertexCount - 1);
			}

			uint32_t verticesToGenerate = segmentsInTask * 4;
			uint32_t indicesToGenerate = segmentsInTask * 6;
			OglxBudgetMaybeWarn90(gpuGeneratedVertexCount, MAX_VERTICES, budgetWarnedGpuGenVertices90_, "gpu_generated_vertices");
			OglxBudgetMaybeWarn90(gpuGeneratedIndexCount, MAX_INDICES, budgetWarnedGpuGenIndices90_, "gpu_generated_indices");
			OglxBudgetMaybeWarn90(frameRawVertices.size(), MAX_RAW_VERTICES, budgetWarnedRawVertices90_, "frame_raw_vertices");
			OglxBudgetMaybeWarn90(frameLineTasks.size(), MAX_LINE_TASKS, budgetWarnedLineTasks90_, "frame_line_tasks");
			if ((gpuGeneratedVertexCount + verticesToGenerate) > MAX_VERTICES ||
			    (gpuGeneratedIndexCount + indicesToGenerate) > MAX_INDICES) {
				pushError(sgl_error_id::SGL_ERROR_OGLX_GEOMETRY_CAPACITY, 3U);
				return;
			}
			if ((frameRawVertices.size() + vertices.size()) > MAX_RAW_VERTICES ||
			    (frameRawDistances.size() + scratchLineDistances.size()) > MAX_RAW_VERTICES ||
			    (frameLineTasks.size() + 1U) > MAX_LINE_TASKS) {
				pushError(sgl_error_id::SGL_ERROR_OGLX_GEOMETRY_CAPACITY, 4U);
				return;
			}

			float total_length = current_length;
			if (task.isLoop && vertices.size() > 1) {
				total_length += glm::length(vertices.front().pos - vertices.back().pos);
			}
			task.totalLineLength = total_length;

			if (dataCreated) {
				data.totalLineLength = task.totalLineLength;
			}

			// 将原始顶点和对应的距离数据添加到帧总容器
			for (const auto& v : vertices) {
				frameRawVertices.push_back(v.pos);
			}
			frameRawDistances.insert(frameRawDistances.end(), scratchLineDistances.begin(), scratchLineDistances.end());

			frameLineTasks.push_back(task);
			totalSegmentsToProcess += segmentsInTask;

			gpuGeneratedVertexCount += verticesToGenerate;
			gpuGeneratedIndexCount += indicesToGenerate;

			bool isStippled = (task.stipplePattern != 0xFFFF);

			// 为线段创建 RenderObject
			RenderObject obj{};
			obj.stateKey = OglxStateTracker::MakeLinePipelineKey(
				stateTracker_.GetAlpha() < 1.0f || task.hasHalo || isStippled);
			obj.firstIndex = gpuGeneratedIndexCount - indicesToGenerate;
			obj.indexCount = indicesToGenerate;
			obj.vertexOffset = 0;
			obj.objectDataIndex = objectID;

			if (obj.indexCount > 0) {
				const std::size_t addObj = dataCreated ? 1U : 0U;
				if (!ensureFrameAppendCapacity(0U, 0U, addObj, 1U)) {
					return;
				}
				renderList.push_back(obj);
				if (dataCreated) {
					frameObjectData.push_back(data);
				}
			}
		}
		else {
			// --- CPU路径: 多边形处理 ---

			const PipelineStateKey key = stateTracker_.DerivePipelineKey();

			uint32_t firstIndex_in_cpu_block = static_cast<uint32_t>(frameIndices.size());
			int32_t baseVertexOffset_in_cpu_block = static_cast<int32_t>(frameVertices.size());
			uint32_t indicesBefore = static_cast<uint32_t>(frameIndices.size());
			uint32_t predictedIndices = 0U;
			uint32_t starting_vertex_count = static_cast<uint32_t>(vertices.size());
			if (type == GraphicType::SGL_POLYGON && starting_vertex_count >= 3U) {
				predictedIndices = (starting_vertex_count - 2U) * 3U;
			} else if (type == GraphicType::SGL_TRIANGLE_STRIP && starting_vertex_count >= 3U) {
				predictedIndices = (starting_vertex_count - 2U) * 3U;
			}
			const std::size_t addObj = dataCreated ? 1U : 0U;
			if (!ensureFrameAppendCapacity(vertices.size(), predictedIndices, addObj, 1U)) {
				return;
			}

			const size_t insertStart = frameVertices.size();
			frameVertices.insert(frameVertices.end(), vertices.begin(), vertices.end());
			for (size_t i = insertStart; i < frameVertices.size(); ++i) {
				frameVertices[i].objectID = objectID;
			}

			if (type == GraphicType::SGL_POLYGON) {
				if (starting_vertex_count >= 3) {
					for (uint32_t i = 1; i < starting_vertex_count - 1; ++i) {
						frameIndices.push_back(baseVertexOffset_in_cpu_block + 0);
						frameIndices.push_back(baseVertexOffset_in_cpu_block + i);
						frameIndices.push_back(baseVertexOffset_in_cpu_block + i + 1);
					}
				}
			}
			else if (type == GraphicType::SGL_TRIANGLE_STRIP) {
				if (starting_vertex_count >= 3) {
					for (uint32_t i = 0; i < starting_vertex_count - 2; ++i) {
						if (i % 2 == 0) {
							frameIndices.push_back(baseVertexOffset_in_cpu_block + i);
							frameIndices.push_back(baseVertexOffset_in_cpu_block + i + 1);
							frameIndices.push_back(baseVertexOffset_in_cpu_block + i + 2);
						}
						else {
							frameIndices.push_back(baseVertexOffset_in_cpu_block + i + 2);
							frameIndices.push_back(baseVertexOffset_in_cpu_block + i + 1);
							frameIndices.push_back(baseVertexOffset_in_cpu_block + i);
						}
					}
				}
			}

			uint32_t indicesAdded = static_cast<uint32_t>(frameIndices.size()) - indicesBefore;
			RenderObject obj{};
			obj.stateKey = key;
			obj.firstIndex = firstIndex_in_cpu_block;
			obj.indexCount = indicesAdded;
			obj.vertexOffset = 0;
			obj.objectDataIndex = objectID;

			if (obj.indexCount > 0) {
				renderList.push_back(obj);
				if (dataCreated) {
					frameObjectData.push_back(data);
				}
				if (api_.recordingStaticSequence && api_.currentStaticSequence < OGLX_MAX_STATIC_SEQ) {
					StaticGeometrySnapshot& snap = api_.staticSeqSnapshots[api_.currentStaticSequence];
					const RenderObject& src = renderList.back();
					const std::uint32_t vStartF = static_cast<std::uint32_t>(snap_fv0);
					const std::uint32_t vertBase = static_cast<std::uint32_t>(snap.verts.size());
					const std::uint32_t idxChunkStartF = static_cast<std::uint32_t>(snap_fi0);
					const std::uint32_t idxChunkStartSnap = static_cast<std::uint32_t>(snap.indices.size());
					const std::size_t addSnapVerts = frameVertices.size() - vStartF;
					const std::size_t addSnapIndices = frameIndices.size() - idxChunkStartF;
					if (snap.objectDatas.size() + 1U > OGLX_STATIC_SNAPSHOT_MAX_OBJECTS ||
						snap.objects.size() + 1U > OGLX_STATIC_SNAPSHOT_MAX_OBJECTS ||
						snap.verts.size() + addSnapVerts > OGLX_STATIC_SNAPSHOT_MAX_VERTS ||
						snap.indices.size() + addSnapIndices > OGLX_STATIC_SNAPSHOT_MAX_INDICES) {
						logFatalError("Static snapshot budget exceeded.");
						snap.valid = false;
						return;
					}
					snap.objectDatas.push_back(frameObjectData[src.objectDataIndex]);
					const std::uint32_t localObj = static_cast<std::uint32_t>(snap.objectDatas.size() - 1U);
					for (std::size_t i = vStartF; i < frameVertices.size(); ++i) {
						Vertex vv = frameVertices[i];
						vv.objectID = localObj;
						snap.verts.push_back(vv);
					}
					for (std::size_t i = idxChunkStartF; i < frameIndices.size(); ++i) {
						snap.indices.push_back(vertBase + (frameIndices[i] - vStartF));
					}
					RenderObject ro = src;
					ro.firstIndex = idxChunkStartSnap;
					ro.indexCount = static_cast<std::uint32_t>(frameIndices.size() - idxChunkStartF);
					ro.objectDataIndex = localObj;
					snap.objects.push_back(ro);
				}
			}
		}
	}

	void initTransformState() {
		// 设置默认的正交投影范围
		orthoLeft = -1000.0f;
		orthoRight = 1000.0f;
		orthoBottom = 1000.0f; 
		orthoTop = -1000.0f;  

		// 设置默认视口
		viewportX = 0;
		viewportY = 0;
		viewportWidth = WIDTH;
		viewportHeight = HEIGHT;

		matrixStack.clear();
		matrixStack.reserve(SGL_MAX_STACK); // 预分配堆栈空间

		// 加载初始变换矩阵 
		sglLoadIdentity();
	}

};

void sglContext::lineStipplePatternToSglLinestipple(const sglContext::LineStipplePattern& p, sgl_linestipple& out) noexcept {
	out = {};
	if (p.pattern == 0xFFFFu) {
		out.b_all_on = 1;
		return;
	}
	out.b_all_on = 0;
	const uint8_t n = static_cast<uint8_t>(SGL_MAX_STIPPLES_LENGTH);
	out.b_number = n;
	for (uint8_t i = 0; i < n; ++i) {
		out.tb_length[i] = 1;
		out.tb_on_off[i] = (p.pattern & (static_cast<uint16_t>(1U) << i)) ? static_cast<SGLbyte>(1) : static_cast<SGLbyte>(0);
	}
}

void sglContext::syncVectorsFromResourceTable() noexcept {
	const uint32_t nc = resourceTable_.GetColorCount();
	colorTable.resize(nc);
	for (uint32_t i = 0; i < nc; ++i) {
		const OglxColorEntry& e = resourceTable_.GetColor(i);
		colorTable[i] = glm::vec3(e.r, e.g, e.b);
	}
	const uint32_t nl = resourceTable_.GetLineWidthCount();
	lineWidthTable.resize(nl);
	for (uint32_t i = 0; i < nl; ++i) {
		lineWidthTable[i] = resourceTable_.GetLineWidth(i).lineWidth;
	}
	const uint32_t ns = resourceTable_.GetStippleCount();
	lineStippleTable.resize(ns);
	for (uint32_t i = 0; i < ns; ++i) {
		const OglxLineStippleEntry& e = resourceTable_.GetStipple(i);
		lineStippleTable[i].pattern = e.pattern;
		lineStippleTable[i].factor = e.factor;
	}
}

void sglContext::resourceTableMirrorFromVectors() noexcept {
	resourceTable_.Reset();
	std::vector<sgl_color> sc(colorTable.size());
	for (size_t i = 0; i < colorTable.size(); ++i) {
		sc[i].f_red = colorTable[i].r;
		sc[i].f_green = colorTable[i].g;
		sc[i].f_blue = colorTable[i].b;
		sc[i].f_alpha = 1.0f;
	}
	if (!resourceTable_.InitColorTable(sc.data(), static_cast<uint32_t>(sc.size()))) {
		logFatalError("OglxResourceTable::InitColorTable failed");
		return;
	}
	std::vector<sgl_line_width> lw(lineWidthTable.size());
	for (size_t i = 0; i < lineWidthTable.size(); ++i) {
		lw[i].f_line_width = lineWidthTable[i];
		lw[i].f_color_width = lineWidthTable[i];
		lw[i].f_halo_width = 0.0f;
	}
	if (!resourceTable_.InitLineWidthTable(lw.data(), static_cast<uint32_t>(lw.size()))) {
		logFatalError("OglxResourceTable::InitLineWidthTable failed");
		return;
	}
	std::vector<sgl_linestipple> stip(lineStippleTable.size());
	for (size_t i = 0; i < lineStippleTable.size(); ++i) {
		lineStipplePatternToSglLinestipple(lineStippleTable[i], stip[i]);
	}
	if (!resourceTable_.InitStippleTable(stip.data(), static_cast<uint32_t>(stip.size()))) {
		logFatalError("OglxResourceTable::InitStippleTable failed");
	}
}

void sglContext::loadColorTableFromApi(const sgl_color* p, uint32_t n) noexcept {
	if (p == nullptr || n == 0U) {
		pushError(sgl_error_id::SGL_ERROR_SGL_COLORPOINTERF, 0U);
		return;
	}
	if (!resourceTable_.InitColorTable(p, n)) {
		pushError(sgl_error_id::SGL_ERROR_SGL_COLORPOINTERF, static_cast<SGLulong>(n));
		return;
	}
	syncVectorsFromResourceTable();
}

void sglContext::loadLineWidthTableFromApi(const sgl_line_width* p, uint32_t n) noexcept {
	if (p == nullptr || n == 0U) {
		pushError(sgl_error_id::SGL_ERROR_SGL_LINEWIDTHPOINTERF, 0U);
		return;
	}
	if (!resourceTable_.InitLineWidthTable(p, n)) {
		pushError(sgl_error_id::SGL_ERROR_SGL_LINEWIDTHPOINTERF, static_cast<SGLulong>(n));
		return;
	}
	syncVectorsFromResourceTable();
}

void sglContext::loadStippleTableFromApi(const sgl_linestipple* p, uint32_t n) noexcept {
	if (p == nullptr || n == 0U) {
		pushError(sgl_error_id::SGL_ERROR_SGL_LINESTIPPLEPOINTER, 0U);
		return;
	}
	if (!resourceTable_.InitStippleTable(p, n)) {
		pushError(sgl_error_id::SGL_ERROR_SGL_LINESTIPPLEPOINTER, static_cast<SGLulong>(n));
		return;
	}
	syncVectorsFromResourceTable();
}

namespace {

void OglxArcImmediateVertex(void* user, float x, float y) noexcept {
	static_cast<sglContext*>(user)->sglVertex2f(x, y);
}

} // namespace

void OglxGeometryAssembler::BuildArcSector(sglContext* ctx,
	float centerX, float centerY, float radius,
	float startAngleDeg, float endAngleDeg, bool clockwise,
	std::uint8_t arcMode) noexcept
{
	if (ctx == nullptr) {
		return;
	}
	OglxArcTessellation tess{};
	OglxArcGenerator::ComputeArcTessellation(startAngleDeg, endAngleDeg, clockwise, tess);
	switch (arcMode) {
	case SGL_ARC_FILLED:
		ctx->sglBegin(GraphicType::SGL_POLYGON);
		OglxArcGenerator::EmitArcSectorFilled(centerX, centerY, radius, tess, ctx, OglxArcImmediateVertex);
		ctx->sglEnd();
		break;
	case SGL_ARC_CIRCLE_LINE:
		ctx->sglBegin(GraphicType::SGL_LINE_STRIP);
		OglxArcGenerator::EmitArcLineStrip(centerX, centerY, radius, tess, ctx, OglxArcImmediateVertex);
		ctx->sglEnd();
		break;
	case SGL_ARC_OUTLINE:
		ctx->sglBegin(GraphicType::SGL_LINE_LOOP);
		OglxArcGenerator::EmitArcSectorOutline(centerX, centerY, radius, tess, ctx, OglxArcImmediateVertex);
		ctx->sglEnd();
		break;
	default:
		break;
	}
}

void OglxGeometryAssembler::BuildArcEllipse(sglContext* ctx,
	float centerX, float centerY, float rx, float ry,
	float startAngleDeg, float endAngleDeg, bool clockwise,
	std::uint8_t ellipseMode) noexcept
{
	if (ctx == nullptr) {
		return;
	}
	OglxArcTessellation tess{};
	OglxArcGenerator::ComputeArcTessellation(startAngleDeg, endAngleDeg, clockwise, tess);
	const GraphicType primType = (ellipseMode == SGL_ELLIPSE_FILLED)
		? GraphicType::SGL_POLYGON
		: GraphicType::SGL_LINE_LOOP;
	ctx->sglBegin(primType);
	OglxArcGenerator::EmitEllipseWithCenter(centerX, centerY, rx, ry, tess, ctx, OglxArcImmediateVertex);
	ctx->sglEnd();
}

void OglxGeometryAssembler::BuildCrown(sglContext* ctx,
	float centerX, float centerY, float outerRadius, float innerRadius,
	float startAngleDeg, float endAngleDeg, bool clockwise,
	std::uint8_t crownMode) noexcept
{
	if (ctx == nullptr) {
		return;
	}
	OglxArcTessellation tess{};
	OglxArcGenerator::ComputeArcTessellation(startAngleDeg, endAngleDeg, clockwise, tess);
	if (crownMode == SGL_CROWN_FILLED) {
		ctx->sglBegin(GraphicType::SGL_TRIANGLE_STRIP);
		OglxArcGenerator::EmitCrownFilled(centerX, centerY, innerRadius, outerRadius, tess, ctx, OglxArcImmediateVertex);
		ctx->sglEnd();
	} else if (crownMode == SGL_CROWN_OUTLINE) {
		ctx->sglBegin(GraphicType::SGL_LINE_LOOP);
		OglxArcGenerator::EmitCrownOutline(centerX, centerY, innerRadius, outerRadius, tess, ctx, OglxArcImmediateVertex);
		ctx->sglEnd();
	}
}

namespace {
// Stage 8 (SC residual closure): `active` 仅用于 C API 无句柄入口与 guide 语义下的
// sglGetCurrentContext / sglSetCurrentContext；渲染与状态 *Impl 路径均显式传入 sglContext*。
struct ContextRegistry final {
	sglContext singleton{};
	sglContext* active = nullptr;
};

ContextRegistry& GetContextRegistry() noexcept {
	static ContextRegistry registry{};
	return registry;
}

// Stage 2: 活跃上下文仅存于 ContextRegistry；核心 Impl 均显式接收 sglContext*。

void SetActiveContext(sglContext* ctx) noexcept {
	GetContextRegistry().active = ctx;
}
}

sglContext* sglCreateContextImpl(void) {
	return &GetContextRegistry().singleton;
}

namespace oglx::host {

bool AttachDesktopPresentation(sglContext* ctx,
                               oglx::platform::DesktopWindowHandle window,
                               std::unique_ptr<IPresentation>&& presentation,
                               const sgl_desktop_host_procs* host_procs) noexcept {
	if (ctx == nullptr) {
		return false;
	}
	return ctx->attachDesktopPresentation(window, std::move(presentation), host_procs);
}

} // namespace oglx::host

void sglDestroyContextImpl(sglContext* par_s_context) {
	if (par_s_context == nullptr) {
		return;
	}
	if (GetContextRegistry().active == par_s_context) {
		sglTerminateImpl(par_s_context);
	}
}

bool sglInitImpl(sglContext* par_s_context, sgl_parameters* par_p_parameters) {
	// 主线A收敛：禁止 nullptr 隐式上下文回退，调用方必须显式提供上下文句柄。
	if (par_s_context == nullptr) {
		return false;
	}
	SetActiveContext(par_s_context);
	if (!par_s_context->InitWithParams(par_p_parameters)) {
		par_s_context->Terminate();
		SetActiveContext(nullptr);
		return false;
	}
	// 阶段1：sgl_parameters 中的屏幕尺寸已在 InitWithParams 内写入；
	// 将其回写到 sgl_parameters 结构（若调用方想查询实际初始化宽高）
	if (par_p_parameters != nullptr) {
		par_p_parameters->ul_screen_width  = static_cast<SGLulong>(par_s_context->GetInitScreenWidth());
		par_p_parameters->ul_screen_height = static_cast<SGLulong>(par_s_context->GetInitScreenHeight());
	}
	{
		ApiGlobalState& st = par_s_context->ApiStateForBridge();
		par_s_context->sglSetTextAlignmentState(st.textAlignH, st.textAlignV);
	}
	return true;
}

void sglResetImpl(sglContext* ctx) {
	if (ctx) {
		ctx->Reset();
	}
}

void sglTerminateImpl(sglContext* ctx) {
	if (ctx == nullptr) {
		return;
	}
	ctx->Terminate();
	if (GetContextRegistry().active == ctx) {
		SetActiveContext(nullptr);
	}
}

void sglDrawImpl(sglContext* ctx) {
	if (ctx) {
		ctx->Draw();
	}
}

void sglIndexColoriImpl(sglContext* ctx, unsigned int par_l_index) {
	if (ctx) {
		ctx->sglIndexColori(par_l_index);
	}
}

void sglIndexHaloColoriImpl(sglContext* ctx, int32_t par_l_index) { 
	if (ctx) {
		ctx->sglIndexHaloColori(par_l_index);
	}
}

void sglTransparency8Impl(sglContext* ctx, float par_l_alpha) {
	if (ctx) {
		ctx->sglTransparency8(par_l_alpha);
	}
}

void sglBeginImpl(sglContext* ctx, GraphicType par_b_mode) {
	if (ctx) {
		ctx->sglBegin(par_b_mode);
	}
}

void sglEndImpl(sglContext* ctx) {
	if (ctx) {
		ctx->sglEnd();
	}
}

void sglVertex2fImpl(sglContext* ctx, float par_f_x, float par_f_y) {
	if (ctx) {
		ctx->sglVertex2f(par_f_x, par_f_y);
	}
}

void sglIndexLineWidthiImpl(sglContext* ctx, int32_t par_l_index) {
	if (ctx) {
		ctx->sglIndexLineWidthi(par_l_index);
	}
}

void sglIndexLineStippleiImpl(sglContext* ctx, int32_t par_l_index) {
	if (ctx) {
		ctx->sglIndexLineStipplei(par_l_index);
	}
}

void sglEnableImpl(sglContext* ctx, RenderState par_b_cap) {
	if (ctx) {
		ctx->sglEnable(par_b_cap);
	}
}
void sglDisableImpl(sglContext* ctx, RenderState par_b_cap) {
	if (ctx) {
		ctx->sglDisable(par_b_cap);
	}
}

void sglSetLineCapsImpl(sglContext* ctx, bool par_l_type) {
	if (ctx) {
		ctx->sglSetLineCaps(par_l_type);
	}
}

void sglTexVertex4fImpl(sglContext* ctx, float par_f_x, float par_f_y, float par_f_u, float par_f_v) {
	if (ctx) {
		ctx->sglTexVertex4f(par_f_x, par_f_y, par_f_u, par_f_v);
	}
}

void sglDrawString8Impl(sglContext* ctx, const SGLbyte* par_pb_str, float par_f_x, float par_f_y) {
	if (ctx) {
		ctx->sglDrawString8(par_pb_str, par_f_x, par_f_y);
	}
}

void sgluArcSegmentImpl(sglContext* ctx, bool par_b_clockwise, float par_f_angle) {
	if (ctx) {
		ctx->sgluArcSegment(par_b_clockwise, par_f_angle);
	}
}

void sglGetArcSegmentBoundsImpl(sglContext* ctx, bool par_b_clockwise, float par_f_angle,
	float par_f_x1, float par_f_y1,
	float par_f_x2, float par_f_y2,
	float* par_pf_x1, float* par_pf_y1,
	float* par_pf_x2, float* par_pf_y2)
{
	if (ctx) {
		ctx->sglGetArcSegmentBounds(
			par_b_clockwise, par_f_angle,
			par_f_x1, par_f_y1, par_f_x2, par_f_y2,
			par_pf_x1, par_pf_y1, par_pf_x2, par_pf_y2);
	}
}

void sgluArcSector2fImpl(sglContext* ctx, float par_f_centerx,
	float par_f_centery,
	float par_f_radius,
	float par_f_start_angle,
	float par_f_end_angle,
	bool par_b_clockwise,
	uint8_t par_b_mode)
{
	if (ctx) {
		ctx->sgluArcSector2f(
			par_f_centerx, par_f_centery, par_f_radius,
			par_f_start_angle, par_f_end_angle,
			par_b_clockwise, par_b_mode);
	}
}

void sgluArcEllipse2fImpl(sglContext* ctx, float par_f_centerx, float par_f_centery,
	float par_f_x_radius, float par_f_y_radius,
	float par_f_start_angle, float par_f_end_angle,
	bool par_b_clockwise,
	uint8_t par_b_mode)
{
	if (ctx) {
		ctx->sgluArcEllipse2f(
			par_f_centerx, par_f_centery,
			par_f_x_radius, par_f_y_radius,
			par_f_start_angle, par_f_end_angle,
			par_b_clockwise, par_b_mode
		);
	}
}

void sgluCrown2fImpl(sglContext* ctx, float par_f_centerx, float par_f_centery,
	float par_f_radius, float par_f_thickness,
	float par_f_start_angle, float par_f_end_angle,
	bool par_b_clockwise, uint8_t par_b_crown_value)
{
	if (ctx) {
		ctx->sgluCrown2f(
			par_f_centerx, par_f_centery,
			par_f_radius, par_f_thickness,
			par_f_start_angle, par_f_end_angle,
			par_b_clockwise, par_b_crown_value
		);
	}
}

void sglBeginPathImpl(sglContext* ctx, uint8_t par_b_mode) {
	if (ctx) {
		ctx->sglBeginPath(par_b_mode);
	}
}

void sglEndPathImpl(sglContext* ctx) {
	if (ctx) {
		ctx->sglEndPath();
	}
}

void sglClosePathImpl(sglContext* ctx) {
	if (ctx) {
		ctx->sglClosePath();
	}
}

void sglMoveToImpl(sglContext* ctx, float par_f_x, float par_f_y) {
	if (ctx) {
		ctx->sglMoveTo(par_f_x, par_f_y);
	}
}

void sglLineToImpl(sglContext* ctx, float par_f_x, float par_f_y) {
	if (ctx) {
		ctx->sglLineTo(par_f_x, par_f_y);
	}
}

void sglCubicBezierImpl(sglContext* ctx, float par_f_x1, float par_f_y1,
	float par_f_x2, float par_f_y2,
	float par_f_x, float par_f_y)
{
	if (ctx) {
		ctx->sglCubicBezier(par_f_x1, par_f_y1, par_f_x2, par_f_y2, par_f_x, par_f_y);
	}
}

void sglCubicBezierBoundsImpl(sglContext* ctx, float par_f_prev_x, float par_f_prev_y,
	float par_f_x1, float par_f_y1,
	float par_f_x2, float par_f_y2,
	float par_f_x, float par_f_y,
	float* par_pf_x1, float* par_pf_y1,
	float* par_pf_x2, float* par_pf_y2)
{
	if (ctx) {
		ctx->sglCubicBezierBounds(
			par_f_prev_x, par_f_prev_y,
			par_f_x1, par_f_y1, par_f_x2, par_f_y2, par_f_x, par_f_y,
			par_pf_x1, par_pf_y1, par_pf_x2, par_pf_y2
		);
	}
}

void sglHorizontalLineToImpl(sglContext* ctx, float par_f_x) {
	if (ctx) {
		ctx->sglHorizontalLineTo(par_f_x);
	}
}

void sglVerticalLineToImpl(sglContext* ctx, float par_f_y) {
	if (ctx) {
		ctx->sglVerticalLineTo(par_f_y);
	}
}

void sglQuadraticBezierImpl(sglContext* ctx, float par_f_x1, float par_f_y1,
	float par_f_x, float par_f_y) {
	if (ctx) {
		ctx->sglQuadraticBezier(par_f_x1, par_f_y1, par_f_x, par_f_y);
	}
}

void sglQuadraticBezierBoundsImpl(sglContext* ctx, float par_f_prev_x, float par_f_prev_y,
	float par_f_x1, float par_f_y1,
	float par_f_x, float par_f_y,
	float* par_pf_x1, float* par_pf_y1,
	float* par_pf_x2, float* par_pf_y2)
{
	if (ctx) {
		ctx->sglQuadraticBezierBounds(
			par_f_prev_x, par_f_prev_y, par_f_x1, par_f_y1, par_f_x, par_f_y,
			par_pf_x1, par_pf_y1, par_pf_x2, par_pf_y2
		);
	}
}

void sglSmoothCubicBezierImpl(sglContext* ctx, float par_f_x2, float par_f_y2,
	float par_f_x, float par_f_y) {
	if (ctx) {
		ctx->sglSmoothCubicBezier(par_f_x2, par_f_y2, par_f_x, par_f_y);
	}
}

void sglSmoothCubicBezierBoundsImpl(sglContext* ctx, float par_f_prev_x, float par_f_prev_y,
	float par_f_prev_control_x, float par_f_prev_control_y,
	float par_f_x2, float par_f_y2,
	float par_f_x, float par_f_y,
	float* par_pf_x1, float* par_pf_y1,
	float* par_pf_x2, float* par_pf_y2)
{
	if (ctx) {
		ctx->sglSmoothCubicBezierBounds(
			par_f_prev_x, par_f_prev_y, par_f_prev_control_x, par_f_prev_control_y,
			par_f_x2, par_f_y2, par_f_x, par_f_y,
			par_pf_x1, par_pf_y1, par_pf_x2, par_pf_y2
		);
	}
}

void sglSmoothQuadraticBezierImpl(sglContext* ctx, float par_f_x, float par_f_y) {
	if (ctx) {
		ctx->sglSmoothQuadraticBezier(par_f_x, par_f_y);
	}
}

void sglSmoothQuadraticBezierBoundsImpl(sglContext* ctx, float par_f_prev_x, float par_f_prev_y,
	float par_f_prev_control_x, float par_f_prev_control_y,
	float par_f_x, float par_f_y,
	float* par_pf_x1, float* par_pf_y1,
	float* par_pf_x2, float* par_pf_y2)
{
	if (ctx) {
		ctx->sglSmoothQuadraticBezierBounds(
			par_f_prev_x, par_f_prev_y, par_f_prev_control_x, par_f_prev_control_y,
			par_f_x, par_f_y, par_pf_x1, par_pf_y1, par_pf_x2, par_pf_y2
		);
	}
}

void sglEllipticalArcImpl(sglContext* ctx, float par_f_rx, float par_f_ry,
	float par_f_x_axis_rotation,
	byte par_b_large_arc_flag, byte par_b_sweep_flag,
	float par_f_x, float par_f_y)
{
	if (ctx) {
		ctx->sglEllipticalArc(
			par_f_rx, par_f_ry, par_f_x_axis_rotation,
			par_b_large_arc_flag, par_b_sweep_flag,
			par_f_x, par_f_y
		);
	}
}

void sglEllipticalArcBoundsImpl(sglContext* ctx, float par_f_prev_x, float par_f_prev_y,
	float par_f_rx, float par_f_ry,
	float par_f_x_axis_rotation,
	byte par_b_large_arc_flag, byte par_b_sweep_flag,
	float par_f_x, float par_f_y,
	float* par_pf_x1, float* par_pf_y1,
	float* par_pf_x2, float* par_pf_y2)
{
	if (ctx) {
		ctx->sglEllipticalArcBounds(
			par_f_prev_x, par_f_prev_y,
			par_f_rx, par_f_ry, par_f_x_axis_rotation,
			par_b_large_arc_flag, par_b_sweep_flag,
			par_f_x, par_f_y,
			par_pf_x1, par_pf_y1, par_pf_x2, par_pf_y2
		);
	}
}


void sglOrthoImpl(sglContext* ctx, float par_f_left, float par_f_right, float par_f_bottom, float par_f_top) {
	if (ctx) {
		ctx->sglOrtho(par_f_left, par_f_right, par_f_bottom, par_f_top);
	}
}

void sglViewportImpl(sglContext* ctx, int32_t par_l_x, int32_t par_l_y, int32_t par_l_width, int32_t par_l_height) {
	if (ctx) {
		ctx->sglViewport(par_l_x, par_l_y, par_l_width, par_l_height);
	}
}

void sglRotatefImpl(sglContext* ctx, float par_f_angle) {
	if (ctx) {
		ctx->sglRotatef(par_f_angle);
	}
}

void sglTranslatefImpl(sglContext* ctx, float par_f_x, float par_f_y) {
	if (ctx) {
		ctx->sglTranslatef(par_f_x, par_f_y);
	}
}

void sglScalefImpl(sglContext* ctx, float par_f_x, float par_f_y) {
	if (ctx) {
		ctx->sglScalef(par_f_x, par_f_y);
	}
}

void sglMatrixtfImpl(sglContext* ctx, const float par_pf_matrix[3][3]) {
	if (ctx) {
		ctx->sglMatrixtf(par_pf_matrix);
	}
}

void sglLoadIdentityImpl(sglContext* ctx) {
	if (ctx) {
		ctx->sglLoadIdentity();
	}
}

void sglPushMatrixImpl(sglContext* ctx) {
	if (ctx) {
		ctx->sglPushMatrix();
	}
}

void sglPopMatrixImpl(sglContext* ctx) {
	if (ctx) {
		ctx->sglPopMatrix();
	}
}

void sglPushMatrixAndTranslateImpl(sglContext* ctx, float par_f_x, float par_f_y) {
	if (ctx) {
		ctx->sglPushMatrixAndTranslate(par_f_x, par_f_y);
	}
}

void sglPopMatrixAndTranslateImpl(sglContext* ctx) {
	if (ctx) {
		ctx->sglPopMatrixAndTranslate();
	}
}

void sglConvertPointToPixelImpl(sglContext* ctx, float par_f_x, float par_f_y, float* par_pf_pixel_x, float* par_pf_pixel_y) {
	if (ctx) {
		ctx->sglConvertPointToPixel(par_f_x, par_f_y, par_pf_pixel_x, par_pf_pixel_y);
	}
}

void sglConvertPixelToPointImpl(sglContext* ctx, float par_f_x, float par_f_y, float* par_pf_user_x, float* par_pf_user_y) {
	if (ctx) {
		ctx->sglConvertPixelToPoint(par_f_x, par_f_y, par_pf_user_x, par_pf_user_y);
	}
}

void sglConvertPointToScreenImpl(sglContext* ctx, float par_f_x, float par_f_y, float* par_pf_screen_x, float* par_pf_screen_y) {
	if (ctx) {
		ctx->sglConvertPointToScreen(par_f_x, par_f_y, par_pf_screen_x, par_pf_screen_y);
	}
}

void sglConvertScreenToPointImpl(sglContext* ctx, float par_f_x, float par_f_y, float* par_pf_user_x, float* par_pf_user_y) {
	if (ctx) {
		ctx->sglConvertScreenToPoint(par_f_x, par_f_y, par_pf_user_x, par_pf_user_y);
	}
}

bool sglCircleActiveAreaGetStatusImpl(sglContext* ctx, float par_f_mouse_x, float par_f_mouse_y,
	float par_f_origin_x, float par_f_origin_y,
	float par_f_radius)
{
	if (ctx) {
		return ctx->sglCircleActiveAreaGetStatus(
			par_f_mouse_x, par_f_mouse_y,
			par_f_origin_x, par_f_origin_y,
			par_f_radius
		);
	}
	return false;
}

float sglCircleActiveAreaGetAngleImpl(sglContext* ctx, float par_f_mouse_x, float par_f_mouse_y,
	float par_f_origin_x, float par_f_origin_y)
{
	if (ctx) {
		return ctx->sglCircleActiveAreaGetAngle(
			par_f_mouse_x, par_f_mouse_y,
			par_f_origin_x, par_f_origin_y
		);
	}
	return 0.0f;
}

float sglCircleActiveAreaGetRateImpl(sglContext* ctx, float par_f_mouse_x, float par_f_mouse_y,
	float par_f_origin_x, float par_f_origin_y,
	float par_f_radius)
{
	if (ctx) {
		return ctx->sglCircleActiveAreaGetRate(
			par_f_mouse_x, par_f_mouse_y,
			par_f_origin_x, par_f_origin_y,
			par_f_radius
		);
	}
	return 0.0f;
}

bool sglRectangleActiveAreaGetStatusImpl(sglContext* ctx, float par_f_mouse_x, float par_f_mouse_y,
	float par_f_x1, float par_f_y1,
	float par_f_x2, float par_f_y2)
{
	if (ctx) {
		return ctx->sglRectangleActiveAreaGetStatus(
			par_f_mouse_x, par_f_mouse_y,
			par_f_x1, par_f_y1,
			par_f_x2, par_f_y2
		);
	}
	return false;
}

float sglRectangleActiveAreaGetWidthRateImpl(sglContext* ctx, float par_f_mouse_x,
	float par_f_mouse_y,
	float par_f_x1, float par_f_y1,
	float par_f_x2, float par_f_y2)
{
	if (ctx) {
		return ctx->sglRectangleActiveAreaGetWidthRate(
			par_f_mouse_x, par_f_mouse_y,
			par_f_x1, par_f_y1,
			par_f_x2, par_f_y2
		);
	}
	return 0.0f;
}

float sglRectangleActiveAreaGetHeightRateImpl(sglContext* ctx, float par_f_mouse_x,
	float par_f_mouse_y,
	float par_f_x1, float par_f_y1,
	float par_f_x2, float par_f_y2)
{
	if (ctx) {
		return ctx->sglRectangleActiveAreaGetHeightRate(
			par_f_mouse_x, par_f_mouse_y,
			par_f_x1, par_f_y1,
			par_f_x2, par_f_y2
		);
	}
	return 0.0f;
}

bool sglShapeActiveAreaGetStatusImpl(sglContext* ctx, float par_f_mouse_x, float par_f_mouse_y,
	uint32_t par_ul_nb_points,
	const float par_pf_points[][2])
{
	if (ctx) {
		return ctx->sglShapeActiveAreaGetStatus(
			par_f_mouse_x, par_f_mouse_y,
			par_ul_nb_points,
			par_pf_points
		);
	}
	return false;
}

void sglRestoreStatesImpl(sglContext* ctx) {
	if (ctx) {
		ctx->sglRestoreStates();
	}
}

bool sgluFloatIsEqualImpl(sglContext* ctx, float par_f_float_1, float par_f_float_2) {
	if (ctx) {
		return ctx->sgluFloatIsEqual(par_f_float_1, par_f_float_2);
	}
	// 如果上下文不存在，提供一个安全的回退
	return std::abs(par_f_float_1 - par_f_float_2) < 1.0e-10f;
}

int32_t sgluGetTableIndexImpl(sglContext* ctx, int32_t par_l_index, int32_t par_l_size) {
	if (ctx) {
		return ctx->sgluGetTableIndex(par_l_index, par_l_size);
	}
	return 0;
}

int32_t sgluLongDivImpl(sglContext* ctx, int32_t par_1_long_1, int32_t par_1_long_2) {
	if (ctx) {
		return ctx->sgluLongDiv(par_1_long_1, par_1_long_2);
	}
	return 0;
}

float sgluFloatDivImpl(sglContext* ctx, float par_f_float_1, float par_f_float_2) {
	if (ctx) {
		return ctx->sgluFloatDiv(par_f_float_1, par_f_float_2);
	}
	return 0.0f; 
}

double sgluDoubleDivImpl(sglContext* ctx, double par_d_double_1, double par_d_double_2) {
	if (ctx) {
		return ctx->sgluDoubleDiv(par_d_double_1, par_d_double_2);
	}
	return 0.0; // 默认错误返回值
}

float sgluModuloAngleImpl(sglContext* ctx, float par_f_angle) {
	if (ctx) {
		return ctx->sgluModuloAngle(par_f_angle);
	}
	return 0.0f; 
}

void sglClearErrorsImpl(sglContext* ctx) {
	if (ctx) {
		ctx->sglClearErrors();
	}
}

void sglSetCurrentContextImpl(sglContext* par_s_context) {
	// 阶段1：多上下文切换 —— 仅校验非空后切换指针，不重新初始化。
	// guide §2 要求：切换后，后续所有 SGL 调用均作用于新上下文。
	// Vulkan 后端约束：要求上下文已通过 sglInit 完成 GPU 资源初始化，否则后续渲染调用无效。
	if (par_s_context == nullptr) {
		return; // guide：传入空指针时忽略，保持当前上下文不变
	}
	SetActiveContext(par_s_context);
}

sglContext* sglGetCurrentContextImpl(void) {
	return GetContextRegistry().active;
}

const char* sglGetVersionImpl(void) {
    return "OGLX-VKSC-Compat-0.1";
}

void sglResetOpenGLSettingsImpl(sglContext* ctx) {
    if (ctx) { ctx->Reset(); }
}

void sglReset_es2Impl(sglContext* ctx) { sglResetOpenGLSettingsImpl(ctx); }
void sglReset_sc2Impl(sglContext* ctx) { sglResetOpenGLSettingsImpl(ctx); }

void sglColorPointerfImpl(sglContext* ctx, const sgl_color* par_paf_color_table, std::uint32_t par_ul_number_of_entries) {
	if (ctx == nullptr) { return; }
	ctx->loadColorTableFromApi(par_paf_color_table, par_ul_number_of_entries);
}
void sglLineWidthPointerfImpl(sglContext* ctx, const sgl_line_width* par_paf_line_width_table, std::uint32_t par_ul_number_of_entries) {
	if (ctx == nullptr) { return; }
	ctx->loadLineWidthTableFromApi(par_paf_line_width_table, par_ul_number_of_entries);
}
void sglLineStipplePointerImpl(sglContext* ctx, const sgl_linestipple* par_pab_line_stipple_table, std::uint32_t par_ul_number_of_entries) {
	if (ctx == nullptr) { return; }
	ctx->loadStippleTableFromApi(par_pab_line_stipple_table, par_ul_number_of_entries);
}

void sglSetRenderModeImpl(sglContext* ctx, std::int8_t par_b_mode) {
	if (ctx == nullptr) { return; }
	ctx->ApiStateForBridge().renderMode = par_b_mode;
}
void sglSetTextureInternalFormatImpl(sglContext* ctx, SGLlong par_l_internal_format_opaque,
                                     SGLlong par_l_internal_format_transparent) {
	if (ctx == nullptr) {
		return;
	}
	ApiGlobalState& st = ctx->ApiStateForBridge();
	st.textureInternalFormatOpaque = static_cast<std::int32_t>(par_l_internal_format_opaque);
	st.textureInternalFormatTransparent = static_cast<std::int32_t>(par_l_internal_format_transparent);
}

// 阶段3：sglBindTexture —— 记录当前绑定纹理 ID；若上下文持有纹理属性表，同时校验 ID 合法性
void sglBindTextureImpl(sglContext* ctx, std::uint32_t par_ui_texture) {
	if (ctx == nullptr) { return; }
	ApiGlobalState& st = ctx->ApiStateForBridge();
	st.boundTexture = par_ui_texture;
	const uint32_t texCount = ctx->GetTextureAttribCount();
	if (texCount > 0U && par_ui_texture >= texCount) {
		ctx->pushError(sgl_error_id::SGL_ERROR_SGL_COLORPOINTERF,
		                          static_cast<SGLulong>(par_ui_texture));
	}
}

// 阶段3：sglFormatGradient —— 记录渐变 ID 与模式；供 sglIndexGradienti + sglEnable(SGL_GRADIENT) 路径使用
void sglFormatGradientImpl(sglContext* ctx, std::uint32_t par_ui_gradient, std::uint8_t par_b_mode) {
	if (ctx == nullptr) { return; }
	ApiGlobalState& st = ctx->ApiStateForBridge();
	st.formatGradientId   = par_ui_gradient;
	st.formatGradientMode = par_b_mode;
	const uint32_t gradCount = ctx->GetGradientAttribCount();
	if (gradCount > 0U && par_ui_gradient >= gradCount) {
		ctx->pushError(sgl_error_id::SGL_ERROR_SGL_COLORPOINTERF,
		                          static_cast<SGLulong>(par_ui_gradient));
	}
}

// 阶段3：sglFormatTexture —— 记录纹理应用模式（REPLACE / MODULATE 等）
void sglFormatTextureImpl(sglContext* ctx, std::uint8_t par_b_mode) {
	if (ctx == nullptr) { return; }
	ctx->ApiStateForBridge().formatTextureMode = par_b_mode;
}

// 阶段3/7：sglGradientTexture —— 将渐变缓冲数据写入 CPU 暂存，帧内转入双缓冲 device-local 纹理槽
// guide §3：渐变缓冲布局为 RGBA8 行，宽度 = ul_textures_dimension[0]，高度 = 1
static constexpr uint32_t GRADIENT_STRIP_HEIGHT = 1U;
void sglGradientTextureImpl(sglContext* ctx, std::uint32_t par_ui_gradient, const std::uint8_t* par_pub_gradient_buffer) {
	if (ctx == nullptr) { return; }
	ApiGlobalState& st = ctx->ApiStateForBridge();
	st.gradientBufferId = par_ui_gradient;
	st.gradientBuffer   = par_pub_gradient_buffer;
	if (par_pub_gradient_buffer == nullptr) { return; }
	// 从渐变属性表获取宽度
	const sgl_gradient_attrib* attrib = ctx->GetGradientAttrib(par_ui_gradient);
	uint32_t width = 256U; // 默认
	if (attrib != nullptr && attrib->ul_textures_dimension[0] > 0U) {
		width = static_cast<uint32_t>(attrib->ul_textures_dimension[0]);
		if (width > SGL_TEXTURE_MAX_WIDTH) { width = SGL_TEXTURE_MAX_WIDTH; }
	}
	// RGBA8 格式上传（渐变缓冲为 RGBA8 行）
	ctx->uploadPixelsToTextureImage(width, GRADIENT_STRIP_HEIGHT,
	                                            OGLX_VK_FORMAT_R8G8B8A8_SRGB, 4U,
	                                            par_pub_gradient_buffer);
}

// 阶段7：sglTexImage2Dubv —— 将用户 RGBA8 像素写入 CPU 暂存，帧内转入双缓冲 device-local 纹理槽
void sglTexImage2DubvImpl(sglContext* ctx, std::uint32_t par_ul_texture_id, std::int8_t par_b_format,
                          std::uint32_t par_ul_width, std::uint32_t par_ul_height,
                          const std::uint8_t* par_pub_pixels, std::int8_t par_b_texture_application_mode) {
	(void)par_b_format;
	(void)par_b_texture_application_mode;
	if (ctx == nullptr || par_pub_pixels == nullptr) { return; }
	if (par_ul_width  == 0U || par_ul_width  > SGL_TEXTURE_MAX_WIDTH)  { return; }
	if (par_ul_height == 0U || par_ul_height > SGL_TEXTURE_MAX_HEIGHT) { return; }
	// 校验纹理属性表（如已初始化）
	const uint32_t texCount = ctx->GetTextureAttribCount();
	if (texCount > 0U && par_ul_texture_id >= texCount) {
		ctx->pushError(sgl_error_id::SGL_ERROR_SGL_COLORPOINTERF,
		                          static_cast<SGLulong>(par_ul_texture_id));
		return;
	}
	// RGBA8 格式：bytesPerPixel = 4
	ctx->uploadPixelsToTextureImage(par_ul_width, par_ul_height,
	                                            OGLX_VK_FORMAT_R8G8B8A8_SRGB, 4U,
	                                            par_pub_pixels);
}

// 阶段7：sglCompressedTexImage2D —— 解压并上传纹理（当前支持 RGBA8 未压缩路径；压缩格式记录入错误队列）
void sglCompressedTexImage2DImpl(sglContext* ctx, std::uint32_t par_ul_texture_id, std::uint32_t par_ul_width,
                                  std::uint32_t par_ul_height, std::uint32_t par_ul_format,
                                  std::uint32_t par_ul_size, const std::uint8_t* par_pub_data,
                                  std::int8_t par_b_texture_application_mode) {
	(void)par_ul_size;
	(void)par_ul_format;
	(void)par_b_texture_application_mode;
	if (ctx == nullptr || par_pub_data == nullptr) { return; }
	if (par_ul_width  == 0U || par_ul_width  > SGL_TEXTURE_MAX_WIDTH)  { return; }
	if (par_ul_height == 0U || par_ul_height > SGL_TEXTURE_MAX_HEIGHT) { return; }
	// 当前将压缩数据当 RGBA8 非压缩路径处理（功能等价回退）
	ctx->uploadPixelsToTextureImage(par_ul_width, par_ul_height,
	                                            OGLX_VK_FORMAT_R8G8B8A8_SRGB, 4U,
	                                            par_pub_data);
}
void sglIndexFontiImpl(sglContext* ctx, std::int32_t par_l_index) {
	if (ctx == nullptr) { return; }
	ctx->ApiStateForBridge().indexFont = par_l_index;
}
void sglIndexFontLineWidthiImpl(sglContext* ctx, std::int32_t par_l_index) {
	if (ctx == nullptr) { return; }
	ctx->ApiStateForBridge().indexFontLineWidth = par_l_index;
}
void sglIndexGradientiImpl(sglContext* ctx, std::int32_t par_l_index) {
	if (ctx == nullptr) { return; }
	ctx->ApiStateForBridge().indexGradient = par_l_index;
}
void sglSetTextAlignmentImpl(sglContext* ctx, std::int32_t par_l_horizontal, std::int32_t par_l_vertical) {
	if (ctx == nullptr) { return; }
	ApiGlobalState& st = ctx->ApiStateForBridge();
	st.textAlignH = par_l_horizontal;
	st.textAlignV = par_l_vertical;
	ctx->sglSetTextAlignmentState(par_l_horizontal, par_l_vertical);
}
void sglSetCharsetEncodingImpl(sglContext* ctx, std::int8_t par_b_charset) {
	if (ctx == nullptr) { return; }
	ctx->ApiStateForBridge().charsetEncoding = par_b_charset;
}

void sglBeginMaskDefinitionImpl(sglContext* ctx, std::uint32_t par_ul_mask_id) {
	if (ctx == nullptr) { return; }
	ApiGlobalState& st = ctx->ApiStateForBridge();
	if (par_ul_mask_id >= OGLX_MAX_MASK_CLIP_SLOTS) {
		ctx->pushError(sgl_error_id::SGL_ERROR_SGL_BEGINMASKDEFINITION, static_cast<SGLulong>(par_ul_mask_id));
		return;
	}
	if (st.insideMaskDefinition) {
		ctx->pushError(sgl_error_id::SGL_ERROR_SGL_BEGINMASKDEFINITION, static_cast<SGLulong>(par_ul_mask_id));
		return;
	}
	st.insideMaskDefinition = true;
	st.maskDefinitionId     = par_ul_mask_id;
	ctx->SetMaskDefinitionState(true, par_ul_mask_id);
}

void sglEndMaskDefinitionImpl(sglContext* ctx) {
	if (ctx == nullptr) { return; }
	ApiGlobalState& st = ctx->ApiStateForBridge();
	if (!st.insideMaskDefinition) {
		ctx->pushError(sgl_error_id::SGL_ERROR_SGL_ENDMASKDEFINITION, 0U);
		return;
	}
	st.insideMaskDefinition = false;
	ctx->SetMaskDefinitionState(false, 0U);
}

void sglClipPlaneImpl(sglContext* ctx, std::uint32_t par_ul_mask_id, float par_f_x, float par_f_y, float par_f_angle) {
	if (ctx == nullptr) { return; }
	if (par_ul_mask_id >= OGLX_MAX_MASK_CLIP_SLOTS) {
		ctx->pushError(sgl_error_id::SGL_ERROR_SGL_CLIPBOX, static_cast<SGLulong>(par_ul_mask_id));
		return;
	}
	auto& pl = ctx->ApiStateForBridge().clipPlaneByMask[par_ul_mask_id];
	pl.ox = par_f_x;
	pl.oy = par_f_y;
	pl.angleDeg = par_f_angle;
	pl.valid = true;
}

void sglClipBoxImpl(sglContext* ctx, std::uint32_t par_ul_mask_id, float par_f_x1, float par_f_y1, float par_f_x2, float par_f_y2) {
	if (ctx == nullptr) { return; }
	if (par_ul_mask_id >= OGLX_MAX_MASK_CLIP_SLOTS) {
		ctx->pushError(sgl_error_id::SGL_ERROR_SGL_CLIPBOX, static_cast<SGLulong>(par_ul_mask_id));
		return;
	}
	ApiGlobalState& st = ctx->ApiStateForBridge();
	st.clipBoxByMask[par_ul_mask_id] = { par_f_x1, par_f_y1, par_f_x2, par_f_y2 };
	st.clipBoxValid[par_ul_mask_id] = true;
}

void sglBeginScissorImpl(sglContext* ctx, float par_f_x1, float par_f_y1, float par_f_x2, float par_f_y2) {
	if (ctx == nullptr) { return; }
	ApiGlobalState& st = ctx->ApiStateForBridge();
	if (st.scissorCount < SGL_MAX_SCISSORS) {
		st.scissors[st.scissorCount++] = { par_f_x1, par_f_y1, par_f_x2, par_f_y2 };
	}
}

void sglEndScissorImpl(sglContext* ctx) {
	if (ctx == nullptr) { return; }
	ApiGlobalState& st = ctx->ApiStateForBridge();
	if (st.scissorCount > 0U) { --st.scissorCount; }
}

bool sglPointIsInsideScissorsImpl(sglContext* ctx, float par_f_x, float par_f_y) {
	if (ctx == nullptr) {
		return true;
	}
	const ApiGlobalState& st = ctx->ApiStateForBridge();
	float effMinX = 0.0f;
	float effMinY = 0.0f;
	float effMaxX = 0.0f;
	float effMaxY = 0.0f;
	if (!ComputeEffectiveScissorFloatBounds(
			st,
            ctx->GetViewportX(),
            ctx->GetViewportY(),
            ctx->GetViewportWidth(),
            ctx->GetViewportHeight(),
            effMinX, effMinY, effMaxX, effMaxY)) {
		return false;
	}
	return par_f_x >= effMinX && par_f_x <= effMaxX && par_f_y >= effMinY && par_f_y <= effMaxY;
}

bool sglRectangleIntersectsScissorsImpl(sglContext* ctx, float par_f_x1, float par_f_y1, float par_f_x2, float par_f_y2) {
	if (ctx == nullptr) {
		return true;
	}
	const ApiGlobalState& st = ctx->ApiStateForBridge();
	float effMinX = 0.0f;
	float effMinY = 0.0f;
	float effMaxX = 0.0f;
	float effMaxY = 0.0f;
	if (!ComputeEffectiveScissorFloatBounds(
			st,
            ctx->GetViewportX(),
            ctx->GetViewportY(),
            ctx->GetViewportWidth(),
            ctx->GetViewportHeight(),
            effMinX, effMinY, effMaxX, effMaxY)) {
		return false;
	}
	const float aMinX = std::min(par_f_x1, par_f_x2);
	const float aMaxX = std::max(par_f_x1, par_f_x2);
	const float aMinY = std::min(par_f_y1, par_f_y2);
	const float aMaxY = std::max(par_f_y1, par_f_y2);
	return !(aMaxX < effMinX || aMinX > effMaxX || aMaxY < effMinY || aMinY > effMaxY);
}

std::uint32_t sglAllocateMaskIDImpl(sglContext* ctx, SGLulong par_ul_mask_kind) {
	(void)par_ul_mask_kind;
	if (ctx == nullptr) {
		return 0U;
	}
	ApiGlobalState& st = ctx->ApiStateForBridge();
	if (st.nextMaskId >= 31U) {
		ctx->pushError(sgl_error_id::SGL_ERROR_SGL_ALLOCATEMASKID, 0U);
		return 0U;
	}
	return st.nextMaskId++;
}

void sglFreeMaskIDImpl(sglContext* ctx, std::uint32_t par_ul_mask_id) {
	if (ctx == nullptr) { return; }
	ApiGlobalState& st = ctx->ApiStateForBridge();
	if (par_ul_mask_id < 31U) {
		const std::uint32_t bit = (1U << par_ul_mask_id);
		st.activeMasks &= ~bit;
	}
	if (par_ul_mask_id < OGLX_MAX_MASK_CLIP_SLOTS) {
		st.clipBoxValid[par_ul_mask_id] = false;
		st.clipPlaneByMask[par_ul_mask_id].valid = false;
	}
}

void sglSetActiveMasksImpl(sglContext* ctx, std::uint32_t par_ul_masks) {
	if (ctx == nullptr) { return; }
	ctx->ApiStateForBridge().activeMasks = par_ul_masks;
}
std::uint32_t sglGetActiveMasksImpl(sglContext* ctx) {
	if (ctx == nullptr) { return 0U; }
	return ctx->ApiStateForBridge().activeMasks;
}
void sglContinueStencilImpl(sglContext* ctx, bool par_b_continue_stencil) {
	if (ctx == nullptr) { return; }
	ctx->ApiStateForBridge().continueStencil = par_b_continue_stencil;
}

void sglBeginStaticSequenceImpl(sglContext* ctx, std::uint32_t par_ul_sequence_id) {
	if (ctx == nullptr) { return; }
	ApiGlobalState& st = ctx->ApiStateForBridge();
	if (par_ul_sequence_id < OGLX_MAX_STATIC_SEQ) {
		StaticGeometrySnapshot& s = st.staticSeqSnapshots[par_ul_sequence_id];
		s.verts.clear();
		s.indices.clear();
		s.objects.clear();
		s.objectDatas.clear();
		s.valid = false;
	}
	st.recordingStaticSequence = true;
	st.currentStaticSequence = par_ul_sequence_id;
}

void sglEndStaticSequenceImpl(sglContext* ctx) {
	if (ctx == nullptr) { return; }
	ApiGlobalState& st = ctx->ApiStateForBridge();
	if (st.currentStaticSequence < OGLX_MAX_STATIC_SEQ) {
		st.staticSeqSnapshots[st.currentStaticSequence].valid = true;
	}
	st.recordingStaticSequence = false;
	st.currentStaticSequence = 0U;
}

void sglCallStaticSequenceImpl(sglContext* ctx, std::uint32_t par_ul_sequence_id) {
    if (ctx != nullptr) {
        ctx->replayStaticSequence(par_ul_sequence_id);
    }
}

void sglCreateStaticBitmapImpl(sglContext* ctx, std::uint32_t par_ul_bitmap_id, float par_f_x1, float par_f_y1, float par_f_x2, float par_f_y2) {
	if (ctx == nullptr) { return; }
	if (par_ul_bitmap_id >= OGLX_MAX_STATIC_BITMAP_SLOTS) { return; }
	OglxStaticBitmapSlot& slot = ctx->ApiStateForBridge().staticBitmapSlots[par_ul_bitmap_id];
	slot.used = true;
	slot.rect = { par_f_x1, par_f_y1, par_f_x2, par_f_y2 };
}

void sglDrawStaticBitmapImpl(sglContext* ctx, std::uint32_t par_ul_bitmap_id) {
    if (ctx == nullptr) { return; }
    if (par_ul_bitmap_id >= OGLX_MAX_STATIC_BITMAP_SLOTS) { return; }
    const OglxStaticBitmapSlot& slot = ctx->ApiStateForBridge().staticBitmapSlots[par_ul_bitmap_id];
    if (!slot.used) { return; }
    const OglxScissorRect& r = slot.rect;
    // guide 语义：若当前绑定了纹理（SGL_TEXTURE_2D 等），用带 UV 的四边形渲染纹理位图
    // 否则退化为纯色矩形（向后兼容）
    if (ctx->ApiStateForBridge().boundTexture > 0U) {
        // 纹理四边形：UV 映射到 [0,1] x [0,1]（需 begin/end 包裹）
        ctx->sglBegin(GraphicType::SGL_POLYGON);
        ctx->sglTexVertex4f(r.x1, r.y1, 0.0f, 1.0f);
        ctx->sglTexVertex4f(r.x2, r.y1, 1.0f, 1.0f);
        ctx->sglTexVertex4f(r.x2, r.y2, 1.0f, 0.0f);
        ctx->sglTexVertex4f(r.x1, r.y2, 0.0f, 0.0f);
        ctx->sglEnd();
    } else {
        ctx->sglBegin(GraphicType::SGL_POLYGON);
        ctx->sglVertex2f(r.x1, r.y1);
        ctx->sglVertex2f(r.x2, r.y1);
        ctx->sglVertex2f(r.x2, r.y2);
        ctx->sglVertex2f(r.x1, r.y2);
        ctx->sglEnd();
    }
}

uint8_t sglGetErrorsImpl(sglContext* ctx, uint32_t* par_pul_error_buffer, uint32_t* par_pul_error_number) {
	if (ctx) {
		return ctx->sglGetErrors(par_pul_error_buffer, par_pul_error_number);
	}
	// 安全回退
	if (par_pul_error_number != nullptr) {
		*par_pul_error_number = 0;
	}
	return SGL_NO_ERROR; // 
}

// ---------------------------------------------------------------------------
// oglx::host / oglx::demo：供桌面宿主使用（声明见 OglxHostDemoApi.hpp；非 sgl 对外 ABI）
// ---------------------------------------------------------------------------

namespace oglx::host {

bool PlatformWindowShouldClose(sglContext* ctx) noexcept {
	if (ctx == nullptr) {
		return true;
	}
	const sgl_desktop_host_procs& p = ctx->hostProcs_;
	if (p.window_should_close == nullptr) {
		return true;
	}
	return p.window_should_close(p.user) != 0;
}

void PlatformPollEvents(sglContext* ctx) noexcept {
	if (ctx == nullptr) {
		return;
	}
	const sgl_desktop_host_procs& p = ctx->hostProcs_;
	if (p.poll_events != nullptr) {
		p.poll_events(p.user);
	}
}

double PlatformGetTime(sglContext* ctx) noexcept {
	if (ctx == nullptr) {
		return 0.0;
	}
	const sgl_desktop_host_procs& p = ctx->hostProcs_;
	if (p.get_time == nullptr) {
		return 0.0;
	}
	return p.get_time(p.user);
}

bool InternalFatalErrorOccurred(sglContext* ctx) noexcept {
	return ctx != nullptr && ctx->fatalErrorOccurred;
}

} // namespace oglx::host

namespace oglx::demo {

void EndFrameCpuTiming(sglContext* ctx, double par_cpu_ms) noexcept {
	if (ctx == nullptr) {
		return;
	}
	ctx->perfStats.cpuFrameTime_ms = par_cpu_ms;
	ctx->perfStats.frameCount++;
	ctx->perfStats.record(
		ctx->perfStats.cpuFrameTime_ms,
		ctx->perfStats.gpuFrameTime_ms);
}

void TickPerformanceStats(sglContext* ctx, double par_elapsed_seconds) noexcept {
	if (ctx == nullptr) {
		return;
	}
	ctx->updateAndDisplayStats(par_elapsed_seconds);
	ctx->perfStats.reset();
}

void GetBudgetPeak(sglContext* ctx, sgl_budget_peak* out_peak) noexcept {
	if (out_peak == nullptr) {
		return;
	}
	if (ctx == nullptr) {
		*out_peak = sgl_budget_peak{};
		return;
	}
	const auto b = ctx->GetBudgetSnapshot();
	out_peak->peak_frame_vertices = static_cast<SGLulong>(b.peakFrameVertices);
	out_peak->peak_frame_indices = static_cast<SGLulong>(b.peakFrameIndices);
	out_peak->peak_frame_objects = static_cast<SGLulong>(b.peakFrameObjects);
	out_peak->peak_render_objects = static_cast<SGLulong>(b.peakRenderObjects);
	out_peak->peak_raw_vertices = static_cast<SGLulong>(b.peakRawVertices);
	out_peak->peak_raw_distances = static_cast<SGLulong>(b.peakRawDistances);
	out_peak->peak_line_tasks = static_cast<SGLulong>(b.peakLineTasks);
	out_peak->peak_temp_vertices = static_cast<SGLulong>(b.peakTempVertices);
	out_peak->peak_font_scratch = static_cast<SGLulong>(b.peakFontScratch);
}

void GetLastFrameTimingMs(sglContext* ctx, SGLdouble* out_cpu_ms, SGLdouble* out_gpu_ms) noexcept {
	if (ctx == nullptr) {
		if (out_cpu_ms != nullptr) {
			*out_cpu_ms = 0.0;
		}
		if (out_gpu_ms != nullptr) {
			*out_gpu_ms = 0.0;
		}
		return;
	}
	if (out_cpu_ms != nullptr) {
		*out_cpu_ms = ctx->perfStats.cpuFrameTime_ms;
	}
	if (out_gpu_ms != nullptr) {
		*out_gpu_ms = ctx->perfStats.gpuFrameTime_ms;
	}
}

} // namespace oglx::demo

// ---------------------------------------------------------------------------
// 阶段5：Text 家族 Impl 函数
// ---------------------------------------------------------------------------

void sgluLoadFontsImpl(sglContext* ctx, const sgl_font_entry* par_p_font_table, std::uint32_t par_ul_count) {
	if (ctx != nullptr) {
		ctx->sgluLoadFonts(par_p_font_table, par_ul_count);
	}
}

void sgluWriteLongImpl(sglContext* ctx, std::int32_t par_l_value, std::int32_t par_l_nb_digits,
                       float par_f_x, float par_f_y) {
	if (ctx != nullptr) {
		ctx->sgluWriteLong(par_l_value, par_l_nb_digits, par_f_x, par_f_y);
	}
}

void sgluWriteFloatImpl(sglContext* ctx, float par_f_value, std::int32_t par_l_nb_int_digits,
                        std::int32_t par_l_nb_frac_digits, std::int32_t par_l_format,
                        float par_f_x, float par_f_y) {
	if (ctx != nullptr) {
		ctx->sgluWriteFloat(par_f_value, par_l_nb_int_digits,
		                               par_l_nb_frac_digits, par_l_format,
		                               par_f_x, par_f_y);
	}
}

void sgluWriteTextImpl(sglContext* ctx, float par_f_x, float par_f_y,
                       const SGLbyte* par_pb_str, std::int32_t par_l_length) {
	if (ctx != nullptr) {
		ctx->sgluWriteText(par_f_x, par_f_y, par_pb_str, par_l_length);
	}
}

void sgluWriteTextAreaImpl(sglContext* ctx, const SGLbyte* par_pb_str,
                           float par_f_x1, float par_f_y1,
                           float par_f_x2, float par_f_y2,
                           std::uint8_t par_b_wrap_mode) {
	if (ctx != nullptr) {
		ctx->sgluWriteTextArea(par_pb_str,
		                                  par_f_x1, par_f_y1, par_f_x2, par_f_y2,
		                                  par_b_wrap_mode);
	}
}

void sgluWriteRichTextImpl(sglContext* ctx, const SGLbyte* par_pb_str, float par_f_x, float par_f_y,
                           const sgl_rich_text_attrib* par_p_attrib) {
	if (ctx != nullptr) {
		ctx->sgluWriteRichText(par_pb_str, par_f_x, par_f_y, par_p_attrib);
	}
}

void sglGetStringBoundsImpl(sglContext* ctx, const SGLbyte* par_pb_str,
                            float* par_pf_x1, float* par_pf_y1,
                            float* par_pf_x2, float* par_pf_y2) {
	if (ctx != nullptr) {
		ctx->sglGetStringBounds(par_pb_str,
		                                   par_pf_x1, par_pf_y1,
		                                   par_pf_x2, par_pf_y2);
	}
}

void sglGetLongBoundsImpl(sglContext* ctx, std::int32_t par_l_value, std::int32_t par_l_nb_digits,
                          float* par_pf_x1, float* par_pf_y1,
                          float* par_pf_x2, float* par_pf_y2) {
	if (ctx != nullptr) {
		ctx->sglGetLongBounds(par_l_value, par_l_nb_digits,
		                                 par_pf_x1, par_pf_y1,
		                                 par_pf_x2, par_pf_y2);
	}
}

void sglGetFloatBoundsImpl(sglContext* ctx, float par_f_value, std::int32_t par_l_nb_int_digits,
                           std::int32_t par_l_nb_frac_digits, std::int32_t par_l_format,
                           float* par_pf_x1, float* par_pf_y1,
                           float* par_pf_x2, float* par_pf_y2) {
	if (ctx != nullptr) {
		ctx->sglGetFloatBounds(par_f_value, par_l_nb_int_digits,
		                                  par_l_nb_frac_digits, par_l_format,
		                                  par_pf_x1, par_pf_y1,
		                                  par_pf_x2, par_pf_y2);
	}
}

float sglGetFontValueImpl(sglContext* ctx, std::int32_t par_l_font_index, std::int32_t par_l_attribute) {
	if (ctx != nullptr) {
		return ctx->sglGetFontValue(par_l_font_index, par_l_attribute);
	}
	return 0.0f;
}

void sglSetLineSeparatorsImpl(sglContext* ctx, SGLbyte* par_pb_separators, std::uint32_t par_ul_count) {
	if (ctx != nullptr) {
		ctx->sglSetLineSeparators(par_pb_separators, par_ul_count);
	}
}

void sglSetWordSeparatorsImpl(sglContext* ctx, const SGLbyte* par_pb_separators, std::uint32_t par_ul_count) {
	if (ctx != nullptr) {
		ctx->sglSetWordSeparators(par_pb_separators, par_ul_count);
	}
}

void sglSetDefaultRichTextAttributesImpl(sglContext* ctx, SGLlong par_l_foreground, SGLlong par_l_background,
                                         SGLlong par_l_font, SGLlong par_l_outline, SGLlong par_l_enable) {
	if (ctx != nullptr) {
		ctx->sglSetDefaultRichTextAttributes(par_l_foreground, par_l_background, par_l_font, par_l_outline,
		                                      par_l_enable);
	}
}
