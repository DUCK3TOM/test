#pragma once

#include "oglx/api/sgl_types.hpp"
#include <array>
#include <cstdint>

// ============================================================
// OglxArcGenerator
//
// 职责：生成弧段、扇形、环形、椭圆等几何的离散化顶点。
// 对应 main.cpp 中的 sgluArcSegment/sgluArcSector2f/sgluCrown2f 等的几何部分。
//
// DO-178C：固定大小输出缓冲，无动态分配，返回实际生成顶点数。
// ============================================================

// 弧段/扇形离散化默认段数
constexpr uint32_t OGLX_DEFAULT_ARC_SEGMENTS = 64U;

// 弧段计算中心参数输出（用于椭圆弧 SVG 语义）
struct ArcCenterParams final {
    float cx          = 0.0f;
    float cy          = 0.0f;
    float startAngle  = 0.0f;
    float sweepAngle  = 0.0f;
    float finalRx     = 1.0f;
    float finalRy     = 1.0f;
};

/// 圆弧/扇形/环形的扫描角与分段（与 sgluArcSector2f 等一致：顺逆时针长弧、64 段/整圆）
struct OglxArcTessellation final {
    float startAngleDeg = 0.0f;
    float sweepAngleDeg = 0.0f;
    std::uint32_t segments = 1U;
};

using OglxArcVertexEmitter = void (*)(void* user, float x, float y);

class OglxArcGenerator final {
public:
    /// 由起止角与顺逆时针计算 sweep 与分段数（度）
    static void ComputeArcTessellation(float startAngleDeg, float endAngleDeg, bool clockwise,
                                       OglxArcTessellation& out) noexcept;

    /// 扇形填充：圆心 + 弧（经 emit 输出）
    static void EmitArcSectorFilled(float centerX, float centerY, float radius,
                                    const OglxArcTessellation& tess,
                                    void* user, OglxArcVertexEmitter emit) noexcept;

    /// 仅圆弧：LINE_STRIP
    static void EmitArcLineStrip(float centerX, float centerY, float radius,
                                 const OglxArcTessellation& tess,
                                 void* user, OglxArcVertexEmitter emit) noexcept;

    /// 扇形轮廓：LINE_LOOP（圆心 + 弧）
    static void EmitArcSectorOutline(float centerX, float centerY, float radius,
                                     const OglxArcTessellation& tess,
                                     void* user, OglxArcVertexEmitter emit) noexcept;

    /// 椭圆扇：圆心 + 椭圆弧（POLYGON / LINE_LOOP 共用顶点序）
    static void EmitEllipseWithCenter(float centerX, float centerY, float rx, float ry,
                                      const OglxArcTessellation& tess,
                                      void* user, OglxArcVertexEmitter emit) noexcept;

    /// 环形填充：TRIANGLE_STRIP（内、外交替）
    static void EmitCrownFilled(float centerX, float centerY,
                                float innerRadius, float outerRadius,
                                const OglxArcTessellation& tess,
                                void* user, OglxArcVertexEmitter emit) noexcept;

    /// 环形轮廓：外弧正向 + 内弧反向，LINE_LOOP
    static void EmitCrownOutline(float centerX, float centerY,
                                 float innerRadius, float outerRadius,
                                 const OglxArcTessellation& tess,
                                 void* user, OglxArcVertexEmitter emit) noexcept;

    // ------ 圆弧 / 扇形 ------

    // 生成圆弧顶点（输出到 outVerts，返回实际顶点数）
    // centerX/Y: 圆心；radius：半径；startAngle/endAngle：角度（度）
    // segments：细分段数
    static uint32_t GenerateArcVertices(float centerX, float centerY,
                                         float radius,
                                         float startAngleDeg, float endAngleDeg,
                                         uint32_t segments,
                                         OglxVertex* outVerts, uint32_t outCapacity) noexcept;

    // 生成扇形（含圆心点），填充模式 -> 三角扇顶点
    static uint32_t GenerateSectorVertices(float centerX, float centerY,
                                            float radius,
                                            float startAngleDeg, float endAngleDeg,
                                            uint32_t segments,
                                            OglxVertex* outVerts, uint32_t outCapacity) noexcept;

    // ------ 椭圆 ------

    // 生成椭圆轮廓顶点
    static uint32_t GenerateEllipseOutline(float centerX, float centerY,
                                            float rx, float ry,
                                            uint32_t segments,
                                            OglxVertex* outVerts, uint32_t outCapacity) noexcept;

    // 生成椭圆填充（三角扇）
    static uint32_t GenerateEllipseFilled(float centerX, float centerY,
                                           float rx, float ry,
                                           uint32_t segments,
                                           OglxVertex* outVerts, uint32_t outCapacity) noexcept;

    // ------ 环形 ------

    // 生成环形（两个同心圆之间的区域）填充顶点（TriangleStrip）
    static uint32_t GenerateCrownVertices(float centerX, float centerY,
                                           float innerRadius, float outerRadius,
                                           float startAngleDeg, float endAngleDeg,
                                           uint32_t segments,
                                           OglxVertex* outVerts, uint32_t outCapacity) noexcept;

    // ------ SVG 椭圆弧（从端点参数化到中心参数化）------

    // 对应 sglEllipticalArc：将端点参数化转换为中心参数化
    static ArcCenterParams ComputeArcCenter(float p0x, float p0y,
                                             float p1x, float p1y,
                                             float rx,   float ry,
                                             float phiRad,
                                             bool largeArcFlag,
                                             bool sweepFlag) noexcept;

    // 按 ArcCenterParams 生成椭圆弧顶点
    static uint32_t GenerateEllipticalArcVertices(const ArcCenterParams& params,
                                                   float phiRad,
                                                   uint32_t segments,
                                                   OglxVertex* outVerts,
                                                   uint32_t outCapacity) noexcept;

private:
    static constexpr float PI = 3.14159265358979323846f;

    // 度 -> 弧度
    static float Deg2Rad(float deg) noexcept { return deg * (PI / 180.0f); }
};
