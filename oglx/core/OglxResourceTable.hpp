#pragma once

#include "oglx/api/sgl_types.hpp"
#include <array>

// ============================================================
// OglxResourceTable
//
// 职责：管理 SGL 三张资源表（颜色、线宽、线型），
//       提供安全的索引访问（超界时返回首元素并推错误）。
//
// 对应 main.cpp 中的 colorTable、lineWidthTable、lineStippleTable。
//
// DO-178C：
//  - 容量由编译期常量决定，绝不动态分配。
//  - 表内容在 sglInit 阶段由 sglInitColorTable / sglInitLineWidthTable /
//    sglInitLineStippleTable 一次性填入，之后只读。
// ============================================================

// 支持的最大资源表条目数
constexpr uint32_t OGLX_MAX_COLORS       = 256U;
constexpr uint32_t OGLX_MAX_LINE_WIDTHS  = 128U;
// 须 ≥ initSGLTables 中线型表条数（当前为 100），与线宽表上界对齐
constexpr uint32_t OGLX_MAX_STIPPLES     = 128U;

struct OglxColorEntry final {
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
};

struct OglxLineWidthEntry final {
    float lineWidth  = 1.0f;  // 颜色线宽（像素）
    float colorWidth = 1.0f;  // 与 lineWidth 相同或不同
    float haloWidth  = 0.0f;  // 光晕额外扩展宽度
};

struct OglxLineStippleEntry final {
    uint16_t pattern = 0xFFFFU; // 16位线型掩码
    float    factor  = 1.0f;   // 缩放因子
};

class OglxResourceTable final {
public:
    // ------ 初始化接口（sglInit 阶段调用） ------

    // 初始化颜色表
    bool InitColorTable(const sgl_color* colors, uint32_t count) noexcept;

    // 初始化线宽表
    bool InitLineWidthTable(const sgl_line_width* widths, uint32_t count) noexcept;

    // 初始化线型表
    bool InitStippleTable(const sgl_linestipple* stipples, uint32_t count) noexcept;

    // 全部重置为默认值（sglInit 前调用）
    void Reset() noexcept;

    // ------ 运行时只读访问 ------

    const OglxColorEntry&      GetColor(uint32_t idx)    const noexcept;
    const OglxLineWidthEntry&  GetLineWidth(uint32_t idx) const noexcept;
    const OglxLineStippleEntry& GetStipple(uint32_t idx)  const noexcept;

    uint32_t GetColorCount()    const noexcept { return colorCount_; }
    uint32_t GetLineWidthCount() const noexcept{ return lineWidthCount_; }
    uint32_t GetStippleCount()  const noexcept { return stippleCount_; }

    // 安全索引夹位（返回夹位后的有效索引）
    uint32_t ClampColorIndex(uint32_t idx)    const noexcept;
    uint32_t ClampLineWidthIndex(uint32_t idx) const noexcept;
    uint32_t ClampStippleIndex(uint32_t idx)  const noexcept;

private:
    std::array<OglxColorEntry,       OGLX_MAX_COLORS>      colorTable_{};
    std::array<OglxLineWidthEntry,   OGLX_MAX_LINE_WIDTHS>  lineWidthTable_{};
    std::array<OglxLineStippleEntry, OGLX_MAX_STIPPLES>     stippleTable_{};

    uint32_t colorCount_     = 0U;
    uint32_t lineWidthCount_ = 0U;
    uint32_t stippleCount_   = 0U;

    // 默认条目（索引越界时返回）
    static const OglxColorEntry      kDefaultColor;
    static const OglxLineWidthEntry  kDefaultLineWidth;
    static const OglxLineStippleEntry kDefaultStipple;
};
