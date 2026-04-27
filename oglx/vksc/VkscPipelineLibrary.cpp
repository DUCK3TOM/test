#include "oglx/vksc/VkscPipelineLibrary.hpp"
#include "oglx/vksc/OglxVkCheck.hpp"

#include <cstdint>
#include <cstring>

// ============================================================
// 顶点属性描述（对应 OglxVertex）
// ============================================================
static const VkVertexInputBindingDescription kVertexBinding{
    0U,
    sizeof(OglxVertex),
    VK_VERTEX_INPUT_RATE_VERTEX
};

static const VkVertexInputAttributeDescription kVertexAttribs[]{
    { 0U, 0U, VK_FORMAT_R32G32_SFLOAT,   offsetof(OglxVertex, pos)          },
    { 1U, 0U, VK_FORMAT_R32G32_SFLOAT,   offsetof(OglxVertex, texCoord)     },
    { 2U, 0U, VK_FORMAT_R32_UINT,         offsetof(OglxVertex, objectID)     },
    { 3U, 0U, VK_FORMAT_R32_SFLOAT,       offsetof(OglxVertex, segmentLength) },
};
static constexpr uint32_t kAttribCount = static_cast<uint32_t>(
    sizeof(kVertexAttribs) / sizeof(kVertexAttribs[0]));

// ============================================================
VkShaderModule VkscPipelineLibrary::CreateShaderModule(VkDevice device,
                                                         const uint32_t* spvCode,
                                                         uint32_t sizeBytes) noexcept
{
    if (device == VK_NULL_HANDLE || spvCode == nullptr || sizeBytes == 0U) {
        return VK_NULL_HANDLE;
    }
    const VkShaderModuleCreateInfo info{
        VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        nullptr, 0U,
        sizeBytes,
        spvCode
    };
    VkShaderModule mod = VK_NULL_HANDLE;
    if (!oglxVkIsSuccess(vkCreateShaderModule(device, &info, nullptr, &mod))) {
        return VK_NULL_HANDLE;
    }
    return mod;
}

