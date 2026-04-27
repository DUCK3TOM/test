#pragma once

#include "oglx/api/sgl_types.hpp"
#include <array>

// ============================================================
// OglxBezierGenerator
//
// 职责：将二次/三次/平滑贝塞尔曲线离散化为 OglxVertex 序列。
// 对应 main.cpp 中的 evaluateCubicBezier、evaluateQuadraticBezier 和
//   sglCubicBezier/sglQuadraticBezier/sglSmoothCubicBezier 等 Impl 函数的几何部分。
//
// DO-178C：无动态分配，输出到调用方提供的固定缓冲区。
// ============================================================

// 二次方程解结果（至多 2 个实根）
struct QuadraticRoots final {
    float    values[2] = {};
    uint32_t count     = 0U;
};

class OglxBezierGenerator final {
public:
    // ------ 离散化接口 ------

    // 三次贝塞尔（4 控制点）
    static uint32_t GenerateCubic(
        float p0x, float p0y,
        float p1x, float p1y,
        float p2x, float p2y,
        float p3x, float p3y,
        uint32_t segments,
        OglxVertex* outVerts, uint32_t outCapacity) noexcept;

    // 二次贝塞尔（3 控制点）
    static uint32_t GenerateQuadratic(
        float p0x, float p0y,
        float p1x, float p1y,
        float p2x, float p2y,
        uint32_t segments,
        OglxVertex* outVerts, uint32_t outCapacity) noexcept;

    // 平滑三次贝塞尔（反射上一控制点）
    // prevControlX/Y 为上一段贝塞尔最后一个控制点，用于计算对称点
    static uint32_t GenerateSmoothCubic(
        float p0x, float p0y,
        float prevControl2X, float prevControl2Y,
        float p2x, float p2y,
        float p3x, float p3y,
        uint32_t segments,
        OglxVertex* outVerts, uint32_t outCapacity) noexcept;

    // 平滑二次贝塞尔（反射上一控制点）
    static uint32_t GenerateSmoothQuadratic(
        float p0x, float p0y,
        float prevControlX, float prevControlY,
        bool prevWasBezier,
        float p2x, float p2y,
        uint32_t segments,
        OglxVertex* outVerts, uint32_t outCapacity) noexcept;

    // ------ 包围盒计算 ------

    // 三次贝塞尔包围盒
    static void CubicBounds(
        float p0x, float p0y,
        float p1x, float p1y,
        float p2x, float p2y,
        float p3x, float p3y,
        float* outMinX, float* outMinY,
        float* outMaxX, float* outMaxY) noexcept;

    // 二次贝塞尔包围盒
    static void QuadraticBounds(
        float p0x, float p0y,
        float p1x, float p1y,
        float p2x, float p2y,
        float* outMinX, float* outMinY,
        float* outMaxX, float* outMaxY) noexcept;

    // ------ 工具函数 ------

    // 求解 a*t^2 + b*t + c = 0 在 [0,1] 内的实根
    static QuadraticRoots SolveQuadratic(float a, float b, float c) noexcept;

    // 三次贝塞尔点求值
    static void EvaluateCubic(
        float p0x, float p0y,
        float p1x, float p1y,
        float p2x, float p2y,
        float p3x, float p3y,
        float t,
        float* outX, float* outY) noexcept;

    // 二次贝塞尔点求值
    static void EvaluateQuadratic(
        float p0x, float p0y,
        float p1x, float p1y,
        float p2x, float p2y,
        float t,
        float* outX, float* outY) noexcept;

private:
    static constexpr float EPS = 1.0e-10f;
};
