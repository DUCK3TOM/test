#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#define VK_USE_PLATFORM_WIN32_KHR
#include <vulkan/vulkan.h>

#include "oglx/api/sgl_types.hpp"
#include "oglx/device/OglxMemoryPool.hpp"
#include "oglx/platform/DesktopWindowHandle.hpp"
#include "oglx/platform/IPresentation.hpp"
#include "oglx/vksc/VkscComputeDispatch.hpp"
#include "oglx/vksc/VkscPipelineLibrary.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/// 一帧主通道录制所需快照（由 sglContext 填充，无 Vulkan 类型）
struct OglxSglFrameRecordInputs final {
	uint32_t currentFrame = 0;
	uint64_t absoluteFrameCount = 0;
	int32_t viewportX = 0;
	int32_t viewportY = 0;
	int32_t viewportWidth = 0;
	int32_t viewportHeight = 0;
	OglxRect2DPod mainScissor{};
	OglxRect2DPod maskStencilScissor{};
	bool maskStencilEnabled = false;
	bool computeHostWriteBarrier = false;
	bool computeToTransferBarrier = false;
	bool computeTransferToVertexBarrier = false;
	uint32_t totalSegmentsToProcess = 0;
	bool hasVerticesAndIndices = false;
	size_t frameVerticesSize = 0;
	size_t frameIndicesSize = 0;
	uint32_t gpuGeneratedVertexCount = 0;
	uint32_t gpuGeneratedIndexCount = 0;
	uint32_t lineTaskCount = 0;
	bool continueStencil = false;
	const std::vector<RenderObject>* renderList = nullptr;
};

struct QueueFamilyIndices {
	std::optional<uint32_t> graphicsFamily;
	std::optional<uint32_t> presentFamily;
	bool isComplete() {
		return graphicsFamily.has_value() && presentFamily.has_value();
	}
};

struct Phase1ShaderManifest final {
	std::string solidVert;
	std::string solidFrag;
	std::string lineVert;
	std::string lineFrag;
	std::string texVert;
	std::string texFrag;
	std::string gradFrag;
	std::string fontFrag;
	std::string compute;
};

struct ComputePushConstants {
	uint32_t taskCount;
};

/// 与 `OglxSglContext` 分离的 Vulkan 设备资源、内存池、缓冲、管线与描述符生命周期。
class OglxRenderer final {
public:
	using LogFn = std::function<void(const std::string&)>;

	static constexpr int OGLX_MAX_FRAMES_IN_FLIGHT = 3;

	bool Initialize(oglx::platform::DesktopWindowHandle window,
	                std::unique_ptr<IPresentation>&& presentation,
	                bool enableValidationLayers,
	                const LogFn& logFatal) noexcept;

	void Cleanup() noexcept;

	/// 单次提交命令缓冲（纹理上传、布局转换等初始化期路径）
	void executeSetupCommands(const std::function<void(VkCommandBuffer)>& commandLambda);

	/// 运行期：将当前读索引对应的纹理 / 字图集视图写回指定帧的 graphics descriptor set（binding 1/2）
	void updateGraphicsDescriptorImageSamplers(uint32_t frameIndex) noexcept;

	/// 供 sglContext 在 CPU 侧上传纹理等路径调用（原私有辅助）
	bool createBufferFromPool(VkDeviceSize size, VkBufferUsageFlags usage, MemoryPool& pool, VkBuffer& buffer, Allocation& allocation);
	void transitionImageLayout(VkCommandBuffer commandBuffer, VkImage image, VkFormat format, VkImageLayout oldLayout, VkImageLayout newLayout);
	void copyBufferToImage(VkCommandBuffer commandBuffer, VkBuffer buffer, VkImage image, uint32_t width, uint32_t height);

	/// CPU 侧纹理像素暂存，帧内 Record 开头转入 device-local 双缓冲槽（原 sglContext::uploadPixelsToTextureImage）
	bool UploadPixelsToTextureImage(uint32_t width, uint32_t height, uint32_t vkFormat, uint32_t bpp,
	                                const uint8_t* pixels) noexcept;

	/// SGL 主通道：屏障、计算、拷贝、RenderPass、绘制与时间戳（原 sglContext::recordCommandBuffer 中的 vkCmd*）
	void RecordSglFrameCommandBuffer(VkCommandBuffer commandBuffer, uint32_t imageIndex,
	                                 const OglxSglFrameRecordInputs& in) noexcept;

	/// 等待栅栏、查询 GPU 时间、acquire、录制、提交、present（原 sglContext::drawFrame 中的设备调用）
	bool ExecuteSglDrawFrame(const OglxSglFrameRecordInputs& in, double* outGpuFrameTimeMs,
	                         std::size_t& currentFrame, uint64_t& absoluteFrameCount) noexcept;

	// --- 以下成员原属 sglContext，录制与帧循环直接访问 ---
	OglxMemoryPool memoryPoolManager{};

	VkInstance instance = VK_NULL_HANDLE;
	VkDebugUtilsMessengerEXT debugMessenger = VK_NULL_HANDLE;
	VkSurfaceKHR surface = VK_NULL_HANDLE;
	VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
	VkDevice device = VK_NULL_HANDLE;
	VkQueue graphicsQueue = VK_NULL_HANDLE;
	VkQueue presentQueue = VK_NULL_HANDLE;
	std::unique_ptr<IPresentation> presentation_{};