// ============================================================
bool VkscPipelineLibrary::CreateGraphicsPipeline(
    VkDevice device, VkRenderPass renderPass,
    VkShaderModule vertMod, VkShaderModule fragMod,
    bool enableBlend, const VkExtent2D& extent,
    PipelineResource* outResource) noexcept
{
    if (outResource == nullptr) { return false; }
    if (vertMod == VK_NULL_HANDLE || fragMod == VK_NULL_HANDLE) { return false; }

    const VkPipelineShaderStageCreateInfo stages[]{
        {
            VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            nullptr, 0U, VK_SHADER_STAGE_VERTEX_BIT, vertMod, "main", nullptr
        },
        {
            VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            nullptr, 0U, VK_SHADER_STAGE_FRAGMENT_BIT, fragMod, "main", nullptr
        }
    };

    const VkPipelineVertexInputStateCreateInfo vertexInput{
        VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        nullptr, 0U,
        1U, &kVertexBinding,
        kAttribCount, kVertexAttribs
    };

    const VkPipelineInputAssemblyStateCreateInfo inputAssembly{
        VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        nullptr, 0U, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, VK_FALSE
    };

    const VkViewport viewport{
        0.0f, 0.0f,
        static_cast<float>(extent.width),
        static_cast<float>(extent.height),
        0.0f, 1.0f
    };
    const VkRect2D scissor{{ 0, 0 }, extent};
    const VkPipelineViewportStateCreateInfo viewportState{
        VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        nullptr, 0U, 1U, &viewport, 1U, &scissor
    };

    const VkPipelineRasterizationStateCreateInfo rasterizer{
        VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        nullptr, 0U,
        VK_FALSE, VK_FALSE,
        VK_POLYGON_MODE_FILL,
        VK_CULL_MODE_NONE,
        VK_FRONT_FACE_COUNTER_CLOCKWISE,
        VK_FALSE, 0.0f, 0.0f, 0.0f, 1.0f
    };

    const VkPipelineMultisampleStateCreateInfo multisampling{
        VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
        nullptr, 0U, VK_SAMPLE_COUNT_1_BIT,
        VK_FALSE, 1.0f, nullptr, VK_FALSE, VK_FALSE
    };

    VkStencilOpState stencilRead{};
    stencilRead.failOp = VK_STENCIL_OP_KEEP;
    stencilRead.passOp = VK_STENCIL_OP_KEEP;
    stencilRead.depthFailOp = VK_STENCIL_OP_KEEP;
    stencilRead.compareOp = VK_COMPARE_OP_EQUAL;
    stencilRead.compareMask = 0xFFU;
    stencilRead.writeMask = 0x00U;
    stencilRead.reference = 0U;

    const VkPipelineDepthStencilStateCreateInfo depthStencil{
        VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
        nullptr, 0U,
        VK_FALSE,
        VK_FALSE,
        VK_COMPARE_OP_LESS,
        VK_FALSE,
        VK_TRUE,
        stencilRead,
        stencilRead,
        0.0f,
        1.0f
    };

    VkPipelineColorBlendAttachmentState blendAttach{};
    blendAttach.colorWriteMask = VK_COLOR_COMPONENT_R_BIT |
                                  VK_COLOR_COMPONENT_G_BIT |
                                  VK_COLOR_COMPONENT_B_BIT |
                                  VK_COLOR_COMPONENT_A_BIT;
    if (enableBlend) {
        blendAttach.blendEnable         = VK_TRUE;
        blendAttach.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        blendAttach.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        blendAttach.colorBlendOp        = VK_BLEND_OP_ADD;
        blendAttach.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        blendAttach.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
        blendAttach.alphaBlendOp        = VK_BLEND_OP_ADD;
    } else {
        blendAttach.blendEnable = VK_FALSE;
    }

    const VkPipelineColorBlendStateCreateInfo colorBlending{
        VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        nullptr, 0U,
        VK_FALSE, VK_LOGIC_OP_COPY,
        1U, &blendAttach,
        { 0.0f, 0.0f, 0.0f, 0.0f }
    };

    // 动态视口、裁剪与线宽（与 OglxSglContext 原管线一致）
    const VkDynamicState dynamicStates[]{
        VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR,
        VK_DYNAMIC_STATE_LINE_WIDTH,
        VK_DYNAMIC_STATE_STENCIL_REFERENCE
    };
    const VkPipelineDynamicStateCreateInfo dynamicState{
        VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
        nullptr, 0U, static_cast<uint32_t>(sizeof(dynamicStates) / sizeof(dynamicStates[0])), dynamicStates
    };

    const VkGraphicsPipelineCreateInfo pipelineInfo{
        VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        nullptr, 0U,
        2U, stages,
        &vertexInput, &inputAssembly, nullptr,
        &viewportState, &rasterizer, &multisampling, &depthStencil,
        &colorBlending, &dynamicState,
        sharedLayout_, renderPass, 0U,
        VK_NULL_HANDLE, -1
    };

    VkPipeline createdPipeline = VK_NULL_HANDLE;
    OGLX_VK_CHECK_BOOL(vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1U,
                                                 &pipelineInfo, nullptr,
                                                 &createdPipeline));
    outResource->pipeline = reinterpret_cast<std::uintptr_t>(createdPipeline);
    outResource->layout   = reinterpret_cast<std::uintptr_t>(sharedLayout_);
    return true;
}

