#include "oglx/geometry/OglxFrameBuilder.hpp"
#include "oglx/core/OglxBudget.hpp"
#include <array>
#include <cassert>
#include <cmath>
#include <cstring>

namespace {
bool sFrameBuilderTempVertsWarn90 = false;
bool sFrameBuilderTriWarn90       = false;
} // namespace

namespace {
constexpr uint32_t OGLX_MAX_EARCUT_POLY_VERTICES = 4096U;

bool OglxIsConvexTempPolygon(const std::array<OglxVertex, OGLX_MAX_TEMP_VERTICES>& verts,
                             uint32_t count) noexcept {
    if (count < 3U) { return false; }
    int windingSign = 0;
    for (uint32_t i = 0U; i < count; ++i) {
        const glm::vec2& a = verts[i].pos;
        const glm::vec2& b = verts[(i + 1U) % count].pos;
        const glm::vec2& c = verts[(i + 2U) % count].pos;
        const float cross = (b.x - a.x) * (c.y - b.y) - (b.y - a.y) * (c.x - b.x);
        if (std::abs(cross) <= 1e-6f) { continue; }
        const int currentSign = (cross > 0.0f) ? 1 : -1;
        if (windingSign == 0) {
            windingSign = currentSign;
        } else if (windingSign != currentSign) {
            return false;
        }
    }
    return true;
}
} // namespace

void OglxFrameBuilder::ResetFrame() noexcept {
    sFrameBuilderTempVertsWarn90 = false;
    sFrameBuilderTriWarn90       = false;
    vertexCount_       = 0U;
    indexCount_        = 0U;
    renderObjectCount_ = 0U;
    objectDataCount_   = 0U;
    tempVertexCount_   = 0U;
    rawVertexCount_    = 0U;
    lineTaskCount_     = 0U;
    building_          = false;
}

void OglxFrameBuilder::BeginPrimitive(GraphicType type) noexcept {
    building_        = true;
    currentType_     = type;
    tempVertexCount_ = 0U;
}

bool OglxFrameBuilder::AddVertex(float x, float y, float s, float t) noexcept {
    if (!building_) {
        return false;
    }
    OglxBudgetMaybeWarn90(static_cast<std::size_t>(tempVertexCount_), static_cast<std::size_t>(OGLX_MAX_TEMP_VERTICES),
                          sFrameBuilderTempVertsWarn90, "frame_builder_temp_vertices");
    if (tempVertexCount_ >= OGLX_MAX_TEMP_VERTICES) {
        return false;
    }
    OglxVertex& v   = tempVertices_[tempVertexCount_++];
    v.pos           = { x, y };
    v.texCoord      = { s, t };
    v.objectID      = 0U;
    v.segmentLength = 0.0f;
    return true;
}

bool OglxFrameBuilder::CommitPrimitive(const ObjectData& objData,
                                        MaterialType material,
                                        BlendMode blendMode,
                                        bool isLineType) noexcept {
    if (!building_ || tempVertexCount_ == 0U) {
        building_ = false;
        return false;
    }
    building_ = false;

    if (objectDataCount_ >= OGLX_MAX_OBJECTS_PER_FRAME) { return false; }
    const uint32_t objIdx = objectDataCount_;
    objectDataArray_[objectDataCount_++] = objData;

    for (uint32_t i = 0U; i < tempVertexCount_; ++i) {
        tempVertices_[i].objectID = objIdx;
    }

    const uint32_t baseVertex = vertexCount_;
    const uint32_t vertCount  = tempVertexCount_;

    switch (currentType_) {
    case GraphicType::SGL_LINES:
        if (isLineType) { return AppendLines(objIdx, baseVertex, vertCount); }
        break;
    case GraphicType::SGL_LINE_STRIP:
        if (isLineType) { return AppendLineStrip(objIdx, baseVertex, vertCount, false); }
        break;
    case GraphicType::SGL_LINE_LOOP:
        if (isLineType) { return AppendLineStrip(objIdx, baseVertex, vertCount, true); }
        break;
    case GraphicType::SGL_POLYGON:
        return TriangulatePolygon(baseVertex, vertCount, objData, material, blendMode);
    case GraphicType::SGL_TRIANGLE_STRIP:
        return AppendTriangleStrip(baseVertex, vertCount, objData, material, blendMode);
    default:
        break;
    }
    return false;
}

