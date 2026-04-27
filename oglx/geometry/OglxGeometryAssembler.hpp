#pragma once

#include "oglx/api/sgl_types.hpp"
#include <glm/glm.hpp>
#include <cstddef>
#include <cstdint>
#include <tuple>
#include <vector>

class sglContext;

// 与 OglxSglContext.cpp 中路径/即时模式上限保持一致
static constexpr std::size_t OGLX_GEOM_MAX_TEMP_VERTICES       = 65536U;
static constexpr std::size_t OGLX_GEOM_MAX_PATH_SUBPATH_SLOTS  = 64U;
static constexpr std::size_t OGLX_GEOM_MAX_VERTS_PER_SUBPATH   = 65536U;

// ============================================================
// OglxGeometryAssembler
//
// 职责：将 sglVertex / 弧段细分 / 路径子路径收集（贝塞尔与椭圆弧离散化由调用方
// 配合 OglxBezierGenerator 与下列静态辅助完成）转化为 CPU 侧顶点序列，
// 供上层提交到帧缓冲（VBO/IBO 数据源）。
// ============================================================
class OglxGeometryAssembler final {
public:
    OglxGeometryAssembler() noexcept;

    // ---------- 即时模式（sglBegin / sglEnd）----------
    void ClearTemp() noexcept;
    void ReserveTemp(std::size_t capacity);

    std::vector<OglxVertex>& TempVertices() noexcept { return tempVertices_; }
    const std::vector<OglxVertex>& TempVertices() const noexcept { return tempVertices_; }

    // sgluArcSegment：下一顶点触发弧细分
    void SetArcSegmentRequest(bool clockwise, float angleDeg) noexcept;
    void ClearArcSegmentRequest() noexcept;

    // 追加顶点；含弧段插值。maxVertices 通常为 MAX_VERTICES；溢出时返回 false。
    bool AppendVertex2f(float x, float y, std::size_t maxVertices) noexcept;

    bool AppendTexVertex4f(float x, float y, float u, float v, std::size_t maxVertices) noexcept;

    // ---------- sglu* 圆弧/椭圆/环形（实现见 OglxSglContext.cpp，需完整 sglContext）----------

    void BuildArcSector(sglContext* ctx,
                        float centerX, float centerY, float radius,
                        float startAngleDeg, float endAngleDeg, bool clockwise,
                        std::uint8_t arcMode) noexcept;

    void BuildArcEllipse(sglContext* ctx,
                         float centerX, float centerY, float rx, float ry,
                         float startAngleDeg, float endAngleDeg, bool clockwise,
                         std::uint8_t ellipseMode) noexcept;

    void BuildCrown(sglContext* ctx,
                    float centerX, float centerY, float outerRadius, float innerRadius,
                    float startAngleDeg, float endAngleDeg, bool clockwise,
                    std::uint8_t crownMode) noexcept;

    // ---------- 路径子路径（sglPath*）----------
    void InitPathStorage();
    void ResetPathSubPaths() noexcept;

    bool BeginNewPathSubPath(const OglxVertex& startVertex) noexcept;
    bool AppendPathVertex(const OglxVertex& v) noexcept;

    std::size_t PathSubPathCount() const noexcept { return pathSubPathCount_; }
    std::vector<OglxVertex>& PathSubPath(std::size_t idx) noexcept { return pathSubPaths_[idx]; }
    const std::vector<OglxVertex>& PathSubPath(std::size_t idx) const noexcept { return pathSubPaths_[idx]; }

    // ---------- SVG 椭圆弧：中心参数（供 sglEllipticalArc / Bounds）----------
    static float AngleBetween(const glm::vec2& v1, const glm::vec2& v2) noexcept;

    static std::tuple<glm::vec2, float, float, float, float> ComputeEllipticalArcCenter(
        glm::vec2 p0,
        glm::vec2 p1,
        float rx,
        float ry,
        float phi_rad,
        bool largeArc,
        bool sweep) noexcept;

private:
    static constexpr int   kArcInterpSegments = 8;
    static constexpr float kPi                = 3.14159265359f;

    bool AppendArcSegmentVertices(float endX, float endY, std::size_t maxVertices) noexcept;

    std::vector<OglxVertex> tempVertices_;

    bool  arcPending_     = false;
    bool  arcClockwise_   = false;
    float arcAngleDeg_    = 0.0f;

    std::vector<std::vector<OglxVertex>> pathSubPaths_;
    std::size_t pathSubPathCount_ = 0U;
};