bool VkscPipelineLibrary::CreateMaskStencilWritePipeline(
    VkDevice device, VkRenderPass renderPass,
    VkShaderModule vertMod, VkShaderModule fragMod,
    const VkExtent2D& extent) noexcept
{
    if (vertMod == VK_NULL_HANDLE || fragMod == VK_NULL_HANDLE) { return false; }

    const VkPipelineShaderStageCreateInfo stages[]{
        {
            VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            nullptr, 0U, VK_SHADER_STAGE_VERTEX_BIT, vertMod, "main", nullptr
        },
        {
            VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            nullptr, 0U, VK_SHADER_STAGE_FRAGMENT_BIT, fragMod, "main", nullptr
        }
    };

    const VkPipelineVertexInputStateCreateInfo vertexInput{
        VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        nullptr, 0U,
        1U, &kVertexBinding,
        kAttribCount, kVertexAttribs
    };

    const VkPipelineInputAssemblyStateCreateInfo inputAssembly{
        VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        nullptr, 0U, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, VK_FALSE
    };

    const VkViewport viewport{
        0.0f, 0.0f,
        static_cast<float>(extent.width),
        static_cast<float>(extent.height),
        0.0f, 1.0f
    };
    const VkRect2D scissor{{ 0, 0 }, extent};
    const VkPipelineViewportStateCreateInfo viewportState{
        VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        nullptr, 0U, 1U, &viewport, 1U, &scissor
    };

    const VkPipelineRasterizationStateCreateInfo rasterizer{
        VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        nullptr, 0U,
        VK_FALSE, VK_FALSE,
        VK_POLYGON_MODE_FILL,
        VK_CULL_MODE_NONE,
        VK_FRONT_FACE_COUNTER_CLOCKWISE,
        VK_FALSE, 0.0f, 0.0f, 0.0f, 1.0f
    };

    const VkPipelineMultisampleStateCreateInfo multisampling{
        VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
        nullptr, 0U, VK_SAMPLE_COUNT_1_BIT,
        VK_FALSE, 1.0f, nullptr, VK_FALSE, VK_FALSE
    };

    VkStencilOpState stencilWrite{};
    stencilWrite.failOp = VK_STENCIL_OP_KEEP;
    stencilWrite.passOp = VK_STENCIL_OP_REPLACE;
    stencilWrite.depthFailOp = VK_STENCIL_OP_KEEP;
    stencilWrite.compareOp = VK_COMPARE_OP_ALWAYS;
    stencilWrite.compareMask = 0xFFU;
    stencilWrite.writeMask = 0xFFU;
    stencilWrite.reference = 0U;

    const VkPipelineDepthStencilStateCreateInfo depthStencil{
        VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
        nullptr, 0U,
        VK_FALSE,
        VK_FALSE,
        VK_COMPARE_OP_LESS,
        VK_FALSE,
        VK_TRUE,
        stencilWrite,
        stencilWrite,
        0.0f,
        1.0f
    };

    VkPipelineColorBlendAttachmentState blendAttach{};
    blendAttach.blendEnable = VK_FALSE;
    blendAttach.colorWriteMask = 0U;

    const VkPipelineColorBlendStateCreateInfo colorBlending{
        VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        nullptr, 0U,
        VK_FALSE, VK_LOGIC_OP_COPY,
        1U, &blendAttach,
        { 0.0f, 0.0f, 0.0f, 0.0f }
    };

    const VkDynamicState dynamicStates[]{
        VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR,
        VK_DYNAMIC_STATE_STENCIL_REFERENCE
    };
    const VkPipelineDynamicStateCreateInfo dynamicState{
        VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
        nullptr, 0U, static_cast<uint32_t>(sizeof(dynamicStates) / sizeof(dynamicStates[0])), dynamicStates
    };

    const VkGraphicsPipelineCreateInfo pipelineInfo{
        VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        nullptr, 0U,
        2U, stages,
        &vertexInput, &inputAssembly, nullptr,
        &viewportState, &rasterizer, &multisampling, &depthStencil,
        &colorBlending, &dynamicState,
        sharedLayout_, renderPass, 0U,
        VK_NULL_HANDLE, -1
    };

    OGLX_VK_CHECK_BOOL(vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1U,
                                                 &pipelineInfo, nullptr,
                                                 &maskStencilWritePipeline_));
    return true;
}

bool VkscPipelineLibrary::Register(const PipelineStateKey& key,
                                    const PipelineResource& resource) noexcept
{
    if (count_ >= OGLX_MAX_PIPELINES) { return false; }
    table_[count_].key      = key;
    table_[count_].resource = resource;
    table_[count_].occupied = true;
    ++count_;
    return true;
}

