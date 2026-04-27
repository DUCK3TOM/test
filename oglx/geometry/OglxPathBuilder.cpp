#include "oglx/geometry/OglxPathBuilder.hpp"
#include "oglx/core/OglxBudget.hpp"
#include <cassert>
#include <cmath>

namespace {
bool sPathBuilderSubpathSlotsWarn90 = false;
bool sPathBuilderSubpathVertsWarn90  = false;
} // namespace

const OglxSubPath OglxPathBuilder::kEmptySubPath{};

void OglxPathBuilder::Reset() noexcept {
    sPathBuilderSubpathSlotsWarn90 = false;
    sPathBuilderSubpathVertsWarn90  = false;
    building_      = false;
    pathMode_      = SGL_OUTLINE;
    currentX_      = 0.0f;
    currentY_      = 0.0f;
    startX_        = 0.0f;
    startY_        = 0.0f;
    lastControlX_  = 0.0f;
    lastControlY_  = 0.0f;
    lastWasBezier_ = false;
    hasMoveTo_     = false;
    subPathCount_  = 0U;
    // 清零子路径计数（内容不必清零，count 为 0 即可）
    for (auto& sp : subPaths_) { sp.count = 0U; }
}

void OglxPathBuilder::BeginPath(uint8_t mode) noexcept {
    Reset();
    building_ = true;
    pathMode_ = mode;
}

const OglxSubPath& OglxPathBuilder::GetSubPath(uint32_t idx) const noexcept {
    if (idx >= subPathCount_) { return kEmptySubPath; }
    return subPaths_[idx];
}

OglxSubPath* OglxPathBuilder::CurrentSubPath() noexcept {
    if (subPathCount_ == 0U) { return nullptr; }
    return &subPaths_[subPathCount_ - 1U];
}

bool OglxPathBuilder::EnsureCurrentSubPath() noexcept {
    if (subPathCount_ == 0U || !hasMoveTo_) {
        // 没有有效的子路径，隐式从当前点开始
        OglxBudgetMaybeWarn90(static_cast<std::size_t>(subPathCount_), static_cast<std::size_t>(OGLX_MAX_SUBPATHS),
                              sPathBuilderSubpathSlotsWarn90, "path_builder_subpath_slots");
        if (subPathCount_ >= OGLX_MAX_SUBPATHS) { return false; }
        OglxSubPath& sp = subPaths_[subPathCount_++];
        sp.count = 0U;
        sp.AddVertex(currentX_, currentY_);
        startX_   = currentX_;
        startY_   = currentY_;
        hasMoveTo_ = true;
    }
    return true;
}

bool OglxPathBuilder::AppendPoints(const OglxVertex* verts, uint32_t count) noexcept {
    if (!EnsureCurrentSubPath()) { return false; }
    OglxSubPath* sp = CurrentSubPath();
    if (sp == nullptr) { return false; }
    assert(sp->count <= OGLX_MAX_SUBPATH_VERTS);
    for (uint32_t i = 0U; i < count; ++i) {
        assert(sp->count <= OGLX_MAX_SUBPATH_VERTS);
        OglxBudgetMaybeWarn90(static_cast<std::size_t>(sp->count), static_cast<std::size_t>(OGLX_MAX_SUBPATH_VERTS),
                              sPathBuilderSubpathVertsWarn90, "path_builder_subpath_vertices");
        if (!sp->AddVertex(verts[i].pos[0], verts[i].pos[1])) { return false; }
    }
    return true;
}

bool OglxPathBuilder::MoveTo(float x, float y) noexcept {
    if (!building_) { return false; }
    OglxBudgetMaybeWarn90(static_cast<std::size_t>(subPathCount_), static_cast<std::size_t>(OGLX_MAX_SUBPATHS),
                          sPathBuilderSubpathSlotsWarn90, "path_builder_subpath_slots");
    if (subPathCount_ >= OGLX_MAX_SUBPATHS) { return false; }

    // 开启新子路径
    OglxSubPath& sp = subPaths_[subPathCount_++];
    sp.count = 0U;
    sp.AddVertex(x, y);

    currentX_      = x;
    currentY_      = y;
    startX_        = x;
    startY_        = y;
    hasMoveTo_     = true;
    lastWasBezier_ = false;
    return true;
}

bool OglxPathBuilder::LineTo(float x, float y) noexcept {
    if (!building_) { return false; }
    if (!EnsureCurrentSubPath()) { return false; }
    OglxSubPath* sp = CurrentSubPath();
    if (sp == nullptr) { return false; }
    OglxBudgetMaybeWarn90(static_cast<std::size_t>(sp->count), static_cast<std::size_t>(OGLX_MAX_SUBPATH_VERTS),
                          sPathBuilderSubpathVertsWarn90, "path_builder_subpath_vertices");
    if (!sp->AddVertex(x, y)) { return false; }
    currentX_      = x;
    currentY_      = y;
    lastWasBezier_ = false;
    return true;
}

bool OglxPathBuilder::ClosePath() noexcept {
    if (!building_ || !hasMoveTo_) { return false; }
    // 追加起始点以闭合路径
    OglxSubPath* sp = CurrentSubPath();
    if (sp == nullptr) { return false; }
    if (!sp->AddVertex(startX_, startY_)) { return false; }
    currentX_      = startX_;
    currentY_      = startY_;
    lastWasBezier_ = false;
    hasMoveTo_     = false;
    return true;
}

