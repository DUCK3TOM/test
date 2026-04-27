#pragma once

#include "oglx/api/sgl_types.hpp"
#include <array>

// ============================================================
// OglxFrameBuilder
//
// 职责：收集单帧内所有几何数据（顶点、索引、RenderObject列表、
//       ObjectData 列表），供渲染器在帧末一次性上传 GPU。
//
// 对应 main.cpp 中的：
//   frameVertices、frameIndices、renderList、frameObjectData、
//   tempVertices、commitPrimitive、finalizeFrameGeometry、updateBuffers。
//
// DO-178C：使用 std::array 固定容量，绝不动态分配。
// ============================================================
class OglxFrameBuilder final {
public:
    // 每帧重置（sglReset 调用）
    void ResetFrame() noexcept;

    // ------ 图元构建接口 ------

    // 开始一个图元（对应 sglBegin）
    void BeginPrimitive(GraphicType type) noexcept;

    // 添加顶点（对应 sglVertex2f）
    bool AddVertex(float x, float y, float s = 0.0f, float t = 0.0f) noexcept;

    // 提交当前图元（对应 commitPrimitive），返回 objectID
    // objectData 包含当前状态（颜色/矩阵/线宽等），由外层填充后传入
    bool CommitPrimitive(const ObjectData& objData,
                          MaterialType material,
                          BlendMode blendMode,
                          bool isLineType) noexcept;

    // ------ 路径子路径追加接口 ------

    // 追加已三角化/离散化的子路径顶点（对应 sglFillPath/sglOutlinePath 后端）
    bool AppendTriangleList(const OglxVertex* verts, uint32_t vertCount,
                             const uint32_t* indices, uint32_t indexCount,
                             const ObjectData& objData,
                             MaterialType material,
                             BlendMode blendMode) noexcept;

    // 追加原始线段顶点（供 Compute Shader 线段处理）
    bool AppendRawLineVertices(const OglxVertex* verts, uint32_t count,
                                uint32_t* outRawOffset) noexcept;

    // ------ RenderObject 列表 ------

    uint32_t GetRenderObjectCount() const noexcept { return renderObjectCount_; }
    const RenderObject* GetRenderObjects() const noexcept { return renderObjects_.data(); }

    // ------ 帧顶点/索引访问 ------

    uint32_t GetVertexCount() const noexcept { return vertexCount_; }
    uint32_t GetIndexCount()  const noexcept { return indexCount_; }
    const OglxVertex*  GetVertices()  const noexcept { return vertices_.data(); }
    const uint32_t*    GetIndices()   const noexcept { return indices_.data(); }

    // ------ 临时顶点缓冲（sglBegin/End 期间使用） ------

    void ClearTempVertices() noexcept { tempVertexCount_ = 0U; }
    uint32_t GetTempVertexCount() const noexcept { return tempVertexCount_; }
    const OglxVertex* GetTempVertices() const noexcept { return tempVertices_.data(); }

    // ------ ObjectData SSBO ------

    uint32_t GetObjectDataCount() const noexcept { return objectDataCount_; }
    const ObjectData* GetObjectDataArray() const noexcept { return objectDataArray_.data(); }

    // ------ 原始线段顶点（供 Compute Shader）------

    uint32_t GetRawVertexCount() const noexcept { return rawVertexCount_; }
    const OglxVertex* GetRawVertices() const noexcept { return rawVertices_.data(); }

    // ------ 线段 Compute 任务列表 ------

    uint32_t GetLineComputeTaskCount() const noexcept { return lineTaskCount_; }
    const LineComputeTask* GetLineComputeTasks() const noexcept { return lineTasks_.data(); }

    bool AddLineComputeTask(const LineComputeTask& task) noexcept;

private:
    // 当前图元状态
    GraphicType currentType_ = GraphicType::SGL_POLYGON;
    bool        building_    = false;

    // 帧级固定容量缓冲
    std::array<OglxVertex,  OGLX_MAX_VERTICES>          vertices_{};
    std::array<uint32_t,    OGLX_MAX_INDICES>            indices_{};
    std::array<RenderObject, OGLX_MAX_OBJECTS_PER_FRAME>  renderObjects_{};
    std::array<ObjectData,  OGLX_MAX_OBJECTS_PER_FRAME>  objectDataArray_{};

    // 临时顶点缓冲（sglBegin/End 期间）
    std::array<OglxVertex,  OGLX_MAX_TEMP_VERTICES>      tempVertices_{};

    // 原始线段顶点（Compute Shader 输入）
    std::array<OglxVertex,  OGLX_MAX_RAW_VERTICES>       rawVertices_{};

    // 线段 Compute 任务
    std::array<LineComputeTask, OGLX_MAX_LINE_TASKS>     lineTasks_{};

    uint32_t vertexCount_      = 0U;
    uint32_t indexCount_       = 0U;
    uint32_t renderObjectCount_ = 0U;
    uint32_t objectDataCount_  = 0U;
    uint32_t tempVertexCount_  = 0U;
    uint32_t rawVertexCount_   = 0U;
    uint32_t lineTaskCount_    = 0U;

    // 将临时顶点按拓扑索引化追加到 frameVertices/Indices
    bool TriangulatePolygon(uint32_t baseVertex, uint32_t vertCount,
                             const ObjectData& objData,
                             MaterialType material, BlendMode blendMode) noexcept;

    bool AppendLineStrip(uint32_t objectIdx, uint32_t baseVertex,
                          uint32_t vertCount, bool isLoop) noexcept;

    bool AppendLines(uint32_t objectIdx, uint32_t baseVertex,
                     uint32_t vertCount) noexcept;

    bool AppendTriangleStrip(uint32_t baseVertex, uint32_t vertCount,
                              const ObjectData& objData,
                              MaterialType material, BlendMode blendMode) noexcept;
};