bool OglxFrameBuilder::AppendTriangleList(const OglxVertex* verts, uint32_t vertCount,
                                           const uint32_t*   indices, uint32_t indexCount,
                                           const ObjectData& objData,
                                           MaterialType material,
                                           BlendMode blendMode) noexcept {
    if (verts == nullptr || indices == nullptr) { return false; }
    if (vertexCount_   + vertCount  > OGLX_MAX_VERTICES)          { return false; }
    if (indexCount_    + indexCount > OGLX_MAX_INDICES)            { return false; }
    if (renderObjectCount_ >= OGLX_MAX_OBJECTS_PER_FRAME)          { return false; }
    if (objectDataCount_   >= OGLX_MAX_OBJECTS_PER_FRAME)          { return false; }

    const uint32_t objIdx   = objectDataCount_;
    const uint32_t baseVert = vertexCount_;
    objectDataArray_[objectDataCount_++] = objData;

    for (uint32_t i = 0U; i < vertCount; ++i) {
        OglxVertex v  = verts[i];
        v.objectID    = objIdx;
        vertices_[vertexCount_++] = v;
    }
    for (uint32_t i = 0U; i < indexCount; ++i) {
        indices_[indexCount_++] = baseVert + indices[i];
    }

    RenderObject& ro   = renderObjects_[renderObjectCount_++];
    ro.material        = material;
    ro.blendMode       = blendMode;
    ro.indexCount      = indexCount;
    ro.firstIndex      = indexCount_ - indexCount;
    ro.vertexOffset    = static_cast<int32_t>(baseVert);
    ro.objectDataIndex = objIdx;
    return true;
}

bool OglxFrameBuilder::AppendRawLineVertices(const OglxVertex* verts,
                                              uint32_t count,
                                              uint32_t* outRawOffset) noexcept {
    if (verts == nullptr || outRawOffset == nullptr) { return false; }
    if (rawVertexCount_ + count > OGLX_MAX_RAW_VERTICES) { return false; }
    *outRawOffset = rawVertexCount_;
    for (uint32_t i = 0U; i < count; ++i) {
        rawVertices_[rawVertexCount_++] = verts[i];
    }
    return true;
}

bool OglxFrameBuilder::AddLineComputeTask(const LineComputeTask& task) noexcept {
    if (lineTaskCount_ >= OGLX_MAX_LINE_TASKS) { return false; }
    lineTasks_[lineTaskCount_++] = task;
    return true;
}

// ============================================================
// 私有：Polygon 三角化（确定性模式：仅允许凸多边形三角扇）
// ============================================================
bool OglxFrameBuilder::TriangulatePolygon(uint32_t baseVertex, uint32_t vertCount,
                                           const ObjectData& /*objData*/,
                                           MaterialType material,
                                           BlendMode blendMode) noexcept {
    if (vertCount < 3U) { return false; }
    if (vertCount > OGLX_MAX_EARCUT_POLY_VERTICES) { return false; }
    if (vertexCount_ + vertCount > OGLX_MAX_VERTICES)        { return false; }
    if (renderObjectCount_ >= OGLX_MAX_OBJECTS_PER_FRAME)     { return false; }

    const uint32_t objIdx = objectDataCount_ - 1U;

    OglxBudgetMaybeWarn90(static_cast<std::size_t>(vertCount), static_cast<std::size_t>(OGLX_MAX_EARCUT_POLY_VERTICES),
                          sFrameBuilderTriWarn90, "frame_builder_polygon_triangulation_verts");

    if (!OglxIsConvexTempPolygon(tempVertices_, vertCount)) {
        return false;
    }
    const uint32_t triCount = vertCount - 2U;
    const uint32_t triIndexCount = triCount * 3U;
    if (indexCount_ + triIndexCount > OGLX_MAX_INDICES) {
        return false;
    }
    assert(vertexCount_ + vertCount <= OGLX_MAX_VERTICES);
    assert(indexCount_ + triIndexCount <= OGLX_MAX_INDICES);

    for (uint32_t i = 0U; i < vertCount; ++i) {
        assert(vertexCount_ < OGLX_MAX_VERTICES);
        assert(i < vertCount && i < OGLX_MAX_TEMP_VERTICES);
        OglxVertex v  = tempVertices_[i];
        v.objectID    = objIdx;
        vertices_[vertexCount_++] = v;
    }
    for (uint32_t i = 1U; i < vertCount - 1U; ++i) {
        assert(indexCount_ + 3U <= OGLX_MAX_INDICES);
        indices_[indexCount_++] = baseVertex + 0U;
        indices_[indexCount_++] = baseVertex + i;
        indices_[indexCount_++] = baseVertex + i + 1U;
    }

    RenderObject& ro   = renderObjects_[renderObjectCount_++];
    ro.material        = material;
    ro.blendMode       = blendMode;
    ro.indexCount      = triIndexCount;
    ro.firstIndex      = indexCount_ - triIndexCount;
    ro.vertexOffset    = static_cast<int32_t>(baseVertex);
    ro.objectDataIndex = objIdx;
    return true;
}