bool OglxPathBuilder::CubicBezierTo(float cp1x, float cp1y,
                                      float cp2x, float cp2y,
                                      float ex, float ey,
                                      uint32_t segments) noexcept
{
    if (!building_) { return false; }
    if (!EnsureCurrentSubPath()) { return false; }

    static OglxVertex tempBuf[OGLX_MAX_TEMP_VERTICES];
    const uint32_t count = OglxBezierGenerator::GenerateCubic(
        currentX_, currentY_,
        cp1x, cp1y, cp2x, cp2y, ex, ey,
        segments, tempBuf, OGLX_MAX_TEMP_VERTICES);

    if (!AppendPoints(tempBuf, count)) { return false; }
    currentX_      = ex;
    currentY_      = ey;
    lastControlX_  = cp2x;
    lastControlY_  = cp2y;
    lastWasBezier_ = true;
    return true;
}

bool OglxPathBuilder::QuadraticBezierTo(float cpx, float cpy,
                                          float ex, float ey,
                                          uint32_t segments) noexcept
{
    if (!building_) { return false; }
    if (!EnsureCurrentSubPath()) { return false; }

    static OglxVertex tempBuf[OGLX_MAX_TEMP_VERTICES];
    const uint32_t count = OglxBezierGenerator::GenerateQuadratic(
        currentX_, currentY_,
        cpx, cpy, ex, ey,
        segments, tempBuf, OGLX_MAX_TEMP_VERTICES);

    if (!AppendPoints(tempBuf, count)) { return false; }
    currentX_      = ex;
    currentY_      = ey;
    lastControlX_  = cpx;
    lastControlY_  = cpy;
    lastWasBezier_ = true;
    return true;
}

bool OglxPathBuilder::SmoothCubicBezierTo(float cp2x, float cp2y,
                                            float ex, float ey,
                                            uint32_t segments) noexcept
{
    if (!building_) { return false; }
    if (!EnsureCurrentSubPath()) { return false; }

    static OglxVertex tempBuf[OGLX_MAX_TEMP_VERTICES];
    const uint32_t count = OglxBezierGenerator::GenerateSmoothCubic(
        currentX_, currentY_,
        lastControlX_, lastControlY_,
        cp2x, cp2y, ex, ey,
        segments, tempBuf, OGLX_MAX_TEMP_VERTICES);

    if (!AppendPoints(tempBuf, count)) { return false; }
    currentX_      = ex;
    currentY_      = ey;
    lastControlX_  = cp2x;
    lastControlY_  = cp2y;
    lastWasBezier_ = true;
    return true;
}

bool OglxPathBuilder::SmoothQuadraticBezierTo(float ex, float ey,
                                                uint32_t segments) noexcept
{
    if (!building_) { return false; }
    if (!EnsureCurrentSubPath()) { return false; }

    static OglxVertex tempBuf[OGLX_MAX_TEMP_VERTICES];
    const uint32_t count = OglxBezierGenerator::GenerateSmoothQuadratic(
        currentX_, currentY_,
        lastControlX_, lastControlY_,
        lastWasBezier_,
        ex, ey,
        segments, tempBuf, OGLX_MAX_TEMP_VERTICES);

    if (!AppendPoints(tempBuf, count)) { return false; }
    const float newCtrlX = lastWasBezier_ ? (2.0f * currentX_ - lastControlX_) : currentX_;
    const float newCtrlY = lastWasBezier_ ? (2.0f * currentY_ - lastControlY_) : currentY_;
    lastControlX_  = newCtrlX;
    lastControlY_  = newCtrlY;
    currentX_      = ex;
    currentY_      = ey;
    lastWasBezier_ = true;
    return true;
}

bool OglxPathBuilder::EllipticalArcTo(float rx, float ry,
                                        float xAxisRotationDeg,
                                        bool largeArcFlag, bool sweepFlag,
                                        float ex, float ey,
                                        uint32_t segments) noexcept
{
    if (!building_) { return false; }
    if (!EnsureCurrentSubPath()) { return false; }

    const float phiRad = xAxisRotationDeg * (3.14159265358979323846f / 180.0f);
    const float absRx  = (rx < 0.0f) ? -rx : rx;
    const float absRy  = (ry < 0.0f) ? -ry : ry;

    if (absRx < SGL_EPSILON_THRESHOLD || absRy < SGL_EPSILON_THRESHOLD) {
        return LineTo(ex, ey);
    }

    const ArcCenterParams params = OglxArcGenerator::ComputeArcCenter(
        currentX_, currentY_, ex, ey,
        absRx, absRy, phiRad, largeArcFlag, sweepFlag);

    static OglxVertex tempBuf[OGLX_MAX_TEMP_VERTICES];
    const uint32_t count = OglxArcGenerator::GenerateEllipticalArcVertices(
        params, phiRad, segments, tempBuf, OGLX_MAX_TEMP_VERTICES);

    if (!AppendPoints(tempBuf, count)) { return false; }
    currentX_      = ex;
    currentY_      = ey;
    lastWasBezier_ = false;
    return true;
}
