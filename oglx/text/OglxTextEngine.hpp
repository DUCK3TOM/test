#pragma once

#include "oglx/api/sgl_types.hpp"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

/// 单次 sglu* 文字路径上允许展开的最大字符数（与历史 OGLX_MAX_FONT_CHARS_PER_CALL 一致）
inline constexpr std::size_t OGLX_TEXT_MAX_CHARS_PER_CALL = 4096U;

/// 排版所需快照（活动字体、当前 em、对齐）；由 sglContext 从 stateTracker / 线宽表组装
struct OglxTextLayoutEnv {
	const sgl_font_entry& activeFont;
	float em = 24.0f;
	std::int32_t textAlignH = SGL_ALIGN_LEFT;
	std::int32_t textAlignV = SGL_ALIGN_BOTTOM;
};

/// 文本区域：在布局环境上附加行分隔符表
struct OglxTextAreaEnv : OglxTextLayoutEnv {
	const SGLbyte* lineSeparators = nullptr;
	std::uint32_t lineSepCount = 0U;

	OglxTextAreaEnv(const OglxTextLayoutEnv& layout, const SGLbyte* sep, std::uint32_t nsep) noexcept
		: OglxTextLayoutEnv(layout), lineSeparators(sep), lineSepCount(nsep) {}
};

/// 字符映射、em 缩放、换行与四边形生成。
/// 顶点批次通过 SetQuadCommit 交给 Context（如 commitFontStringQuads），与即时模式写入
/// OglxGeometryAssembler 同属 CPU 侧几何收集，最终进入同一帧顶点/索引与 FONT_ATLAS RenderObject 路径。
class OglxTextEngine final {
public:
	using QuadCommitFn = std::function<void(const std::vector<OglxVertex>&)>;
	using LogFn = std::function<void(const std::string&)>;

	void SetQuadCommit(QuadCommitFn fn) noexcept { quadCommit_ = std::move(fn); }
	void SetLogFatal(LogFn fn) noexcept { logFatal_ = std::move(fn); }

	void ReserveScratch(std::size_t maxVertices);

	/// R8 图集回退：内嵌 5×7 点阵（与字模 UV 16×6 网格约定一致）
	static void BuildBuiltinFontAtlas(std::vector<unsigned char>& buf, int& w, int& h);

	/// 将外部字体表写入静态容量表（默认填充字形格子 UV）
	static void LoadFontsInto(sgl_font_entry* destTable, std::uint32_t* destCount,
	                          const sgl_font_entry* src, std::uint32_t srcCount) noexcept;

	static unsigned char ToRenderableAscii(unsigned char c) noexcept;

	float GlyphAdvanceScaled(const sgl_font_entry& fe, unsigned char c, float em) const noexcept;
	float MeasureStringWidth(const OglxTextLayoutEnv& env, const SGLbyte* str) const noexcept;
	void ComputeAlignedOrigin(const OglxTextLayoutEnv& env, const SGLbyte* str,
	                          float x, float y, float& penX, float& baseY) const noexcept;

	void LayoutAndDrawString(const OglxTextLayoutEnv& env, const SGLbyte* str, float penX, float baseY);
	void DrawString8Legacy(const OglxTextLayoutEnv& env, const SGLbyte* str, float x, float y);
	void DrawTextArea(const OglxTextAreaEnv& env, const SGLbyte* str,
	                  float x1, float y1, float x2, float y2, std::uint8_t wrapMode);
	void DrawFormattedLong(const OglxTextLayoutEnv& env, std::int32_t value, std::int32_t nbDigits, float x, float y);
	void DrawFormattedFloat(const OglxTextLayoutEnv& env, float value,
	                        std::int32_t nbIntDigits, std::int32_t nbFracDigits, std::int32_t format, float x, float y);
	void DrawAlignedString(const OglxTextLayoutEnv& env, const SGLbyte* str, float x, float y);

	std::size_t ScratchVertexCount() const noexcept { return fontBatchScratch_.size(); }

private:
	void CommitScratchIfAny();
	void LogExceededBudget(const char* msg);

	std::vector<OglxVertex> fontBatchScratch_;
	QuadCommitFn quadCommit_{};
	LogFn logFatal_{};
};