bool OglxFrameBuilder::AppendLineStrip(uint32_t objectIdx, uint32_t /*baseVertex*/,
                                        uint32_t vertCount, bool isLoop) noexcept {
    if (vertCount < 2U) { return false; }
    if (rawVertexCount_ + vertCount > OGLX_MAX_RAW_VERTICES) { return false; }

    const uint32_t rawOffset = rawVertexCount_;
    for (uint32_t i = 0U; i < vertCount; ++i) {
        rawVertices_[rawVertexCount_++] = tempVertices_[i];
    }

    LineComputeTask task{};
    task.rawVertexOffset    = rawOffset;
    task.vertexCount        = vertCount;
    task.outputVertexOffset = vertexCount_;
    task.outputIndexOffset  = indexCount_;
    task.objectID           = objectIdx;
    task.isLoop             = isLoop ? 1U : 0U;
    task.isLines            = 0U;
    return AddLineComputeTask(task);
}

bool OglxFrameBuilder::AppendLines(uint32_t objectIdx, uint32_t /*baseVertex*/,
                                    uint32_t vertCount) noexcept {
    if (vertCount < 2U || (vertCount & 1U) != 0U) { return false; }
    if (rawVertexCount_ + vertCount > OGLX_MAX_RAW_VERTICES) { return false; }

    const uint32_t rawOffset = rawVertexCount_;
    for (uint32_t i = 0U; i < vertCount; ++i) {
        rawVertices_[rawVertexCount_++] = tempVertices_[i];
    }

    LineComputeTask task{};
    task.rawVertexOffset    = rawOffset;
    task.vertexCount        = vertCount;
    task.outputVertexOffset = vertexCount_;
    task.outputIndexOffset  = indexCount_;
    task.objectID           = objectIdx;
    task.isLoop             = 0U;
    task.isLines            = 1U;
    return AddLineComputeTask(task);
}

bool OglxFrameBuilder::AppendTriangleStrip(uint32_t baseVertex, uint32_t vertCount,
                                            const ObjectData& /*objData*/,
                                            MaterialType material,
                                            BlendMode blendMode) noexcept {
    if (vertCount < 3U) { return false; }
    const uint32_t triCount    = vertCount - 2U;
    const uint32_t indexNeeded = triCount * 3U;
    if (vertexCount_ + vertCount > OGLX_MAX_VERTICES)  { return false; }
    if (indexCount_  + indexNeeded > OGLX_MAX_INDICES)  { return false; }
    if (renderObjectCount_ >= OGLX_MAX_OBJECTS_PER_FRAME) { return false; }

    const uint32_t objIdx = objectDataCount_ - 1U;

    for (uint32_t i = 0U; i < vertCount; ++i) {
        OglxVertex v  = tempVertices_[i];
        v.objectID    = objIdx;
        vertices_[vertexCount_++] = v;
    }
    for (uint32_t i = 0U; i < triCount; ++i) {
        if ((i & 1U) == 0U) {
            indices_[indexCount_++] = baseVertex + i;
            indices_[indexCount_++] = baseVertex + i + 1U;
            indices_[indexCount_++] = baseVertex + i + 2U;
        } else {
            indices_[indexCount_++] = baseVertex + i + 1U;
            indices_[indexCount_++] = baseVertex + i;
            indices_[indexCount_++] = baseVertex + i + 2U;
        }
    }

    RenderObject& ro   = renderObjects_[renderObjectCount_++];
    ro.material        = material;
    ro.blendMode       = blendMode;
    ro.indexCount      = indexNeeded;
    ro.firstIndex      = indexCount_ - indexNeeded;
    ro.vertexOffset    = static_cast<int32_t>(baseVertex);
    ro.objectDataIndex = objIdx;
    return true;
}
