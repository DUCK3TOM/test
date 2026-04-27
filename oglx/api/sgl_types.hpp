#pragma once

#include <cstdint>
#include <cstddef>
#include <cmath>

#include <glm/glm.hpp>

// ============================================================
// OGLX/SGL 基础数值类型 (对应 InterfaceGuide 第 2 章)
// ============================================================
using SGLbool   = std::uint8_t;
using SGLbyte   = std::int8_t;
using SGLubyte  = std::uint8_t;
using SGLshort  = std::int16_t;
using SGLushort = std::uint16_t;
using SGLint    = std::int32_t;
using SGLuint   = std::uint32_t;
using SGLlong   = std::int32_t;
using SGLulong  = std::uint32_t;
using SGLfloat  = float;
using SGLdouble = double;

// sglGetErrors 返回码
constexpr SGLbyte SGL_NO_ERROR           = 0;
constexpr SGLbyte SGL_ERROR_STACK_UNDERFLOW = 1;
constexpr SGLbyte SGL_ERROR_STACK_OVERFLOW  = 2;

// 容量上限常量
constexpr SGLulong SGL_ERROR_MAX         = 32U;
constexpr SGLulong SGL_MAX_STACK         = 32U;
constexpr SGLulong SGL_MAX_SCISSORS      = 16U;
constexpr SGLulong SGL_MAX_STATIC_TEXTURE = 1024U;
constexpr SGLulong SGL_MAX_CLIP_PLANES   = 6U;
constexpr SGLulong SGL_MAX_STIPPLES_LENGTH = 6U;

/// guide Commands List 用例字面（掩码分配类型；当前实现不区分，仅保持符号与文档一致）
constexpr SGLulong SGL_TYPE_STENCIL = 0U;

// 纹理尺寸限制
constexpr SGLulong SGL_TEXTURE_MIN_WIDTH  = 64U;
constexpr SGLulong SGL_TEXTURE_MIN_HEIGHT = 64U;
constexpr SGLulong SGL_TEXTURE_MAX_WIDTH  = 1024U;
constexpr SGLulong SGL_TEXTURE_MAX_HEIGHT = 1024U;
constexpr SGLulong SGL_MAX_VERTEX_ARRAY_SIZE = 4096U;

// 阶段8：帧工作集高水位快照（与 `sglContext::BudgetSnapshot` 字段一一对应，无堆分配）
struct sgl_budget_peak {
    SGLulong peak_frame_vertices   = 0U;
    SGLulong peak_frame_indices    = 0U;
    SGLulong peak_frame_objects    = 0U;
    SGLulong peak_render_objects   = 0U;
    SGLulong peak_raw_vertices     = 0U;
    SGLulong peak_raw_distances    = 0U;
    SGLulong peak_line_tasks       = 0U;
    SGLulong peak_temp_vertices    = 0U;
    SGLulong peak_font_scratch     = 0U;
};

// 数值精度常量
constexpr float SGL_MIN_F              = 1.0e-10f;
constexpr double SGL_MIN_D             = 1.0e-10;
constexpr float SGL_EPSILON_THRESHOLD  = 1.0e-6f;
constexpr float SGL_VALUE_MAX          = 3.402823466e+38f; // FLT_MAX

// 布尔值
constexpr SGLbool SGL_FALSE = 0U;
constexpr SGLbool SGL_TRUE  = 1U;

// Alpha 最大值 (透明度接口使用 0-255)
constexpr SGLulong SGL_MAX_ALPHA_8 = 255U;

// ============================================================
// sglBegin 图元拓扑模式常量
// ============================================================
constexpr SGLbyte SGL_LINES          = 1;
constexpr SGLbyte SGL_LINE_STRIP     = 2;
constexpr SGLbyte SGL_LINE_LOOP      = 3;
constexpr SGLbyte SGL_POLYGON        = 5;
constexpr SGLbyte SGL_TRIANGLE_STRIP = 7;

// 遮罩图元模式
constexpr SGLubyte SGL_MASK1   = 1U;
constexpr SGLubyte SGL_MASK2   = 2U;
constexpr SGLubyte SGL_MASK4   = 4U;
constexpr SGLubyte SGL_MASK8   = 8U;
constexpr SGLubyte SGL_MASK16  = 16U;
constexpr SGLubyte SGL_MASK32  = 32U;
constexpr SGLubyte SGL_MASK64  = 64U;
constexpr SGLubyte SGL_MASK128 = 128U;

