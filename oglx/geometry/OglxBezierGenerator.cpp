#include "oglx/geometry/OglxBezierGenerator.hpp"
#include <cmath>
#include <algorithm>

static inline OglxVertex MakeVert(float x, float y) noexcept {
    OglxVertex v{};
    v.pos = { x, y };
    return v;
}

void OglxBezierGenerator::EvaluateCubic(
    float p0x, float p0y, float p1x, float p1y,
    float p2x, float p2y, float p3x, float p3y,
    float t, float* outX, float* outY) noexcept
{
    const float mt  = 1.0f - t;
    const float mt2 = mt  * mt;
    const float mt3 = mt2 * mt;
    const float t2  = t   * t;
    const float t3  = t2  * t;
    *outX = mt3 * p0x + 3.0f * mt2 * t * p1x + 3.0f * mt * t2 * p2x + t3 * p3x;
    *outY = mt3 * p0y + 3.0f * mt2 * t * p1y + 3.0f * mt * t2 * p2y + t3 * p3y;
}

void OglxBezierGenerator::EvaluateQuadratic(
    float p0x, float p0y, float p1x, float p1y,
    float p2x, float p2y,
    float t, float* outX, float* outY) noexcept
{
    const float mt = 1.0f - t;
    *outX = mt * mt * p0x + 2.0f * mt * t * p1x + t * t * p2x;
    *outY = mt * mt * p0y + 2.0f * mt * t * p1y + t * t * p2y;
}

QuadraticRoots OglxBezierGenerator::SolveQuadratic(float a, float b, float c) noexcept {
    QuadraticRoots result{};
    if (std::abs(a) < EPS) {
        if (std::abs(b) < EPS) { return result; }
        const float t = -c / b;
        if (t > EPS && t < 1.0f - EPS) { result.values[result.count++] = t; }
        return result;
    }
    const float disc = b * b - 4.0f * a * c;
    if (disc < 0.0f) { return result; }
    const float sqrtDisc = std::sqrt(disc);
    const float t1 = (-b + sqrtDisc) / (2.0f * a);
    const float t2 = (-b - sqrtDisc) / (2.0f * a);
    if (t1 > EPS && t1 < 1.0f - EPS) { result.values[result.count++] = t1; }
    if (t2 > EPS && t2 < 1.0f - EPS && std::abs(t1 - t2) > EPS) {
        result.values[result.count++] = t2;
    }
    return result;
}

uint32_t OglxBezierGenerator::GenerateCubic(
    float p0x, float p0y, float p1x, float p1y,
    float p2x, float p2y, float p3x, float p3y,
    uint32_t segments,
    OglxVertex* outVerts, uint32_t outCapacity) noexcept
{
    if (outVerts == nullptr || segments == 0U) { return 0U; }
    if (segments + 1U > outCapacity) { segments = outCapacity - 1U; }

    uint32_t count = 0U;
    for (uint32_t i = 1U; i <= segments; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(segments);
        float x = 0.0f, y = 0.0f;
        EvaluateCubic(p0x, p0y, p1x, p1y, p2x, p2y, p3x, p3y, t, &x, &y);
        outVerts[count++] = MakeVert(x, y);
    }
    return count;
}

uint32_t OglxBezierGenerator::GenerateQuadratic(
    float p0x, float p0y, float p1x, float p1y,
    float p2x, float p2y,
    uint32_t segments,
    OglxVertex* outVerts, uint32_t outCapacity) noexcept
{
    if (outVerts == nullptr || segments == 0U) { return 0U; }
    if (segments + 1U > outCapacity) { segments = outCapacity - 1U; }

    uint32_t count = 0U;
    for (uint32_t i = 1U; i <= segments; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(segments);
        float x = 0.0f, y = 0.0f;
        EvaluateQuadratic(p0x, p0y, p1x, p1y, p2x, p2y, t, &x, &y);
        outVerts[count++] = MakeVert(x, y);
    }
    return count;
}

uint32_t OglxBezierGenerator::GenerateSmoothCubic(
    float p0x, float p0y,
    float prevControl2X, float prevControl2Y,
    float p2x, float p2y,
    float p3x, float p3y,
    uint32_t segments,
    OglxVertex* outVerts, uint32_t outCapacity) noexcept
{
    const float p1x = 2.0f * p0x - prevControl2X;
    const float p1y = 2.0f * p0y - prevControl2Y;
    return GenerateCubic(p0x, p0y, p1x, p1y, p2x, p2y, p3x, p3y,
                          segments, outVerts, outCapacity);
}