	VkFormat swapChainImageFormat = VK_FORMAT_UNDEFINED;
	VkExtent2D swapChainExtent = { 0, 0 };

	VkFormat depthStencilFormat = VK_FORMAT_UNDEFINED;
	std::vector<VkImage> depthStencilImages;
	std::vector<VkDeviceMemory> depthStencilMemories;
	std::vector<VkImageView> depthStencilImageViews;
	std::vector<uint8_t> depthStencilLayoutReady_{};

	VkRenderPass renderPass = VK_NULL_HANDLE;
	VkCommandPool commandPool = VK_NULL_HANDLE;
	std::vector<VkCommandBuffer> commandBuffers;

	std::vector<VkSemaphore> imageAvailableSemaphores;
	std::vector<VkSemaphore> renderFinishedSemaphores;
	std::vector<VkFence> inFlightFences;

	/// 业务纹理 / 字图集各双份 device-local 图像：运行期向非当前采样槽写入，再切换 readIndex，避免与采样竞争。
	std::array<VkImage, 2> textureImages{};
	std::array<VkImageView, 2> textureImageViews{};
	uint32_t textureReadIndex = 0U;
	VkSampler textureSampler = VK_NULL_HANDLE;
	std::array<VkImage, 2> fontAtlasImages{};
	std::array<VkImageView, 2> fontAtlasImageViews{};
	uint32_t fontAtlasReadIndex = 0U;

	VkscPipelineLibrary pipelineLibrary_{};
	VkPipelineLayout graphicsPipelineLayout = VK_NULL_HANDLE;
	VkDescriptorSetLayout graphicsDescriptorSetLayout = VK_NULL_HANDLE;
	VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
	std::vector<VkDescriptorSet> descriptorSets;

	VkscComputeDispatch computeDispatch_{};
	VkDescriptorSetLayout computeDescriptorSetLayout = VK_NULL_HANDLE;
	std::vector<VkDescriptorSet> computeDescriptorSets;

	std::vector<VkBuffer> objectDataBuffers;
	std::vector<Allocation> objectDataAllocations;

	MemoryPool deviceLocalPool;
	MemoryPool hostVisibleCoherentPool;

	VkBuffer rawVertexBuffer = VK_NULL_HANDLE;
	Allocation rawVertexAllocation;
	VkBuffer rawDistanceBuffer = VK_NULL_HANDLE;
	Allocation rawDistanceAllocation;
	VkBuffer lineTaskBuffer = VK_NULL_HANDLE;
	Allocation lineTaskAllocation;

	VkBuffer vertexBuffer = VK_NULL_HANDLE;
	Allocation vertexAllocation;
	VkBuffer indexBuffer = VK_NULL_HANDLE;
	Allocation indexAllocation;
	VkBuffer vertexStagingBuffer = VK_NULL_HANDLE;
	Allocation vertexStagingAllocation;
	VkBuffer indexStagingBuffer = VK_NULL_HANDLE;
	Allocation indexStagingAllocation;
	VkBuffer maskStencilVertexBuffer = VK_NULL_HANDLE;
	Allocation maskStencilVertexAllocation;

	VkQueryPool timestampQueryPool = VK_NULL_HANDLE;
	float gpuTimestampPeriod = 1.0f;

private:
	oglx::platform::DesktopWindowHandle initWindow_{ nullptr };
	bool enableValidationLayers_ = false;
	LogFn logFatal_{};

	QueueFamilyIndices findQueueFamilies(VkPhysicalDevice physDev);
	void cleanupSwapChain();
	bool createImageViews();
	bool findDepthStencilFormat() noexcept;
	void destroyDepthStencilResources() noexcept;
	VkImageView createDepthStencilImageView(VkImage image, VkFormat format) noexcept;
	bool createDepthStencilResources() noexcept;
	bool createRenderPass();
	bool createFramebuffers();
	bool createCommandPool();
	bool createCommandBuffers();
	bool createSyncObjects();
	std::optional<uint32_t> findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties);
	bool createTextureImage();
	bool createFontAtlasImage();
	bool createFontAtlasImageView();
	bool createImageFromPool(uint32_t width, uint32_t height, VkFormat format, VkImageTiling tiling, VkImageUsageFlags usage, MemoryPool& pool, VkImage& image, Allocation& allocation);
	bool createTextureImageView();
	VkImageView createImageView(VkImage image, VkFormat format);
	bool createTextureSampler();
	bool createPipelineLayouts();
	bool createAllPipelines();
	bool createComputePipeline();
	static std::optional<std::vector<char>> readFile(const std::string& filename);
	bool loadPhase1ShaderManifest(Phase1ShaderManifest* outManifest);
	void createPersistentBuffers();
	bool createDescriptorPool();
	bool createDescriptorSets();
	bool createTimestampQueryPool();
	void createMemoryPools();
	bool allocatePool(VkDeviceSize size, uint32_t memoryTypeIndex, MemoryPool& pool);
	bool allocateFromPool(MemoryPool& pool, const VkMemoryRequirements& memReq, Allocation& outAllocation);

	void flushPendingTextureDeviceUpload_(VkCommandBuffer commandBuffer) noexcept;

	std::vector<uint8_t> pendingTextureCpu_{};
	uint32_t pendingTextureW_ = 0U;
	uint32_t pendingTextureH_ = 0U;
	uint32_t pendingTextureFmt_ = 0U;
	uint32_t pendingTextureBpp_ = 0U;
	bool pendingTextureDirty_ = false;
};
