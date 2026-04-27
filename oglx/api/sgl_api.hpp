#pragma once

#include "oglx/api/sgl_types.hpp"

// 说明：本头文件仅定义对外 API 契约（函数签名）。
// 实现位于 oglx/api/sgl_api.cpp（转发）与 oglx/core/OglxSglContext.cpp 等模块。

class sglContext;
struct sgl_parameters;

// guide Commands List：sglInit 首参名；与桌面研究路径 `sglContext` 为同一实现类型（指针 ABI 一致）。
using sgl_type_statemachine = sglContext;

extern "C" {

// 初始化 / 上下文（桌面验证等扩展与 Impl 同库；交付口径见 docs/superpowers）
sglContext* sglCreateContext(void);
void sglDestroyContext(sglContext* par_s_context);
/// guide 常为 `const sgl_parameters*`；本实现在 Init 成功时回写 `ul_screen_*`，故保留可写指针以便宿主查询。
SGLbool sglInit(sgl_type_statemachine* par_s_state, sgl_parameters* par_p_parameters);
void sglSetCurrentContext(sglContext* par_s_context);
sglContext* sglGetCurrentContext(void);
const char* sglGetVersion(void);
void sglReset(void);
void sglResetOpenGLSettings(SGLulong par_ul_settings);
void sglReset_es2(void);
void sglReset_sc2(void);
void sglTerminate(void);
void sglDraw(void);
void sglColorPointerf(const sgl_color* par_paf_color_table, SGLulong par_ul_number_of_entries);
void sglLineWidthPointerf(const sgl_line_width* par_paf_line_width_table, SGLulong par_ul_number_of_entries);
void sglLineStipplePointer(const sgl_linestipple* par_pab_line_stipple_table, SGLulong par_ul_number_of_entries);
void sglSetRenderMode(SGLbyte par_b_mode);
/// guide：无透明 / 有透明两路内部格式（Vulkan 路径当前仅记录寄存；未用字段见实现侧注释）
void sglSetTextureInternalFormat(SGLlong par_l_internal_format_opaque, SGLlong par_l_internal_format_transparent);

// Appearance / Modes（当前工程已实现一部分）
void sglIndexColori(unsigned int par_l_index);
void sglIndexHaloColori(SGLint par_l_index);
void sglTransparency8(SGLfloat par_l_alpha);
void sglIndexLineWidthi(SGLint par_l_index);
void sglIndexLineStipplei(SGLint par_l_index);
void sglEnable(RenderState par_b_cap);
void sglDisable(RenderState par_b_cap);
void sglSetLineCaps(bool par_l_type);
void sglBindTexture(SGLuint par_ui_texture);
void sglFormatGradient(SGLuint par_ui_gradient, SGLubyte par_b_mode);
void sglFormatTexture(SGLubyte par_b_mode);
void sglGradientTexture(SGLuint par_ui_gradient, const SGLubyte* par_pub_gradient_buffer);
/// guide：纹理号、像素格式、尺寸、像素、`par_b_texture_application_mode`；Vulkan 路径对格式/模式作记录性接收，上传仍以 RGBA8 主机像素为主。
void sglTexImage2Dubv(SGLulong par_ul_texture_number, SGLbyte par_b_format, SGLulong par_ul_width, SGLulong par_ul_height,
                      const SGLubyte* par_pub_pixels, SGLbyte par_b_texture_application_mode);
void sglCompressedTexImage2D(SGLulong par_ul_texture_id, SGLulong par_ul_width, SGLulong par_ul_height,
                              SGLulong par_ul_format, SGLulong par_ul_size,
                              const SGLubyte* par_pub_data,
                              SGLbyte par_b_texture_application_mode);
void sglIndexFonti(SGLint par_l_index);
void sglIndexFontLineWidthi(SGLint par_l_index);
void sglIndexGradienti(SGLint par_l_index);
void sglSetTextAlignment(SGLlong par_l_horizontal, SGLlong par_l_vertical);
void sglSetCharsetEncoding(SGLbyte par_b_charset);

// Text 家族（对应 guide §3）
SGLfloat sglGetFontValue(SGLlong par_l_font_index, SGLlong par_l_attribute);
void sglGetStringBounds(const SGLbyte* par_pb_str,
                        SGLfloat* par_pf_x1, SGLfloat* par_pf_y1,
                        SGLfloat* par_pf_x2, SGLfloat* par_pf_y2);
void sglGetLongBounds(SGLlong par_l_value, SGLlong par_l_nb_digits,
                      SGLfloat* par_pf_x1, SGLfloat* par_pf_y1,
                      SGLfloat* par_pf_x2, SGLfloat* par_pf_y2);
void sglGetFloatBounds(SGLfloat par_f_value, SGLlong par_l_nb_int_digits,
                       SGLlong par_l_nb_frac_digits, SGLlong par_l_format,
                       SGLfloat* par_pf_x1, SGLfloat* par_pf_y1,
                       SGLfloat* par_pf_x2, SGLfloat* par_pf_y2);

// Primitives
void sglBegin(GraphicType par_b_mode);
void sglEnd(void);
void sglVertex2f(SGLfloat par_f_x, SGLfloat par_f_y);
void sglTexVertex4f(SGLfloat par_f_x, SGLfloat par_f_y, SGLfloat par_f_u, SGLfloat par_f_v);
/// 预烘焙字图集文本（R8 atlas + 网格 UV；无 FreeType）
void sglDrawString8(const SGLbyte* par_pb_str, SGLfloat par_f_x, SGLfloat par_f_y);

// Path（当前工程已实现一部分）
void sglBeginPath(SGLubyte par_b_mode);
void sglEndPath(void);
void sglClosePath(void);
void sglMoveTo(SGLfloat par_f_x, SGLfloat par_f_y);
void sglLineTo(SGLfloat par_f_x, SGLfloat par_f_y);
void sglCubicBezier(SGLfloat par_f_x1, SGLfloat par_f_y1, SGLfloat par_f_x2, SGLfloat par_f_y2, SGLfloat par_f_x, SGLfloat par_f_y);
void sglCubicBezierBounds(
    SGLfloat par_f_prev_x, SGLfloat par_f_prev_y,
    SGLfloat par_f_x1, SGLfloat par_f_y1,
    SGLfloat par_f_x2, SGLfloat par_f_y2,
    SGLfloat par_f_x, SGLfloat par_f_y,
    SGLfloat* par_pf_x1, SGLfloat* par_pf_y1,
    SGLfloat* par_pf_x2, SGLfloat* par_pf_y2);
void sglHorizontalLineTo(SGLfloat par_f_x);
void sglVerticalLineTo(SGLfloat par_f_y);
void sglQuadraticBezier(SGLfloat par_f_x1, SGLfloat par_f_y1, SGLfloat par_f_x, SGLfloat par_f_y);
void sglQuadraticBezierBounds(
    SGLfloat par_f_prev_x, SGLfloat par_f_prev_y,
    SGLfloat par_f_x1, SGLfloat par_f_y1,
    SGLfloat par_f_x, SGLfloat par_f_y,
    SGLfloat* par_pf_x1, SGLfloat* par_pf_y1,
    SGLfloat* par_pf_x2, SGLfloat* par_pf_y2);
void sglSmoothCubicBezier(SGLfloat par_f_x2, SGLfloat par_f_y2, SGLfloat par_f_x, SGLfloat par_f_y);
void sglSmoothCubicBezierBounds(
    SGLfloat par_f_prev_x, SGLfloat par_f_prev_y,
    SGLfloat par_f_prev_control_x, SGLfloat par_f_prev_control_y,
    SGLfloat par_f_x2, SGLfloat par_f_y2,
    SGLfloat par_f_x, SGLfloat par_f_y,
    SGLfloat* par_pf_x1, SGLfloat* par_pf_y1,
    SGLfloat* par_pf_x2, SGLfloat* par_pf_y2);
void sglSmoothQuadraticBezier(SGLfloat par_f_x, SGLfloat par_f_y);
void sglSmoothQuadraticBezierBounds(
    SGLfloat par_f_prev_x, SGLfloat par_f_prev_y,
    SGLfloat par_f_prev_control_x, SGLfloat par_f_prev_control_y,
    SGLfloat par_f_x, SGLfloat par_f_y,
    SGLfloat* par_pf_x1, SGLfloat* par_pf_y1,
    SGLfloat* par_pf_x2, SGLfloat* par_pf_y2);
void sglEllipticalArc(
    SGLfloat par_f_rx, SGLfloat par_f_ry, SGLfloat par_f_x_axis_rotation,
    SGLubyte par_b_large_arc_flag, SGLubyte par_b_sweep_flag,
    SGLfloat par_f_x, SGLfloat par_f_y);
void sglEllipticalArcBounds(
    SGLfloat par_f_prev_x, SGLfloat par_f_prev_y,
    SGLfloat par_f_rx, SGLfloat par_f_ry, SGLfloat par_f_x_axis_rotation,
    SGLubyte par_b_large_arc_flag, SGLubyte par_b_sweep_flag,
    SGLfloat par_f_x, SGLfloat par_f_y,
    SGLfloat* par_pf_x1, SGLfloat* par_pf_y1,
    SGLfloat* par_pf_x2, SGLfloat* par_pf_y2);

// Transformation（按接口指南保留签名；实现后续迁移）
void sglViewport(SGLint par_l_x, SGLint par_l_y, SGLint par_l_width, SGLint par_l_height);
void sglOrtho(SGLfloat par_f_left, SGLfloat par_f_right, SGLfloat par_f_bottom, SGLfloat par_f_top);
void sglLoadIdentity(void);
void sglPushMatrix(void);
void sglPopMatrix(void);
void sglTranslatef(SGLfloat par_f_x, SGLfloat par_f_y);
void sglScalef(SGLfloat par_f_x, SGLfloat par_f_y);
void sglRotatef(SGLfloat par_f_angle);
void sglMatrixtf(const SGLfloat par_pf_matrix[3][3]);
void sglPushMatrixAndTranslate(SGLfloat par_f_x, SGLfloat par_f_y);
void sglPopMatrixAndTranslate(void);
void sglConvertPointToPixel(SGLfloat par_f_x, SGLfloat par_f_y, SGLfloat* par_pf_pixel_x, SGLfloat* par_pf_pixel_y);
void sglConvertPixelToPoint(SGLfloat par_f_x, SGLfloat par_f_y, SGLfloat* par_pf_user_x, SGLfloat* par_pf_user_y);
void sglConvertPointToScreen(SGLfloat par_f_x, SGLfloat par_f_y, SGLfloat* par_pf_screen_x, SGLfloat* par_pf_screen_y);
void sglConvertScreenToPoint(SGLfloat par_f_x, SGLfloat par_f_y, SGLfloat* par_pf_user_x, SGLfloat* par_pf_user_y);

// Clipping / masks / scissors
void sglBeginMaskDefinition(SGLulong par_ul_mask_id);
void sglEndMaskDefinition(void);
void sglClipPlane(SGLulong par_ul_mask_id, SGLfloat par_f_x, SGLfloat par_f_y, SGLfloat par_f_angle);
void sglClipBox(SGLulong par_ul_mask_id, SGLfloat par_f_x1, SGLfloat par_f_y1, SGLfloat par_f_x2, SGLfloat par_f_y2);
void sglBeginScissor(SGLfloat par_f_x1, SGLfloat par_f_y1, SGLfloat par_f_x2, SGLfloat par_f_y2);
void sglEndScissor(void);
bool sglPointIsInsideScissors(SGLfloat par_f_x, SGLfloat par_f_y);
bool sglRectangleIntersectsScissors(SGLfloat par_f_x1, SGLfloat par_f_y1, SGLfloat par_f_x2, SGLfloat par_f_y2);
SGLulong sglAllocateMaskID(SGLulong par_ul_mask_kind);
void sglFreeMaskID(SGLulong par_ul_mask_id);
void sglSetActiveMasks(SGLulong par_ul_masks);
SGLulong sglGetActiveMasks(void);
void sglContinueStencil(SGLbool par_b_continue_stencil);

// Error management（严格契约）
SGLbyte sglGetErrors(SGLulong* par_pul_error_buffer, SGLulong* par_pul_error_number);
void sglClearErrors(void);

// Active area / hit-test utilities
bool sglCircleActiveAreaGetStatus(SGLfloat par_f_mouse_x, SGLfloat par_f_mouse_y, SGLfloat par_f_origin_x, SGLfloat par_f_origin_y, SGLfloat par_f_radius);
SGLfloat sglCircleActiveAreaGetAngle(SGLfloat par_f_mouse_x, SGLfloat par_f_mouse_y, SGLfloat par_f_origin_x, SGLfloat par_f_origin_y);
SGLfloat sglCircleActiveAreaGetRate(SGLfloat par_f_mouse_x, SGLfloat par_f_mouse_y, SGLfloat par_f_origin_x, SGLfloat par_f_origin_y, SGLfloat par_f_radius);
bool sglRectangleActiveAreaGetStatus(SGLfloat par_f_mouse_x, SGLfloat par_f_mouse_y, SGLfloat par_f_x1, SGLfloat par_f_y1, SGLfloat par_f_x2, SGLfloat par_f_y2);
SGLfloat sglRectangleActiveAreaGetWidthRate(SGLfloat par_f_mouse_x, SGLfloat par_f_mouse_y, SGLfloat par_f_x1, SGLfloat par_f_y1, SGLfloat par_f_x2, SGLfloat par_f_y2);
SGLfloat sglRectangleActiveAreaGetHeightRate(SGLfloat par_f_mouse_x, SGLfloat par_f_mouse_y, SGLfloat par_f_x1, SGLfloat par_f_y1, SGLfloat par_f_x2, SGLfloat par_f_y2);
bool sglShapeActiveAreaGetStatus(SGLfloat par_f_mouse_x, SGLfloat par_f_mouse_y, SGLulong par_ul_nb_points, const SGLfloat par_pf_points[][2]);
void sglRestoreStates(void);

// Static sequence / bitmap
void sglBeginStaticSequence(SGLulong par_ul_sequence_id);
void sglEndStaticSequence(void);
void sglCallStaticSequence(SGLulong par_ul_sequence_id);
void sglCreateStaticBitmap(SGLulong par_ul_bitmap_id, SGLfloat par_f_x1, SGLfloat par_f_y1, SGLfloat par_f_x2, SGLfloat par_f_y2);
void sglDrawStaticBitmap(SGLulong par_ul_bitmap_id);

// Numeric helpers
bool sgluFloatIsEqual(SGLfloat par_f_float_1, SGLfloat par_f_float_2);
SGLint sgluGetTableIndex(SGLint par_l_index, SGLint par_l_size);
SGLint sgluLongDiv(SGLint par_1_long_1, SGLint par_1_long_2);
SGLfloat sgluFloatDiv(SGLfloat par_f_float_1, SGLfloat par_f_float_2);
SGLdouble sgluDoubleDiv(SGLdouble par_d_double_1, SGLdouble par_d_double_2);
SGLfloat sgluModuloAngle(SGLfloat par_f_angle);

} // extern "C"

