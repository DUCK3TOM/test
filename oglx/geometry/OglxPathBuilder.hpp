#pragma once

#include <cassert>
#include "oglx/api/sgl_types.hpp"
#include "oglx/geometry/OglxArcGenerator.hpp"
#include "oglx/geometry/OglxBezierGenerator.hpp"
#include <array>

// ============================================================
// OglxPathBuilder
//
// 职责：实现 SVG Path 语义（MoveTo/LineTo/CubicBezier/ClosePath 等），
//       收集子路径顶点，供 OglxFrameBuilder::AppendTriangleList 或
//       AppendRawLineVertices 使用。
//
// 对应 main.cpp 中的：
//   isBuildingPath、currentPathSubPaths、currentPathPosition、
//   lastPathStartPoint、currentPathHasMoveTo、lastControlPoint、
//   lastCommandWasBezier 及其对应的 sglMoveTo/LineTo/CubicBezier 等 Impl 函数。
//
// DO-178C：固定容量 subpath 和 vertex 缓冲，无动态分配。
// ============================================================

// 单条子路径（最多 OGLX_MAX_SUBPATH_VERTS 顶点）
struct OglxSubPath final {
    std::array<OglxVertex, OGLX_MAX_SUBPATH_VERTS> verts{};
    uint32_t count = 0U;

    bool AddVertex(float x, float y) noexcept {
        if (count >= OGLX_MAX_SUBPATH_VERTS) {
            assert(count == OGLX_MAX_SUBPATH_VERTS);
            return false;
        }
        assert(count < OGLX_MAX_SUBPATH_VERTS);
        verts[count].pos      = { x, y };
        verts[count].texCoord = { 0.0f, 0.0f };
        verts[count].objectID = 0U;
        verts[count].segmentLength = 0.0f;
        ++count;
        assert(count <= OGLX_MAX_SUBPATH_VERTS);
        return true;
    }
};

class OglxPathBuilder final {
public:
    // 初始化（sglBeginPath 前调用）
    void Reset() noexcept;

    // sglBeginPath / sglEndPath 状态
    void BeginPath(uint8_t mode) noexcept; // mode = SGL_OUTLINE / SGL_FILL
    bool IsBuilding() const noexcept { return building_; }
    uint8_t GetMode() const noexcept { return pathMode_; }

    // ------ Path 命令 ------

    bool MoveTo(float x, float y) noexcept;
    bool LineTo(float x, float y) noexcept;
    bool ClosePath() noexcept;

    bool CubicBezierTo(float cp1x, float cp1y,
                        float cp2x, float cp2y,
                        float ex, float ey,
                        uint32_t segments) noexcept;

    bool QuadraticBezierTo(float cpx, float cpy,
                            float ex, float ey,
                            uint32_t segments) noexcept;

    bool SmoothCubicBezierTo(float cp2x, float cp2y,
                               float ex, float ey,
                               uint32_t segments) noexcept;

    bool SmoothQuadraticBezierTo(float ex, float ey,
                                  uint32_t segments) noexcept;

    bool EllipticalArcTo(float rx, float ry,
                          float xAxisRotationDeg,
                          bool largeArcFlag, bool sweepFlag,
                          float ex, float ey,
                          uint32_t segments) noexcept;

    // ------ 子路径访问 ------

    uint32_t GetSubPathCount() const noexcept { return subPathCount_; }
    const OglxSubPath& GetSubPath(uint32_t idx) const noexcept;

    float GetCurrentX() const noexcept { return currentX_; }
    float GetCurrentY() const noexcept { return currentY_; }

private:
    bool    building_           = false;
    uint8_t pathMode_           = SGL_OUTLINE;

    float   currentX_           = 0.0f;
    float   currentY_           = 0.0f;
    float   startX_             = 0.0f;
    float   startY_             = 0.0f;
    float   lastControlX_       = 0.0f;
    float   lastControlY_       = 0.0f;
    bool    lastWasBezier_      = false;
    bool    hasMoveTo_          = false;

    uint32_t                                    subPathCount_ = 0U;
    std::array<OglxSubPath, OGLX_MAX_SUBPATHS>  subPaths_{};

    // 辅助：确保当前子路径存在
    bool EnsureCurrentSubPath() noexcept;
    OglxSubPath* CurrentSubPath() noexcept;

    // 追加离散化点序列到当前子路径
    bool AppendPoints(const OglxVertex* verts, uint32_t count) noexcept;

    static const OglxSubPath kEmptySubPath;
};