// ============================================================
// 渲染模式常量
// ============================================================
constexpr SGLbyte SGL_RAW_OPENGL_LINES = 0;
constexpr SGLbyte SGL_SMOOTH_LINES     = 1;
constexpr SGLbyte SGL_ROUNDED_CAPS     = 1;
constexpr SGLbyte SGL_STRAIGHT_CAPS    = 0;

// 圆弧/扇形模式
constexpr SGLubyte SGL_ARC_FILLED      = 0U;
constexpr SGLubyte SGL_ARC_CIRCLE_LINE = 1U;
constexpr SGLubyte SGL_ARC_OUTLINE     = 2U;

// 椭圆模式
constexpr SGLubyte SGL_ELLIPSE_FILLED  = 0U;
constexpr SGLubyte SGL_ELLIPSE_OUTLINE = 1U;

// 环形模式
constexpr SGLubyte SGL_CROWN_FILLED    = 0U;
constexpr SGLubyte SGL_CROWN_OUTLINE   = 1U;

// 路径填充/轮廓
constexpr SGLubyte SGL_OUTLINE = 0U;
constexpr SGLubyte SGL_FILL    = 1U;

// ============================================================
// sglEnable / sglDisable 功能开关常量
// ============================================================
constexpr SGLbyte SGL_POLYGON_SMOOTH     = 33;
constexpr SGLbyte SGL_LINE_HALOING       = 35;
constexpr SGLbyte SGL_TEXTURE_2D         = 56;
constexpr SGLbyte SGL_MODULATE           = 57;
constexpr SGLbyte SGL_TESSELLATION       = 58;
constexpr SGLbyte SGL_GRADIENT           = 59;
constexpr SGLbyte SGL_HALO_SAME_LEVEL    = 60;
constexpr SGLbyte SGL_TEXT_POS_ADJUSTMENT = 61;

// ============================================================
// 枚举：图元拓扑类型（内部使用，对应 sglBegin 参数）
// ============================================================
enum class GraphicType : SGLubyte {
    SGL_LINES          = 1,
    SGL_LINE_STRIP     = 2,
    SGL_LINE_LOOP      = 3,
    SGL_POLYGON        = 5,
    SGL_TRIANGLE_STRIP = 7,
    SGL_MASK1          = 8,   // 内部标识，不与上面常量冲突
    SGL_MASK2          = 9,
    SGL_MASK4          = 10,
    SGL_MASK8          = 11,
    SGL_MASK16         = 12,
    SGL_MASK32         = 13,
    SGL_MASK64         = 14,
    SGL_MASK128        = 15,
};

// ============================================================
// 枚举：渲染状态开关（对应 sglEnable/sglDisable 参数）
// ============================================================
enum class RenderState : SGLbyte {
    SGL_LINE_HALOING        = 35,
    SGL_POLYGON_SMOOTH      = 33,
    SGL_TEXTURE_2D          = 56,
    SGL_MODULATE            = 57,
    SGL_TESSELLATION        = 58,
    SGL_GRADIENT            = 59,
    SGL_HALO_SAME_LEVEL     = 60,
    SGL_TEXT_POS_ADJUSTMENT = 61,
};

// ============================================================
// 枚举：材质类型（Vulkan 管线选择键）
// ============================================================
enum class MaterialType : SGLuint {
    SOLID_COLOR  = 0U,
    TEXTURED     = 1U,
    GRADIENT     = 2U,
    UNIFIED_LINE = 3U,
    /// 预烘焙 R8 字图集 + UV 表，单通道纹理着色（无运行时矢量栅格化）
    FONT_ATLAS   = 4U,
};

// ============================================================
// 枚举：混合模式（Vulkan 管线选择键）
// ============================================================
enum class BlendMode : SGLuint {
    Opaque      = 0U,
    Transparent = 1U,
};

// ============================================================
// 结构体：颜色定义（对应 sgl_color，接口指南 §2.2）
// ============================================================
struct sgl_color final {
    SGLfloat f_red   = 0.0f;
    SGLfloat f_green = 0.0f;
    SGLfloat f_blue  = 0.0f;
    SGLfloat f_alpha = 1.0f;
};

// ============================================================
// 结构体：线宽定义（对应 sgl_line_width，接口指南 §2.2）
// ============================================================
struct sgl_line_width final {
    SGLfloat f_line_width  = 1.0f;
    SGLfloat f_color_width = 1.0f;
    SGLfloat f_halo_width  = 0.0f;
};

// ============================================================
// 结构体：线型定义（对应 sgl_linestipple，接口指南 §2.2）
// ============================================================
struct sgl_linestipple final {
    SGLbyte tb_length[SGL_MAX_STIPPLES_LENGTH]{};
    SGLbyte tb_on_off[SGL_MAX_STIPPLES_LENGTH]{};
    SGLbyte b_all_on  = 1;
    SGLbyte b_number  = 0;
};

