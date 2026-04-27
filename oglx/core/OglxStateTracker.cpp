#include "oglx/core/OglxStateTracker.hpp"

void OglxStateTracker::ResetPerFrame() noexcept {
    isBuildingPrimitive_ = false;

    // 弧段状态清零
    arcSegmentPending_ = false;
    arcSegmentCW_      = false;
    arcSegmentAngle_   = 0.0f;

    // 关闭所有 RenderState 开关（每帧重置，由调用方在 sglReset 后重新设置）
    flags_ = RenderFlags{};

    // 外观属性回到默认值
    colorIndex_       = 0U;
    haloColorIndex_   = 1U;
    currentAlpha_     = 1.0f;
    lineWidthIndex_   = 0U;
    lineStippleIndex_ = 0U;
    lineCapsRounded_  = false;
}

void OglxStateTracker::ResetFull() noexcept {
    ResetPerFrame();
    currentGraphicType_ = GraphicType::SGL_POLYGON;
}

void OglxStateTracker::RestorePipelineAppearance(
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
    bool haloSameLevel) noexcept {
    colorIndex_       = colorIndex;
    haloColorIndex_   = haloColorIndex;
    currentAlpha_     = alpha01;
    lineWidthIndex_   = lineWidthIndex;
    lineStippleIndex_ = lineStippleIndex;
    lineCapsRounded_  = lineCapsRounded;
    flags_.lineHaloing   = lineHaloing;
    flags_.polygonSmooth = polygonSmooth;
    flags_.texturing     = texturing;
    flags_.modulate      = modulate;
    flags_.tessellation  = tessellation;
    flags_.gradient      = gradient;
    flags_.haloSameLevel = haloSameLevel;
}

SglEnableResult OglxStateTracker::Enable(RenderState cap) noexcept {
    switch (cap) {
    case RenderState::SGL_LINE_HALOING:
        flags_.lineHaloing = true;
        return SglEnableResult::Ok;
    case RenderState::SGL_POLYGON_SMOOTH:
        flags_.polygonSmooth = true;
        return SglEnableResult::Ok;
    case RenderState::SGL_TEXTURE_2D:
        if (flags_.gradient) {
            return SglEnableResult::MaterialStateConflict;
        }
        flags_.texturing = true;
        return SglEnableResult::Ok;
    case RenderState::SGL_MODULATE:
        flags_.modulate = true;
        return SglEnableResult::Ok;
    case RenderState::SGL_TESSELLATION:
        return SglEnableResult::Unsupported;
    case RenderState::SGL_GRADIENT:
        if (flags_.texturing) {
            return SglEnableResult::MaterialStateConflict;
        }
        flags_.gradient = true;
        return SglEnableResult::Ok;
    case RenderState::SGL_HALO_SAME_LEVEL:
        flags_.haloSameLevel = true;
        return SglEnableResult::Ok;
    case RenderState::SGL_TEXT_POS_ADJUSTMENT:
        return SglEnableResult::Ok;
    default:
        return SglEnableResult::Ok;
    }
}

void OglxStateTracker::Disable(RenderState cap) noexcept {
    switch (cap) {
    case RenderState::SGL_LINE_HALOING:        flags_.lineHaloing   = false; break;
    case RenderState::SGL_POLYGON_SMOOTH:      flags_.polygonSmooth = false; break;
    case RenderState::SGL_TEXTURE_2D:          flags_.texturing     = false; break;
    case RenderState::SGL_MODULATE:            flags_.modulate      = false; break;
    case RenderState::SGL_TESSELLATION:        flags_.tessellation  = false; break;
    case RenderState::SGL_GRADIENT:            flags_.gradient      = false; break;
    case RenderState::SGL_HALO_SAME_LEVEL:     flags_.haloSameLevel = false; break;
    case RenderState::SGL_TEXT_POS_ADJUSTMENT: break;
    default: break;
    }
}

bool OglxStateTracker::IsEnabled(RenderState cap) const noexcept {
    switch (cap) {
    case RenderState::SGL_LINE_HALOING:    return flags_.lineHaloing;
    case RenderState::SGL_POLYGON_SMOOTH:  return flags_.polygonSmooth;
    case RenderState::SGL_TEXTURE_2D:      return flags_.texturing;
    case RenderState::SGL_MODULATE:        return flags_.modulate;
    case RenderState::SGL_TESSELLATION:    return flags_.tessellation;
    case RenderState::SGL_GRADIENT:        return flags_.gradient;
    case RenderState::SGL_HALO_SAME_LEVEL: return flags_.haloSameLevel;
    default:                               return false;
    }
}

MaterialType OglxStateTracker::DeriveMaterialType() const noexcept {
    if (flags_.gradient)  { return MaterialType::GRADIENT; }
    if (flags_.texturing) { return MaterialType::TEXTURED; }
    return MaterialType::SOLID_COLOR;
}

BlendMode OglxStateTracker::DeriveBlendMode() const noexcept {
    return (currentAlpha_ < 1.0f) ? BlendMode::Transparent : BlendMode::Opaque;
}

PipelineStateKey OglxStateTracker::DerivePipelineKey() const noexcept {
    PipelineStateKey key{};
    key.material  = DeriveMaterialType();
    key.blendMode = DeriveBlendMode();
    return key;
}

PipelineStateKey OglxStateTracker::MakeSolidPipelineKey(bool gradient, bool texture, bool transparent) noexcept {
    PipelineStateKey key{};
    key.blendMode = transparent ? BlendMode::Transparent : BlendMode::Opaque;
    if (gradient) {
        key.material = MaterialType::GRADIENT;
    } else if (texture) {
        key.material = MaterialType::TEXTURED;
    } else {
        key.material = MaterialType::SOLID_COLOR;
    }
    return key;
}

PipelineStateKey OglxStateTracker::MakeLinePipelineKey(bool transparent) noexcept {
    PipelineStateKey key{};
    key.material  = MaterialType::UNIFIED_LINE;
    key.blendMode = transparent ? BlendMode::Transparent : BlendMode::Opaque;
    return key;
}

PipelineStateKey OglxStateTracker::MakeFontAtlasPipelineKey() noexcept {
    PipelineStateKey key{};
    key.material  = MaterialType::FONT_ATLAS;
    key.blendMode = BlendMode::Transparent;
    return key;
}

bool OglxStateTracker::IsExclusiveMaterialFlags(bool gradient, bool texture) noexcept {
    return !(gradient && texture);
}

bool OglxStateTracker::IsValidGraphicType(GraphicType v) noexcept {
    switch (v) {
    case GraphicType::SGL_LINES:
    case GraphicType::SGL_LINE_STRIP:
    case GraphicType::SGL_LINE_LOOP:
    case GraphicType::SGL_POLYGON:
    case GraphicType::SGL_TRIANGLE_STRIP:
        return true;
    default:
        return false;
    }
}

bool OglxStateTracker::IsValidRenderState(RenderState v) noexcept {
    switch (v) {
    case RenderState::SGL_LINE_HALOING:
    case RenderState::SGL_POLYGON_SMOOTH:
    case RenderState::SGL_TEXTURE_2D:
    case RenderState::SGL_MODULATE:
    case RenderState::SGL_TESSELLATION:
    case RenderState::SGL_GRADIENT:
    case RenderState::SGL_HALO_SAME_LEVEL:
    case RenderState::SGL_TEXT_POS_ADJUSTMENT:
        return true;
    default:
        return false;
    }
}
