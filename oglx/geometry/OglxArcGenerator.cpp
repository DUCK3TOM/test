#include "oglx/geometry/OglxArcGenerator.hpp"
#include <cmath>
#include <algorithm>

static constexpr float ARCGEN_PI  = 3.14159265358979323846f;
static constexpr float ARCGEN_2PI = 2.0f * ARCGEN_PI;
static constexpr float ARCGEN_EPS = 1.0e-10f;

static inline OglxVertex MakeVert(float x, float y, float s = 0.0f, float t = 0.0f) noexcept {
    OglxVertex v{};
    v.pos      = { x, y };
    v.texCoord = { s, t };
    return v;
}

uint32_t OglxArcGenerator::GenerateArcVertices(
    float centerX, float centerY, float radius,
    float startAngleDeg, float endAngleDeg,
    uint32_t segments,
    OglxVertex* outVerts, uint32_t outCapacity) noexcept
{
    if (outVerts == nullptr || segments == 0U || outCapacity == 0U) { return 0U; }
    if (segments + 1U > outCapacity) { segments = outCapacity - 1U; }

    const float startRad = Deg2Rad(startAngleDeg);
    const float endRad   = Deg2Rad(endAngleDeg);
    const float sweep    = endRad - startRad;

    uint32_t count = 0U;
    for (uint32_t i = 0U; i <= segments; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(segments);
        const float a = startRad + t * sweep;
        outVerts[count++] = MakeVert(centerX + radius * std::cos(a),
                                      centerY + radius * std::sin(a));
    }
    return count;
}

uint32_t OglxArcGenerator::GenerateSectorVertices(
    float centerX, float centerY, float radius,
    float startAngleDeg, float endAngleDeg,
    uint32_t segments,
    OglxVertex* outVerts, uint32_t outCapacity) noexcept
{
    if (outVerts == nullptr || segments == 0U || outCapacity < 3U) { return 0U; }
    if (segments + 2U > outCapacity) { segments = outCapacity - 2U; }

    const float startRad = Deg2Rad(startAngleDeg);
    const float endRad   = Deg2Rad(endAngleDeg);
    const float sweep    = endRad - startRad;

    outVerts[0] = MakeVert(centerX, centerY, 0.5f, 0.5f);

    uint32_t count = 1U;
    for (uint32_t i = 0U; i <= segments; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(segments);
        const float a = startRad + t * sweep;
        outVerts[count++] = MakeVert(
            centerX + radius * std::cos(a),
            centerY + radius * std::sin(a),
            0.5f + 0.5f * std::cos(a),
            0.5f + 0.5f * std::sin(a));
    }
    return count;
}

uint32_t OglxArcGenerator::GenerateEllipseOutline(
    float centerX, float centerY, float rx, float ry,
    uint32_t segments,
    OglxVertex* outVerts, uint32_t outCapacity) noexcept
{
    if (outVerts == nullptr || segments < 3U || outCapacity == 0U) { return 0U; }
    if (segments > outCapacity) { segments = outCapacity; }

    for (uint32_t i = 0U; i < segments; ++i) {
        const float a = ARCGEN_2PI * static_cast<float>(i) / static_cast<float>(segments);
        outVerts[i] = MakeVert(centerX + rx * std::cos(a), centerY + ry * std::sin(a));
    }
    return segments;
}

uint32_t OglxArcGenerator::GenerateEllipseFilled(
    float centerX, float centerY, float rx, float ry,
    uint32_t segments,
    OglxVertex* outVerts, uint32_t outCapacity) noexcept
{
    if (outVerts == nullptr || segments < 3U || outCapacity < segments + 1U) { return 0U; }

    outVerts[0] = MakeVert(centerX, centerY, 0.5f, 0.5f);

    for (uint32_t i = 0U; i < segments; ++i) {
        const float a = ARCGEN_2PI * static_cast<float>(i) / static_cast<float>(segments);
        outVerts[i + 1U] = MakeVert(
            centerX + rx * std::cos(a),
            centerY + ry * std::sin(a),
            0.5f + 0.5f * std::cos(a),
            0.5f + 0.5f * std::sin(a));
    }
    return segments + 1U;
}

uint32_t OglxArcGenerator::GenerateCrownVertices(
    float centerX, float centerY,
    float innerRadius, float outerRadius,
    float startAngleDeg, float endAngleDeg,
    uint32_t segments,
    OglxVertex* outVerts, uint32_t outCapacity) noexcept
{
    if (outVerts == nullptr || segments == 0U) { return 0U; }
    const uint32_t vertCount = (segments + 1U) * 2U;
    if (vertCount > outCapacity) { return 0U; }

    const float startRad = Deg2Rad(startAngleDeg);
    const float endRad   = Deg2Rad(endAngleDeg);
    const float sweep    = endRad - startRad;

    uint32_t count = 0U;
    for (uint32_t i = 0U; i <= segments; ++i) {
        const float t  = static_cast<float>(i) / static_cast<float>(segments);
        const float a  = startRad + t * sweep;
        const float ca = std::cos(a);
        const float sa = std::sin(a);
        const float ratio = (outerRadius > ARCGEN_EPS) ? (innerRadius / outerRadius) : 0.0f;

        // 外环
        outVerts[count++] = MakeVert(
            centerX + outerRadius * ca,
            centerY + outerRadius * sa,
            0.5f + 0.5f * ca,
            0.5f + 0.5f * sa);

        // 内环
        outVerts[count++] = MakeVert(
            centerX + innerRadius * ca,
            centerY + innerRadius * sa,
            0.5f + ratio * 0.5f * ca,
            0.5f + ratio * 0.5f * sa);
    }
    return count;
}