// ============================================================
// 结构体：包围盒（对应 sgl_bounding_box，接口指南 §2.2）
// ============================================================
struct sgl_bounding_box final {
    SGLfloat f_min_x     = 0.0f;
    SGLfloat f_min_y     = 0.0f;
    SGLfloat f_max_x     = 0.0f;
    SGLfloat f_max_y     = 0.0f;
    SGLulong ul_nb_lines = 0U;
};

// ============================================================
// 结构体：数值格式（对应 sgl_numeric_format，接口指南 §2.2）
// ============================================================
struct sgl_numeric_format final {
    SGLlong l_integralPart   = 0;
    SGLlong l_fractionalPart = 0;
    SGLlong l_secondFontPos  = 0;
    SGLlong l_displaySign    = 0;
    SGLbyte b_separator      = 0;
    SGLbool b_leadingZeros   = 0U;
};

// ============================================================
// 结构体：纹理属性（对应 sgl_texture_attrib，接口指南 §2.2）
// ============================================================
struct sgl_texture_attrib final {
    SGLulong ui_texture                    = 0U;
    SGLbool  b_texture_specified_state     = 0U;
    SGLbyte  b_texture_format              = 0;
    SGLulong ul_textures_dimension[2]      = {0U, 0U};
    SGLulong b_textures_app_mode           = 0U;
};

// ============================================================
// 结构体：渐变属性（对应 sgl_gradient_attrib，接口指南 §2.2）
// ============================================================
struct sgl_gradient_attrib final {
    SGLulong ui_texture                = 0U;
    SGLulong ul_textures_dimension[2]  = {0U, 0U};
    SGLulong ul_dimension_power_2[2]   = {0U, 0U};
    SGLbool  b_texture_specified_state = 0U;
};

// ============================================================
// 结构体：初始化参数（对应 sgl_parameters，接口指南 §2.2）
// ============================================================
struct sgl_parameters final {
    SGLulong           ul_screen_width       = 800U;
    SGLulong           ul_screen_height      = 600U;
    SGLbyte*           pb_texture_buffer     = nullptr;
    SGLulong           ul_texture_max_width  = SGL_TEXTURE_MAX_WIDTH;
    SGLulong           ul_texture_max_height = SGL_TEXTURE_MAX_HEIGHT;
    sgl_texture_attrib* p_texture_attrib     = nullptr;
    SGLulong           ul_number_of_textures = 0U;
    sgl_gradient_attrib* p_gradient_attrib   = nullptr;
    SGLulong           ul_number_of_gradients = 0U;
    SGLulong           ul_binary_format      = 0U;
};

// ============================================================
// 桌面验证宿主：由 oglx_demo_host 实现具体行为，oglx_core 仅保存函数指针（无 GLFW 链接依赖）
// ============================================================
struct sgl_desktop_host_procs final {
    void* user = nullptr;
    int (*window_should_close)(void* user)     = nullptr;
    void (*poll_events)(void* user)            = nullptr;
    double (*get_time)(void* user)             = nullptr;
    void (*set_window_title)(void* user, const char* title) = nullptr;
};

// ============================================================
// 内部 GPU 数据结构（与着色器 SSBO 对齐，对应 ObjectData）
// ObjectData 对齐到 vec4 (16字节)倍数 -- 与 GLSL SSBO 布局严格对齐
// ============================================================
struct alignas(16) ObjectData final {
    glm::mat4 transform{1.0f};      // mat4  (64字节)
    glm::vec4 color{1.0f};          // vec4  (16字节)
    glm::vec4 haloColor{0.0f};      // vec4  (16字节)
    float     lineWidth      = 1.0f;  // float ( 4字节)
    uint32_t  stipplePattern = 0xFFFFU; // uint  ( 4字节)
    float     stippleFactor  = 0.0f;  // float ( 4字节)
    uint32_t  hasHalo        = 0U;    // uint  ( 4字节)
    uint32_t  hasRoundCaps   = 0U;    // uint  ( 4字节)
    float     totalLineLength = 0.0f; // float ( 4字节)
    float     padding1       = 0.0f;  // float ( 4字节)
    float     padding2       = 0.0f;  // float ( 4字节)
};                                    // 合计 128 字节

// ============================================================
// 顶点结构体（与 lineshader.vert / solidshader.vert 对齐）
// ============================================================
struct OglxVertex final {
    glm::vec2 pos{0.0f, 0.0f};  // location 0: vec2
    glm::vec2 texCoord{0.0f, 0.0f}; // location 1: vec2
    uint32_t  objectID      = 0U;   // location 2: uint
    float     segmentLength = 0.0f; // location 3: float
};