bool VkscPipelineLibrary::Init(const PipelineLibraryInitParams& p) noexcept {
    if (p.device == VK_NULL_HANDLE || p.renderPass == VK_NULL_HANDLE ||
        p.descriptorSetLayout == VK_NULL_HANDLE) { return false; }

    descriptorSetLayout_ = p.descriptorSetLayout;
    count_               = 0U;
    ownsPipelineLayout_  = true;

    if (p.externalPipelineLayout != VK_NULL_HANDLE) {
        sharedLayout_       = p.externalPipelineLayout;
        ownsPipelineLayout_ = false;
    } else {
        const VkPipelineLayoutCreateInfo layoutInfo{
            VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
            nullptr, 0U,
            1U, &p.descriptorSetLayout,
            0U, nullptr
        };
        OGLX_VK_CHECK_BOOL(vkCreatePipelineLayout(p.device, &layoutInfo, nullptr, &sharedLayout_));
    }

    // ------ 创建着色器模块 ------
    VkShaderModule solidVert = CreateShaderModule(p.device, p.solidVertSpv, p.solidVertSize);
    VkShaderModule solidFrag = CreateShaderModule(p.device, p.solidFragSpv, p.solidFragSize);
    VkShaderModule lineVert  = CreateShaderModule(p.device, p.lineVertSpv,  p.lineVertSize);
    VkShaderModule lineFrag  = CreateShaderModule(p.device, p.lineFragSpv,  p.lineFragSize);
    VkShaderModule texVert   = CreateShaderModule(p.device, p.texVertSpv,   p.texVertSize);
    VkShaderModule texFrag   = CreateShaderModule(p.device, p.texFragSpv,   p.texFragSize);
    VkShaderModule gradFrag  = CreateShaderModule(p.device, p.gradFragSpv,  p.gradFragSize);
    VkShaderModule fontFragMod = CreateShaderModule(p.device, p.fontFragSpv,  p.fontFragSize);

    // 阶段2收口：manifest 条目必须使用其专属程序，不允许运行期回退到其它 shader。
    const VkShaderModule texOrGradVert = texVert;
    const VkShaderModule texFragUse    = texFrag;
    const VkShaderModule gradFragUse   = gradFrag;
    const VkShaderModule fontFragUse   = fontFragMod;

    auto cleanup = [&]() {
        auto destroy = [&](VkShaderModule m) {
            if (m != VK_NULL_HANDLE) { vkDestroyShaderModule(p.device, m, nullptr); }
        };
        destroy(solidVert); destroy(solidFrag);
        destroy(lineVert);  destroy(lineFrag);
        destroy(texVert);   destroy(texFrag);
        destroy(gradFrag);
        destroy(fontFragMod);
    };

    // ------ 阶段2：严格按编译期 Manifest 构建固定管线全集 ------
    auto resolveModules = [&](ShaderProgramId id, VkShaderModule* outVert, VkShaderModule* outFrag) -> bool {
        if (outVert == nullptr || outFrag == nullptr) { return false; }
        *outVert = VK_NULL_HANDLE;
        *outFrag = VK_NULL_HANDLE;
        switch (id) {
            case ShaderProgramId::UnifiedLine:
                *outVert = lineVert;
                *outFrag = lineFrag;
                return true;
            case ShaderProgramId::Solid:
                *outVert = solidVert;
                *outFrag = solidFrag;
                return true;
            case ShaderProgramId::Textured:
                *outVert = texOrGradVert;
                *outFrag = texFragUse;
                return true;
            case ShaderProgramId::Gradient:
                *outVert = texOrGradVert;
                *outFrag = gradFragUse;
                return true;
            case ShaderProgramId::FontAtlas:
                *outVert = texOrGradVert;
                *outFrag = fontFragUse;
                return true;
            default:
                return false;
        }
    };

    for (const auto& entry : OGLX_PHASE1_PIPELINE_MANIFEST) {
        VkShaderModule specVert = VK_NULL_HANDLE;
        VkShaderModule specFrag = VK_NULL_HANDLE;
        if (!resolveModules(entry.program, &specVert, &specFrag)) {
            cleanup();
            if (ownsPipelineLayout_ && sharedLayout_ != VK_NULL_HANDLE) {
                vkDestroyPipelineLayout(p.device, sharedLayout_, nullptr);
                sharedLayout_ = VK_NULL_HANDLE;
            }
            return false;
        }
        // 阶段2要求：清单中声明的管线必须全部可创建，禁止静默跳过。
        if (specVert == VK_NULL_HANDLE || specFrag == VK_NULL_HANDLE) {
            cleanup();
            if (ownsPipelineLayout_ && sharedLayout_ != VK_NULL_HANDLE) {
                vkDestroyPipelineLayout(p.device, sharedLayout_, nullptr);
                sharedLayout_ = VK_NULL_HANDLE;
            }
            return false;
        }
        PipelineResource res{};
        const bool enableBlend = (entry.blend == BlendMode::Transparent);
        if (!CreateGraphicsPipeline(p.device, p.renderPass,
                                     specVert, specFrag,
                                     enableBlend, p.extent, &res)) {
            cleanup();
            if (ownsPipelineLayout_ && sharedLayout_ != VK_NULL_HANDLE) {
                vkDestroyPipelineLayout(p.device, sharedLayout_, nullptr);
                sharedLayout_ = VK_NULL_HANDLE;
            }
            return false;
        }
        const PipelineStateKey key{ entry.material, entry.blend };
        if (!Register(key, res)) {
            vkDestroyPipeline(p.device, reinterpret_cast<VkPipeline>(res.pipeline), nullptr);
            cleanup();
            if (ownsPipelineLayout_ && sharedLayout_ != VK_NULL_HANDLE) {
                vkDestroyPipelineLayout(p.device, sharedLayout_, nullptr);
                sharedLayout_ = VK_NULL_HANDLE;
            }
            return false;
        }
    }
    if (count_ != static_cast<uint32_t>(OGLX_PHASE1_PIPELINE_MANIFEST.size())) {
        cleanup();
        if (ownsPipelineLayout_ && sharedLayout_ != VK_NULL_HANDLE) {
            vkDestroyPipelineLayout(p.device, sharedLayout_, nullptr);
            sharedLayout_ = VK_NULL_HANDLE;
        }
        return false;
    }

    if (solidVert != VK_NULL_HANDLE && solidFrag != VK_NULL_HANDLE) {
        if (!CreateMaskStencilWritePipeline(p.device, p.renderPass, solidVert, solidFrag, p.extent)) {
            cleanup();
            for (uint32_t i = 0U; i < count_; ++i) {
                if (table_[i].occupied && table_[i].resource.pipeline != 0U) {
                    vkDestroyPipeline(p.device, reinterpret_cast<VkPipeline>(table_[i].resource.pipeline), nullptr);
                    table_[i].resource.pipeline = 0U;
                }
            }
            count_ = 0U;
            if (ownsPipelineLayout_ && sharedLayout_ != VK_NULL_HANDLE) {
                vkDestroyPipelineLayout(p.device, sharedLayout_, nullptr);
                sharedLayout_ = VK_NULL_HANDLE;
            }
            return false;
        }
    }

    cleanup();
    return true;
}