ArcCenterParams OglxArcGenerator::ComputeArcCenter(
    float p0x, float p0y, float p1x, float p1y,
    float rx, float ry, float phiRad,
    bool largeArcFlag, bool sweepFlag) noexcept
{
    ArcCenterParams result{};
    if (rx < ARCGEN_EPS || ry < ARCGEN_EPS) {
        result.cx = p1x;
        result.cy = p1y;
        return result;
    }

    const float cosPhi = std::cos(phiRad);
    const float sinPhi = std::sin(phiRad);

    const float dx2 = (p0x - p1x) * 0.5f;
    const float dy2 = (p0y - p1y) * 0.5f;
    const float x1p =  cosPhi * dx2 + sinPhi * dy2;
    const float y1p = -sinPhi * dx2 + cosPhi * dy2;

    float rx2 = rx * rx;
    float ry2 = ry * ry;
    float x1p2 = x1p * x1p;
    float y1p2 = y1p * y1p;
    float lambda = x1p2 / rx2 + y1p2 / ry2;
    if (lambda > 1.0f) {
        const float sqrtL = std::sqrt(lambda);
        rx  *= sqrtL; ry  *= sqrtL;
        rx2  = rx * rx; ry2 = ry * ry;
    }

    const float num = std::max(0.0f, rx2 * ry2 - rx2 * y1p2 - ry2 * x1p2);
    const float den = rx2 * y1p2 + ry2 * x1p2;
    const float sq  = (den > ARCGEN_EPS) ? std::sqrt(num / den) : 0.0f;
    const float sign = (largeArcFlag == sweepFlag) ? -1.0f : 1.0f;

    const float cxp =  sign * sq * rx * y1p / ry;
    const float cyp = -sign * sq * ry * x1p / rx;

    result.cx = cosPhi * cxp - sinPhi * cyp + (p0x + p1x) * 0.5f;
    result.cy = sinPhi * cxp + cosPhi * cyp + (p0y + p1y) * 0.5f;
    result.finalRx = rx;
    result.finalRy = ry;

    auto angle = [](float ux, float uy, float vx, float vy) noexcept -> float {
        const float dot = ux * vx + uy * vy;
        const float len = std::sqrt((ux * ux + uy * uy) * (vx * vx + vy * vy));
        if (len < ARCGEN_EPS) { return 0.0f; }
        float c = dot / len;
        c = std::max(-1.0f, std::min(1.0f, c));
        float a = std::acos(c);
        if (ux * vy - uy * vx < 0.0f) { a = -a; }
        return a;
    };

    result.startAngle = angle(1.0f, 0.0f,
                               (x1p - cxp) / rx,
                               (y1p - cyp) / ry);

    result.sweepAngle = angle((x1p - cxp) / rx,  (y1p - cyp) / ry,
                               (-x1p - cxp) / rx, (-y1p - cyp) / ry);

    if (!sweepFlag && result.sweepAngle > 0.0f)  { result.sweepAngle -= ARCGEN_2PI; }
    else if (sweepFlag && result.sweepAngle < 0.0f) { result.sweepAngle += ARCGEN_2PI; }

    return result;
}

uint32_t OglxArcGenerator::GenerateEllipticalArcVertices(
    const ArcCenterParams& params, float phiRad,
    uint32_t segments,
    OglxVertex* outVerts, uint32_t outCapacity) noexcept
{
    if (outVerts == nullptr || segments == 0U) { return 0U; }
    if (segments + 1U > outCapacity) { segments = outCapacity - 1U; }

    const float cosPhi = std::cos(phiRad);
    const float sinPhi = std::sin(phiRad);
    uint32_t count = 0U;

    for (uint32_t i = 1U; i <= segments; ++i) {
        const float t  = static_cast<float>(i) / static_cast<float>(segments);
        const float a  = params.startAngle + t * params.sweepAngle;
        const float ca = std::cos(a);
        const float sa = std::sin(a);

        outVerts[count++] = MakeVert(
            params.cx + (params.finalRx * ca * cosPhi - params.finalRy * sa * sinPhi),
            params.cy + (params.finalRx * ca * sinPhi + params.finalRy * sa * cosPhi));
    }
    return count;
}

