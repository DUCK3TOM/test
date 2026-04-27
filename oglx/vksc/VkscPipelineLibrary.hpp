#pragma once

#include "oglx/api/sgl_types.hpp"
#include <vulkan/vulkan.h>
#include <array>

// ============================================================
// VkscPipelineLibrary (重写版)
//
// 职责：AOT（提前编译）管线库，初始化阶段创建所有 VkPipeline，
//       渲染循环仅按 PipelineStateKey 查找，零动态分配。
//
// DO-178C：
//  - 使用固定容量数组替换 std::unordered_map
//  - 所有管线在 Init() 阶段一次性创建
//  - 无动态管线创建
// ============================================================

// 固定容量的管线表条目（DO-178C：静态数组代替 hash map）
struct PipelineTableEntry final {
    PipelineStateKey key{};
    PipelineResource resource{};
    bool             occupied = false;
};

// 最大管线数：MaterialType(5 含 FONT_ATLAS) × BlendMode(2) = 10，保留余量
constexpr uint32_t OGLX_MAX_PIPELINES = 16U;

// ============================================================
// 阶段2：AOT Manifest（第一阶段固定管线全集）
// 说明：
//  - 清单是编译期常量，运行期不派生、不扩展
//  - 每条记录显式绑定 Material + Blend + Shader Program
// ============================================================
enum class ShaderProgramId : uint8_t {
    Solid = 0U,
    UnifiedLine = 1U,
    Textured = 2U,
    Gradient = 3U,
    FontAtlas = 4U
};

struct PipelineManifestEntry final {
    MaterialType    material{};
    BlendMode       blend{};
    ShaderProgramId program{};
};

constexpr std::array<PipelineManifestEntry, 10U> OGLX_PHASE1_PIPELINE_MANIFEST{{
    { MaterialType::UNIFIED_LINE, BlendMode::Opaque,      ShaderProgramId::UnifiedLine },
    { MaterialType::UNIFIED_LINE, BlendMode::Transparent, ShaderProgramId::UnifiedLine },
    { MaterialType::SOLID_COLOR,  BlendMode::Opaque,      ShaderProgramId::Solid },
    { MaterialType::SOLID_COLOR,  BlendMode::Transparent, ShaderProgramId::Solid },
    { MaterialType::TEXTURED,     BlendMode::Opaque,      ShaderProgramId::Textured },
    { MaterialType::TEXTURED,     BlendMode::Transparent, ShaderProgramId::Textured },
    { MaterialType::GRADIENT,     BlendMode::Opaque,      ShaderProgramId::Gradient },
    { MaterialType::GRADIENT,     BlendMode::Transparent, ShaderProgramId::Gradient },
    { MaterialType::FONT_ATLAS,   BlendMode::Opaque,      ShaderProgramId::FontAtlas },
    { MaterialType::FONT_ATLAS,   BlendMode::Transparent, ShaderProgramId::FontAtlas },
}};

// ============================================================
// 初始化参数：包含所有需要的 Vulkan 对象引用和 SPIR-V 代码
// ============================================================
struct PipelineLibraryInitParams final {
    VkDevice              device              = VK_NULL_HANDLE;
    VkRenderPass          renderPass          = VK_NULL_HANDLE;
    VkDescriptorSetLayout descriptorSetLayout = VK_NULL_HANDLE;
    /// 若非空，则使用已有 PipelineLayout（与描述符集布局一致），库不再创建布局（Vulkan SC：管线对象仅初始化期创建，布局由宿主预建）
    VkPipelineLayout      externalPipelineLayout = VK_NULL_HANDLE;
    VkExtent2D            extent{};

    // SPIR-V 字节码（Init 期间只读；vkCreateShaderModule 后即销毁模块）
    const uint32_t* solidVertSpv   = nullptr; uint32_t solidVertSize   = 0U;
    const uint32_t* solidFragSpv   = nullptr; uint32_t solidFragSize   = 0U;
    const uint32_t* lineVertSpv    = nullptr; uint32_t lineVertSize    = 0U;
    const uint32_t* lineFragSpv    = nullptr; uint32_t lineFragSize    = 0U;
    const uint32_t* texVertSpv     = nullptr; uint32_t texVertSize     = 0U;
    const uint32_t* texFragSpv     = nullptr; uint32_t texFragSize     = 0U;
    const uint32_t* gradFragSpv    = nullptr; uint32_t gradFragSize    = 0U;
    const uint32_t* fontFragSpv    = nullptr; uint32_t fontFragSize    = 0U;
};

class VkscPipelineLibrary final {
public:
    // 初始化：创建所有 AOT 管线
    bool Init(const PipelineLibraryInitParams& params) noexcept;

    // 清理所有管线
    void Cleanup(VkDevice device) noexcept;

    // 按 PipelineStateKey 查找
    const PipelineResource* Find(const PipelineStateKey& key) const noexcept;

    // 按材质类型快速查找（BlendMode::Opaque）
    const PipelineResource* FindByMaterial(MaterialType material) const noexcept;

    // 获取共享的 PipelineLayout（所有管线共用）
    VkPipelineLayout GetSharedLayout() const noexcept { return sharedLayout_; }

    // 获取共享的 DescriptorSetLayout
    VkDescriptorSetLayout GetDescriptorSetLayout() const noexcept { return descriptorSetLayout_; }

    /// 掩膜 stencil 预通道：仅写模板、不写颜色（与主绘制共用 layout / 着色器）
    VkPipeline GetMaskStencilWritePipeline() const noexcept { return maskStencilWritePipeline_; }

private:
    std::array<PipelineTableEntry, OGLX_MAX_PIPELINES> table_{};
    uint32_t                                           count_ = 0U;
    VkPipelineLayout                                   sharedLayout_        = VK_NULL_HANDLE;
    VkDescriptorSetLayout                              descriptorSetLayout_ = VK_NULL_HANDLE;
    bool                                               ownsPipelineLayout_ = true;
    VkPipeline                                         maskStencilWritePipeline_ = VK_NULL_HANDLE;

    // 工具：创建 VkShaderModule
    static VkShaderModule CreateShaderModule(VkDevice device,
                                              const uint32_t* spvCode,
                                              uint32_t sizeBytes) noexcept;

    // 工具：创建图形管线
    bool CreateGraphicsPipeline(VkDevice device,
                                 VkRenderPass renderPass,
                                 VkShaderModule vertMod,
                                 VkShaderModule fragMod,
                                 bool enableBlend,
                                 const VkExtent2D& extent,
                                 PipelineResource* outResource) noexcept;

    bool CreateMaskStencilWritePipeline(VkDevice device,
                                        VkRenderPass renderPass,
                                        VkShaderModule vertMod,
                                        VkShaderModule fragMod,
                                        const VkExtent2D& extent) noexcept;

    // 工具：注册管线到查找表
    bool Register(const PipelineStateKey& key,
                   const PipelineResource& resource) noexcept;
};