// ============================================================
// 管线状态键（AOT 管线查找用）
// ============================================================
struct PipelineStateKey final {
    MaterialType material  = MaterialType::SOLID_COLOR;
    BlendMode    blendMode = BlendMode::Opaque;

    bool operator==(const PipelineStateKey& o) const noexcept {
        return material == o.material && blendMode == o.blendMode;
    }
};

// ============================================================
// PipelineStateKey 哈希（可选：CPU 侧容器键；图形管线查找已改为 VkscPipelineLibrary 固定表）
// ============================================================
struct PipelineStateKeyHash final {
    std::size_t operator()(const PipelineStateKey& k) const noexcept {
        return (static_cast<std::size_t>(k.material) << 16U) ^
               static_cast<std::size_t>(k.blendMode);
    }
};

// ============================================================
// 与 VkRect2D 布局一致的 CPU 侧矩形（避免在 SGL 核心翻译单元依赖 vulkan.h）
// ============================================================
struct OglxRect2DPod final {
    struct {
        int32_t x = 0;
        int32_t y = 0;
    } offset{};
    struct {
        uint32_t width = 0;
        uint32_t height = 0;
    } extent{};
};

/// Vulkan VkFormat 常用值（与 vulkan_core.h 枚举数值一致，供无 Vulkan 头文件处使用）
constexpr uint32_t OGLX_VK_FORMAT_UNDEFINED = 0U;
constexpr uint32_t OGLX_VK_FORMAT_R8G8B8A8_SRGB = 43U;

// ============================================================
// 管线资源（主绘制管线 + 布局；句柄以 uintptr_t 存储，与 VkPipeline / VkPipelineLayout 指针宽一致）
// ============================================================
struct PipelineResource final {
    std::uintptr_t pipeline = 0U;
    std::uintptr_t layout = 0U;
};

// ============================================================
// 渲染对象描述符（一次 draw call 所需信息）
// ============================================================
struct RenderObject final {
    PipelineStateKey stateKey{}; // main.cpp 过渡期使用
    MaterialType material      = MaterialType::SOLID_COLOR;
    BlendMode    blendMode     = BlendMode::Opaque;
    uint32_t     indexCount    = 0U;
    uint32_t     firstIndex    = 0U;
    int32_t      vertexOffset  = 0;
    uint32_t     objectDataIndex = 0U;
};

// ============================================================
// 线段 Compute Shader 任务（与 lineshader.comp 对齐）
// ============================================================
struct LineComputeTask final {
    uint32_t rawVertexOffset    = 0U;
    uint32_t vertexCount        = 0U;
    uint32_t outputVertexOffset = 0U;
    uint32_t outputIndexOffset  = 0U;

    float    lineWidth          = 1.0f;
    uint32_t stipplePattern     = 0xFFFFU;
    float    stippleFactor      = 0.0f;
    uint32_t hasHalo            = 0U;

    uint32_t hasRoundCaps       = 0U;
    uint32_t isLoop             = 0U;
    uint32_t isLines            = 0U;
    float    totalLineLength    = 0.0f;

    uint32_t objectID           = 0U;
};

// ============================================================
// 内部线型模式（CPU 侧表格条目）
// ============================================================
struct LineStippleEntry final {
    uint16_t pattern = 0xFFFFU;
    float    factor  = 0.0f;
};

// ============================================================
// 文本对齐常量（对应 sglSetTextAlignment 参数）
// ============================================================
constexpr SGLlong SGL_ALIGN_LEFT   = 0;
constexpr SGLlong SGL_ALIGN_RIGHT  = 1;
constexpr SGLlong SGL_ALIGN_CENTER = 2;
constexpr SGLlong SGL_ALIGN_BOTTOM = 0;
constexpr SGLlong SGL_ALIGN_TOP    = 1;
constexpr SGLlong SGL_ALIGN_MIDDLE = 2;

// ============================================================
// 字符集编码常量（对应 sglSetCharsetEncoding 参数）
// ============================================================
constexpr SGLbyte SGL_CHARSET_ASCII = 0;
constexpr SGLbyte SGL_CHARSET_UTF8  = 1;
constexpr SGLbyte SGL_CHARSET_GBK   = 2;

// ============================================================
// 字体相关常量与类型（对应 guide §2 font table / §3 Text）
// ============================================================