void OglxArcGenerator::ComputeArcTessellation(float startDeg, float endDeg, bool clockwise,
                                              OglxArcTessellation& out) noexcept {
    float sweep_deg = endDeg - startDeg;
    if (std::abs(sweep_deg) < SGL_EPSILON_THRESHOLD) {
        sweep_deg = 0.0f;
    } else if (clockwise) {
        if (sweep_deg > 0.0f) sweep_deg -= 360.0f;
    } else {
        if (sweep_deg < 0.0f) sweep_deg += 360.0f;
    }
    constexpr float kSegmentsPerCircle = 64.0f;
    const int num_segments = static_cast<int>(
        std::max(1.0f, std::ceil(std::abs(sweep_deg) / (360.0f / kSegmentsPerCircle))));
    out.startAngleDeg = startDeg;
    out.sweepAngleDeg = sweep_deg;
    out.segments = static_cast<std::uint32_t>(num_segments);
}

void OglxArcGenerator::EmitArcSectorFilled(float centerX, float centerY, float radius,
                                           const OglxArcTessellation& tess,
                                           void* user, OglxArcVertexEmitter emit) noexcept {
    if (emit == nullptr) {
        return;
    }
    emit(user, centerX, centerY);
    const float start_rad = Deg2Rad(tess.startAngleDeg);
    const float sweep_rad = Deg2Rad(tess.sweepAngleDeg);
    const float increment = sweep_rad / static_cast<float>(tess.segments);
    for (std::uint32_t i = 0U; i <= tess.segments; ++i) {
        const float a = start_rad + static_cast<float>(i) * increment;
        emit(user, centerX + radius * std::cos(a), centerY + radius * std::sin(a));
    }
}

void OglxArcGenerator::EmitArcLineStrip(float centerX, float centerY, float radius,
                                        const OglxArcTessellation& tess,
                                        void* user, OglxArcVertexEmitter emit) noexcept {
    if (emit == nullptr) {
        return;
    }
    const float start_rad = Deg2Rad(tess.startAngleDeg);
    const float sweep_rad = Deg2Rad(tess.sweepAngleDeg);
    const float increment = sweep_rad / static_cast<float>(tess.segments);
    for (std::uint32_t i = 0U; i <= tess.segments; ++i) {
        const float a = start_rad + static_cast<float>(i) * increment;
        emit(user, centerX + radius * std::cos(a), centerY + radius * std::sin(a));
    }
}

void OglxArcGenerator::EmitArcSectorOutline(float centerX, float centerY, float radius,
                                            const OglxArcTessellation& tess,
                                            void* user, OglxArcVertexEmitter emit) noexcept {
    EmitArcSectorFilled(centerX, centerY, radius, tess, user, emit);
}

void OglxArcGenerator::EmitEllipseWithCenter(float centerX, float centerY, float rx, float ry,
                                             const OglxArcTessellation& tess,
                                             void* user, OglxArcVertexEmitter emit) noexcept {
    if (emit == nullptr) {
        return;
    }
    emit(user, centerX, centerY);
    const float start_rad = Deg2Rad(tess.startAngleDeg);
    const float sweep_rad = Deg2Rad(tess.sweepAngleDeg);
    const float increment = sweep_rad / static_cast<float>(tess.segments);
    for (std::uint32_t i = 0U; i <= tess.segments; ++i) {
        const float a = start_rad + static_cast<float>(i) * increment;
        emit(user, centerX + rx * std::cos(a), centerY + ry * std::sin(a));
    }
}

void OglxArcGenerator::EmitCrownFilled(float centerX, float centerY,
                                       float innerRadius, float outerRadius,
                                       const OglxArcTessellation& tess,
                                       void* user, OglxArcVertexEmitter emit) noexcept {
    if (emit == nullptr) {
        return;
    }
    const float start_rad = Deg2Rad(tess.startAngleDeg);
    const float sweep_rad = Deg2Rad(tess.sweepAngleDeg);
    const float increment = sweep_rad / static_cast<float>(tess.segments);
    for (std::uint32_t i = 0U; i <= tess.segments; ++i) {
        const float a = start_rad + static_cast<float>(i) * increment;
        const float cos_a = std::cos(a);
        const float sin_a = std::sin(a);
        emit(user, centerX + innerRadius * cos_a, centerY + innerRadius * sin_a);
        emit(user, centerX + outerRadius * cos_a, centerY + outerRadius * sin_a);
    }
}

void OglxArcGenerator::EmitCrownOutline(float centerX, float centerY,
                                        float innerRadius, float outerRadius,
                                        const OglxArcTessellation& tess,
                                        void* user, OglxArcVertexEmitter emit) noexcept {
    if (emit == nullptr) {
        return;
    }
    const float start_rad = Deg2Rad(tess.startAngleDeg);
    const float sweep_rad = Deg2Rad(tess.sweepAngleDeg);
    const float increment = sweep_rad / static_cast<float>(tess.segments);
    const int n = static_cast<int>(tess.segments);
    for (int i = 0; i <= n; ++i) {
        const float a = start_rad + static_cast<float>(i) * increment;
        emit(user, centerX + outerRadius * std::cos(a), centerY + outerRadius * std::sin(a));
    }
    for (int i = n; i >= 0; --i) {
        const float a = start_rad + static_cast<float>(i) * increment;
        emit(user, centerX + innerRadius * std::cos(a), centerY + innerRadius * std::sin(a));
    }
}
