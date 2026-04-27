#include "oglx/renderer/OglxBufferManager.hpp"
#include <cstring>

bool OglxBufferManager::CreateBuf(VkDevice /*device*/,
                                  OglxMemoryPool& pool,
                                  MemoryPool& memPool,
                                  VkDeviceSize size,
                                  VkBufferUsageFlags usage,
                                  VkBuffer* outBuf,
                                  Allocation* outAlloc,
                                  std::string& errOut) noexcept
{
    if (outBuf == nullptr || outAlloc == nullptr) { return false; }
    return pool.CreateBufferFromPool(size, usage, memPool, *outBuf, *outAlloc, errOut);
}

bool OglxBufferManager::Init(VkDevice device,
                             OglxMemoryPool& memPool,
                             MemoryPool& hostPool,
                             uint32_t framesInFlight) noexcept
{
    if (device == VK_NULL_HANDLE || framesInFlight == 0U ||
        framesInFlight > OGLX_MAX_FRAMES_IN_FLIGHT) {
        return false;
    }
    framesInFlight_ = framesInFlight;

    constexpr VkDeviceSize kVertexBufSize   = sizeof(OglxVertex)   * OGLX_MAX_VERTICES;
    constexpr VkDeviceSize kIndexBufSize    = sizeof(uint32_t)     * OGLX_MAX_INDICES;
    constexpr VkDeviceSize kObjDataBufSize  = sizeof(ObjectData)   * OGLX_MAX_OBJECTS_PER_FRAME;
    constexpr VkDeviceSize kRawLineBufSize  = sizeof(OglxVertex)   * OGLX_MAX_RAW_VERTICES;
    constexpr VkDeviceSize kLineTaskBufSize = sizeof(LineComputeTask) * OGLX_MAX_LINE_TASKS;
    // Compute Shader 输出：最坏情况每条原始线段生成 8 个扩展顶点 + 6 个索引
    constexpr VkDeviceSize kCompOutVertSize = sizeof(OglxVertex) * OGLX_MAX_RAW_VERTICES * 8U;
    constexpr VkDeviceSize kCompOutIdxSize  = sizeof(uint32_t)  * OGLX_MAX_RAW_VERTICES * 12U;

    for (uint32_t i = 0U; i < framesInFlight_; ++i) {
        PerFrameBuffers& f = frames_[i];

        std::string err;
        if (!CreateBuf(device, memPool, hostPool, kVertexBufSize,
            VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, &f.vertexBuffer, &f.vertexAlloc, err)) { return false; }

        if (!CreateBuf(device, memPool, hostPool, kIndexBufSize,
            VK_BUFFER_USAGE_INDEX_BUFFER_BIT, &f.indexBuffer, &f.indexAlloc, err)) { return false; }

        if (!CreateBuf(device, memPool, hostPool, kObjDataBufSize,
            VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, &f.objectDataBuffer, &f.objectDataAlloc, err)) { return false; }

        if (!CreateBuf(device, memPool, hostPool, kRawLineBufSize,
            VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, &f.rawLineBuffer, &f.rawLineAlloc, err)) { return false; }

        if (!CreateBuf(device, memPool, hostPool, kLineTaskBufSize,
            VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
            &f.lineTaskBuffer, &f.lineTaskAlloc, err)) { return false; }
    }
    return true;
}

void OglxBufferManager::Cleanup(VkDevice device) noexcept {
    if (device == VK_NULL_HANDLE) { return; }
    for (uint32_t i = 0U; i < framesInFlight_; ++i) {
        PerFrameBuffers& f = frames_[i];
        if (f.vertexBuffer != VK_NULL_HANDLE) {
            vkDestroyBuffer(device, f.vertexBuffer, nullptr);
            f.vertexBuffer = VK_NULL_HANDLE;
        }
        if (f.indexBuffer != VK_NULL_HANDLE) {
            vkDestroyBuffer(device, f.indexBuffer, nullptr);
            f.indexBuffer = VK_NULL_HANDLE;
        }
        if (f.objectDataBuffer != VK_NULL_HANDLE) {
            vkDestroyBuffer(device, f.objectDataBuffer, nullptr);
            f.objectDataBuffer = VK_NULL_HANDLE;
        }
        if (f.rawLineBuffer != VK_NULL_HANDLE) {
            vkDestroyBuffer(device, f.rawLineBuffer, nullptr);
            f.rawLineBuffer = VK_NULL_HANDLE;
        }
        if (f.lineTaskBuffer != VK_NULL_HANDLE) {
            vkDestroyBuffer(device, f.lineTaskBuffer, nullptr);
            f.lineTaskBuffer = VK_NULL_HANDLE;
        }
    }
}

bool OglxBufferManager::UploadFrameData(
    uint32_t frameIdx,
    const OglxVertex*     vertices,   uint32_t vertexCount,
    const uint32_t*       indices,    uint32_t indexCount,
    const ObjectData*     objData,    uint32_t objDataCount,
    const OglxVertex*     rawLines,   uint32_t rawLineCount,
    const LineComputeTask* lineTasks, uint32_t lineTaskCount) noexcept
{
    if (frameIdx >= framesInFlight_) { return false; }
    if (vertexCount > OGLX_MAX_VERTICES ||
        indexCount > OGLX_MAX_INDICES ||
        objDataCount > OGLX_MAX_OBJECTS_PER_FRAME ||
        rawLineCount > OGLX_MAX_RAW_VERTICES ||
        lineTaskCount > OGLX_MAX_LINE_TASKS) {
        return false;
    }
    const PerFrameBuffers& f = frames_[frameIdx];

    auto mapCopy = [](const Allocation& alloc, const void* src, size_t bytes) -> bool {
        if (alloc.mappedPtr == nullptr || src == nullptr || bytes == 0U) { return bytes == 0U; }
        std::memcpy(alloc.mappedPtr, src, bytes);
        return true;
    };

    if (!mapCopy(f.vertexAlloc,   vertices,  sizeof(OglxVertex)    * vertexCount))   { return false; }
    if (!mapCopy(f.indexAlloc,    indices,   sizeof(uint32_t)      * indexCount))    { return false; }
    if (!mapCopy(f.objectDataAlloc, objData, sizeof(ObjectData)    * objDataCount))  { return false; }
    if (!mapCopy(f.rawLineAlloc,  rawLines,  sizeof(OglxVertex)    * rawLineCount))  { return false; }
    if (!mapCopy(f.lineTaskAlloc, lineTasks, sizeof(LineComputeTask) * lineTaskCount)) { return false; }
    return true;
}

const OglxBufferManager::PerFrameBuffers& OglxBufferManager::GetFrame(uint32_t idx) const noexcept {
    if (idx >= framesInFlight_) { return frames_[0]; }
    return frames_[idx];
}

OglxBufferManager::PerFrameBuffers& OglxBufferManager::GetFrame(uint32_t idx) noexcept {
    if (idx >= framesInFlight_) { return frames_[0]; }
    return frames_[idx];
}