// sglGetFontValue 查询键
constexpr SGLlong SGL_FONT_HEIGHT      = 0;  // 字体行高（em）
constexpr SGLlong SGL_FONT_ASCENT      = 1;  // 基线以上高度
constexpr SGLlong SGL_FONT_DESCENT     = 2;  // 基线以下深度
constexpr SGLlong SGL_FONT_MAX_WIDTH   = 3;  // 最大字符宽度
constexpr SGLlong SGL_FONT_LINE_SPACE  = 4;  // 行间距

// sgluWriteFloat 格式标志
constexpr SGLlong SGL_FORMAT_SIGN_ALWAYS = 1;  // 始终显示符号
constexpr SGLlong SGL_FORMAT_LEADING_ZERO = 2; // 前导零

// 文本区域换行模式
constexpr SGLubyte SGL_TEXTAREA_WORD_WRAP  = 0U;
constexpr SGLubyte SGL_TEXTAREA_CHAR_WRAP  = 1U;
constexpr SGLubyte SGL_TEXTAREA_NO_WRAP    = 2U;

// 富文本属性标志
constexpr SGLubyte SGL_RICH_ATTR_BOLD      = 0x01U;
constexpr SGLubyte SGL_RICH_ATTR_ITALIC    = 0x02U;
constexpr SGLubyte SGL_RICH_ATTR_UNDERLINE = 0x04U;

// 字体表最大条目数（DO-178C：静态分配）
constexpr uint32_t OGLX_MAX_FONT_ENTRIES   = 64U;
// 单字体最大字符数（ASCII + Latin-1 扩展）
constexpr uint32_t OGLX_MAX_FONT_GLYPHS    = 256U;
// 行分隔符最大数量
constexpr uint32_t OGLX_MAX_LINE_SEPARATORS  = 8U;
// 词分隔符最大数量
constexpr uint32_t OGLX_MAX_WORD_SEPARATORS  = 8U;
// 文本区域最大行数
constexpr uint32_t OGLX_MAX_TEXTAREA_LINES   = 256U;

// ============================================================
// 字形度量（对应 guide §2 character description）
// ============================================================
struct sgl_glyph_metrics final {
    SGLfloat advance  = 0.0f;   // 水平推进量（用户坐标）
    SGLfloat bearingX = 0.0f;   // 左侧承载量
    SGLfloat bearingY = 0.0f;   // 基线以上高度
    SGLfloat width    = 0.0f;   // 字形宽度
    SGLfloat height   = 0.0f;   // 字形高度
    // atlas UV（对应 R8 font atlas）
    SGLfloat u0 = 0.0f;
    SGLfloat v0 = 0.0f;
    SGLfloat u1 = 0.0f;
    SGLfloat v1 = 0.0f;
};

// ============================================================
// 字体条目（对应 guide §2 font table entry）
// ============================================================
struct sgl_font_entry final {
    SGLfloat em          = 24.0f;   // 字体 em 大小（用户坐标）
    SGLfloat ascent      = 18.0f;   // 基线以上
    SGLfloat descent     = 6.0f;    // 基线以下
    SGLfloat lineSpacing = 28.0f;   // 行间距
    SGLfloat charAspect  = 0.62f;   // 宽高比（charW = em * charAspect）
    bool     valid       = false;
    // 字形度量表（index = codepoint 0-255）
    sgl_glyph_metrics glyphs[OGLX_MAX_FONT_GLYPHS]{};
};

// ============================================================
// 富文本属性（对应 guide §3 sglSetDefaultRichTextAttributes）
// ============================================================
struct sgl_rich_text_attrib final {
    SGLint  colorIndex     = 0;
    SGLint  fontIndex      = 0;
    SGLint  lineWidthIndex = 0;
    SGLubyte flags         = 0U;  // SGL_RICH_ATTR_* 组合
};

// ============================================================
// 最大帧几何容量（DO-178C：渲染循环零动态分配）
// ============================================================
constexpr uint32_t OGLX_MAX_VERTICES         = 65536U;
constexpr uint32_t OGLX_MAX_INDICES          = 131072U;
constexpr uint32_t OGLX_MAX_OBJECTS_PER_FRAME = 16384U;
constexpr uint32_t OGLX_MAX_RAW_VERTICES     = 65536U;
constexpr uint32_t OGLX_MAX_LINE_TASKS       = 16384U;
constexpr uint32_t OGLX_MAX_FRAMES_IN_FLIGHT = 3U;
constexpr uint32_t OGLX_MAX_TEMP_VERTICES    = 4096U;
constexpr uint32_t OGLX_MAX_SUBPATHS         = 64U;
constexpr uint32_t OGLX_MAX_SUBPATH_VERTS    = 1024U;