uint32_t OglxBezierGenerator::GenerateSmoothQuadratic(
    float p0x, float p0y,
    float prevControlX, float prevControlY,
    bool prevWasBezier,
    float p2x, float p2y,
    uint32_t segments,
    OglxVertex* outVerts, uint32_t outCapacity) noexcept
{
    const float p1x = prevWasBezier ? (2.0f * p0x - prevControlX) : p0x;
    const float p1y = prevWasBezier ? (2.0f * p0y - prevControlY) : p0y;
    return GenerateQuadratic(p0x, p0y, p1x, p1y, p2x, p2y,
                              segments, outVerts, outCapacity);
}

void OglxBezierGenerator::CubicBounds(
    float p0x, float p0y, float p1x, float p1y,
    float p2x, float p2y, float p3x, float p3y,
    float* outMinX, float* outMinY,
    float* outMaxX, float* outMaxY) noexcept
{
    if (!outMinX || !outMinY || !outMaxX || !outMaxY) { return; }

    float minX = std::min(p0x, p3x);
    float minY = std::min(p0y, p3y);
    float maxX = std::max(p0x, p3x);
    float maxY = std::max(p0y, p3y);

    const float cx = 3.0f * (p1x - p0x);
    const float bx = 3.0f * (p2x - p1x) - cx;
    const float ax = p3x - p0x - cx - bx;
    const float cy = 3.0f * (p1y - p0y);
    const float by = 3.0f * (p2y - p1y) - cy;
    const float ay = p3y - p0y - cy - by;

    const QuadraticRoots rx = SolveQuadratic(3.0f * ax, 2.0f * bx, cx);
    const QuadraticRoots ry = SolveQuadratic(3.0f * ay, 2.0f * by, cy);

    for (uint32_t i = 0U; i < rx.count; ++i) {
        float ex = 0.0f, ey = 0.0f;
        EvaluateCubic(p0x, p0y, p1x, p1y, p2x, p2y, p3x, p3y, rx.values[i], &ex, &ey);
        minX = std::min(minX, ex); maxX = std::max(maxX, ex);
        minY = std::min(minY, ey); maxY = std::max(maxY, ey);
    }
    for (uint32_t i = 0U; i < ry.count; ++i) {
        float ex = 0.0f, ey = 0.0f;
        EvaluateCubic(p0x, p0y, p1x, p1y, p2x, p2y, p3x, p3y, ry.values[i], &ex, &ey);
        minX = std::min(minX, ex); maxX = std::max(maxX, ex);
        minY = std::min(minY, ey); maxY = std::max(maxY, ey);
    }

    *outMinX = minX; *outMinY = minY;
    *outMaxX = maxX; *outMaxY = maxY;
}

void OglxBezierGenerator::QuadraticBounds(
    float p0x, float p0y,
    float p1x, float p1y,
    float p2x, float p2y,
    float* outMinX, float* outMinY,
    float* outMaxX, float* outMaxY) noexcept
{
    if (!outMinX || !outMinY || !outMaxX || !outMaxY) { return; }

    float minX = std::min(p0x, p2x);
    float minY = std::min(p0y, p2y);
    float maxX = std::max(p0x, p2x);
    float maxY = std::max(p0y, p2y);

    const float ax = p0x - 2.0f * p1x + p2x;
    const float bx = p1x - p0x;
    const float ay = p0y - 2.0f * p1y + p2y;
    const float by = p1y - p0y;

    if (std::abs(ax) > EPS) {
        const float t = -bx / ax;
        if (t > EPS && t < 1.0f - EPS) {
            float ex = 0.0f, ey = 0.0f;
            EvaluateQuadratic(p0x, p0y, p1x, p1y, p2x, p2y, t, &ex, &ey);
            minX = std::min(minX, ex); maxX = std::max(maxX, ex);
        }
    }
    if (std::abs(ay) > EPS) {
        const float t = -by / ay;
        if (t > EPS && t < 1.0f - EPS) {
            float ex = 0.0f, ey = 0.0f;
            EvaluateQuadratic(p0x, p0y, p1x, p1y, p2x, p2y, t, &ex, &ey);
            minY = std::min(minY, ey); maxY = std::max(maxY, ey);
        }
    }

    *outMinX = minX; *outMinY = minY;
    *outMaxX = maxX; *outMaxY = maxY;
}
