#pragma once

#include "oglx/api/sgl_types.hpp"
#include <cstdint>

class OglxTessellator final {
public:
    // 输入简单多边形顶点，输出三角索引（确定性凸多边形三角扇）。
    // 返回 false 表示输入非法或容量不足。
    bool TriangulateSimplePolygon(const OglxVertex* inputVerts,
                                  uint32_t vertCount,
                                  uint32_t* outIndices,
                                  uint32_t outCapacity,
                                  uint32_t* outIndexCount) noexcept;
};

