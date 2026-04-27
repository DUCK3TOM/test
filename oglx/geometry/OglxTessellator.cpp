#include "oglx/geometry/OglxTessellator.hpp"
#include "oglx/core/OglxBudget.hpp"
#include <cassert>
#include <cmath>

namespace {
bool sTessInputWarn90Latch = false;
} // namespace

bool OglxTessellator::TriangulateSimplePolygon(const OglxVertex* inputVerts,
                                               uint32_t vertCount,
                                               uint32_t* outIndices,
                                               uint32_t outCapacity,
                                               uint32_t* outIndexCount) noexcept
{
    if (outIndexCount != nullptr) {
        *outIndexCount = 0U;
    }
    if (inputVerts == nullptr || outIndices == nullptr || outIndexCount == nullptr) {
        return false;
    }
    if (vertCount < 3U) {
        return false;
    }
    if (vertCount > OGLX_MAX_VERTICES) {
        return false;
    }
    assert(vertCount <= OGLX_MAX_VERTICES);
    if (vertCount * 10U < OGLX_MAX_VERTICES * 9U) {
        sTessInputWarn90Latch = false;
    } else if (vertCount * 10U >= OGLX_MAX_VERTICES * 9U) {
        if (!sTessInputWarn90Latch) {
            sTessInputWarn90Latch = true;
            OglxLogBudgetHighWater("tessellator_input_vertices", static_cast<std::size_t>(vertCount),
                                   static_cast<std::size_t>(OGLX_MAX_VERTICES));
        }
    }
    const uint32_t triCount = vertCount - 2U;
    const uint32_t needIndices = triCount * 3U;
    if (needIndices > outCapacity) {
        return false;
    }
    assert(needIndices <= outCapacity);

    // 确定性 gate：仅接受凸多边形，输出固定三角扇索引。
    int windingSign = 0;
    for (uint32_t i = 0U; i < vertCount; ++i) {
        const glm::vec2& a = inputVerts[i].pos;
        const glm::vec2& b = inputVerts[(i + 1U) % vertCount].pos;
        const glm::vec2& c = inputVerts[(i + 2U) % vertCount].pos;
        const float cross = (b.x - a.x) * (c.y - b.y) - (b.y - a.y) * (c.x - b.x);
        if (std::abs(cross) <= 1e-6f) {
            continue;
        }
        const int currentSign = (cross > 0.0f) ? 1 : -1;
        if (windingSign == 0) {
            windingSign = currentSign;
        } else if (windingSign != currentSign) {
            return false;
        }
    }

    uint32_t out = 0U;
    for (uint32_t i = 1U; i < vertCount - 1U; ++i) {
        assert(out + 3U <= outCapacity);
        assert(out + 3U <= needIndices);
        outIndices[out++] = 0U;
        outIndices[out++] = i;
        outIndices[out++] = i + 1U;
    }
    assert(out == needIndices);
    *outIndexCount = out;
    return true;
}