void VkscPipelineLibrary::Cleanup(VkDevice device) noexcept {
    if (device == VK_NULL_HANDLE) { return; }
    if (maskStencilWritePipeline_ != VK_NULL_HANDLE) {
        vkDestroyPipeline(device, maskStencilWritePipeline_, nullptr);
        maskStencilWritePipeline_ = VK_NULL_HANDLE;
    }
    for (uint32_t i = 0U; i < count_; ++i) {
        if (table_[i].occupied && table_[i].resource.pipeline != 0U) {
            vkDestroyPipeline(device, reinterpret_cast<VkPipeline>(table_[i].resource.pipeline), nullptr);
            table_[i].resource.pipeline = 0U;
        }
    }
    if (ownsPipelineLayout_ && sharedLayout_ != VK_NULL_HANDLE) {
        vkDestroyPipelineLayout(device, sharedLayout_, nullptr);
    }
    sharedLayout_ = VK_NULL_HANDLE;
    ownsPipelineLayout_ = true;
    count_ = 0U;
}

const PipelineResource* VkscPipelineLibrary::Find(const PipelineStateKey& key) const noexcept {
    for (uint32_t i = 0U; i < count_; ++i) {
        if (table_[i].occupied && table_[i].key == key) {
            return &table_[i].resource;
        }
    }
    return nullptr;
}

const PipelineResource* VkscPipelineLibrary::FindByMaterial(MaterialType material) const noexcept {
    const PipelineStateKey key{ material, BlendMode::Opaque };
    return Find(key);
}
