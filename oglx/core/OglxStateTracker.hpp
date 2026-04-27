#pragma once

#include "oglx/api/sgl_types.hpp"

// ============================================================
// OglxStateTracker
//
// 职责：拦截 sgl* 中与管线选择相关的状态（颜色索引、线宽索引、透明度、
// RenderState 材质/混合开关等），对外仅通过 DerivePipelineKey / Make*PipelineKey
// 输出有限的 PipelineStateKey。
// DO-178C：无动态分配，无异常，所有操作 noexcept。
// ============================================================

enum class SglEnableResult : std::uint8_t {
    Ok,
    MaterialStateConflict,
    Unsupported,
};

class OglxStateTracker final {
public:
    // ------ 初始化与重置 ------

    // 每帧 sglReset() 调用时重置帧内瞬态状态（不清除资源表索引）
    void ResetPerFrame() noexcept;

    // 完全重置（初始化阶段调用）
    void ResetFull() noexcept;

    // sglRestoreStates：从快照恢复管线相关状态（不经 Enable 冲突检测）
    void RestorePipelineAppearance(
        uint32_t colorIndex,
        uint32_t haloColorIndex,
        float alpha01,
        uint32_t lineWidthIndex,
        uint32_t lineStippleIndex,
        bool lineCapsRounded,
        bool lineHaloing,
        bool polygonSmooth,
        bool texturing,
        bool modulate,
        bool tessellation,
        bool gradient,
        bool haloSameLevel) noexcept;

    // ------ 图元状态 ------

    void SetGraphicType(GraphicType type) noexcept    { currentGraphicType_   = type; }
    GraphicType GetGraphicType() const noexcept        { return currentGraphicType_; }

    void SetBuildingPrimitive(bool v) noexcept         { isBuildingPrimitive_ = v; }
    bool IsBuildingPrimitive() const noexcept          { return isBuildingPrimitive_; }

    // ------ 外观属性 ------

    void SetColorIndex(uint32_t idx) noexcept          { colorIndex_      = idx; }
    uint32_t GetColorIndex() const noexcept            { return colorIndex_; }

    void SetHaloColorIndex(uint32_t idx) noexcept      { haloColorIndex_  = idx; }
    uint32_t GetHaloColorIndex() const noexcept        { return haloColorIndex_; }

    // par_l_alpha 范围 [0, 100]，内部换算为 [0.0, 1.0]
    void SetTransparency(float alpha01) noexcept       { currentAlpha_ = alpha01; }
    float GetAlpha() const noexcept                    { return currentAlpha_; }

    void SetLineWidthIndex(uint32_t idx) noexcept      { lineWidthIndex_  = idx; }
    uint32_t GetLineWidthIndex() const noexcept        { return lineWidthIndex_; }

    void SetLineStippleIndex(uint32_t idx) noexcept    { lineStippleIndex_ = idx; }
    uint32_t GetLineStippleIndex() const noexcept      { return lineStippleIndex_; }

    void SetLineCapsRounded(bool v) noexcept           { lineCapsRounded_ = v; }
    bool IsLineCapsRounded() const noexcept            { return lineCapsRounded_; }

    // ------ RenderState 开关 ------

    SglEnableResult Enable(RenderState cap) noexcept;
    void Disable(RenderState cap) noexcept;
    bool IsEnabled(RenderState cap) const noexcept;

    bool IsLineHaloingEnabled()  const noexcept { return flags_.lineHaloing; }
    bool IsPolygonSmoothEnabled() const noexcept{ return flags_.polygonSmooth; }
    bool IsTexturingEnabled()    const noexcept { return flags_.texturing; }
    bool IsModulateEnabled()     const noexcept { return flags_.modulate; }
    bool IsTessellationEnabled() const noexcept { return flags_.tessellation; }
    bool IsGradientEnabled()     const noexcept { return flags_.gradient; }
    bool IsHaloSameLevelEnabled() const noexcept { return flags_.haloSameLevel; }

    // ------ 弧段状态 ------

    void SetArcSegmentPending(bool v) noexcept    { arcSegmentPending_ = v; }
    bool IsArcSegmentPending() const noexcept     { return arcSegmentPending_; }

    void SetArcSegmentClockwise(bool v) noexcept  { arcSegmentCW_ = v; }
    bool IsArcSegmentClockwise() const noexcept   { return arcSegmentCW_; }

    void SetArcSegmentAngle(float a) noexcept     { arcSegmentAngle_ = a; }
    float GetArcSegmentAngle() const noexcept     { return arcSegmentAngle_; }

    // ------ AOT 管线键推导 ------

    // 根据当前状态推导 PipelineStateKey
    PipelineStateKey DerivePipelineKey() const noexcept;

    // 推导当前材质类型
    MaterialType DeriveMaterialType() const noexcept;

    // 推导当前混合模式
    BlendMode DeriveBlendMode() const noexcept;

    // 阶段4：与 VkscPipelineLibrary manifest 对齐的静态键构造（CPU 图元 / 路径填充）
    static PipelineStateKey MakeSolidPipelineKey(bool gradient, bool texture, bool transparent) noexcept;

    // 线段统一管线（compute 扩展几何）
    static PipelineStateKey MakeLinePipelineKey(bool transparent) noexcept;

    // 字图集管线（始终透明混合）
    static PipelineStateKey MakeFontAtlasPipelineKey() noexcept;

    // 渐变与纹理互斥（第一阶段 AOT 仅一种材质管线）
    static bool IsExclusiveMaterialFlags(bool gradient, bool texture) noexcept;

    // ------ 验证辅助 ------

    static bool IsValidGraphicType(GraphicType v) noexcept;
    static bool IsValidRenderState(RenderState v) noexcept;

private:
    // 图元构建状态
    bool        isBuildingPrimitive_ = false;
    GraphicType currentGraphicType_  = GraphicType::SGL_POLYGON;

    // 外观属性索引
    uint32_t colorIndex_       = 0U;
    uint32_t haloColorIndex_   = 1U;
    float    currentAlpha_     = 1.0f;
    uint32_t lineWidthIndex_   = 0U;
    uint32_t lineStippleIndex_ = 0U;
    bool     lineCapsRounded_  = false;

    // RenderState 位域（节省内存，DO-178C 友好）
    struct RenderFlags final {
        bool lineHaloing    = false;
        bool polygonSmooth  = false;
        bool texturing      = false;
        bool modulate       = false;
        bool tessellation   = false;
        bool gradient       = false;
        bool haloSameLevel  = false;
    } flags_{};

    // 弧段临时状态
    bool  arcSegmentPending_ = false;
    bool  arcSegmentCW_      = false;
    float arcSegmentAngle_   = 0.0f;
};
