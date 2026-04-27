#pragma once

// OglxApiBridge.hpp
//
// 内部桥接头文件：声明所有 *Impl 函数，供 oglx/api/sgl_api.cpp 调用。
// 实现位于 oglx/core/OglxSglContext.cpp（及关联模块）。
// 阶段2：除创建/绑定/销毁/Init/当前上下文查询外，Impl 首参均为显式 sglContext*。

#include <memory>

#include "oglx/api/sgl_types.hpp"
#include "oglx/platform/DesktopWindowHandle.hpp"

// 前向声明 sglContext（定义于 oglx/core/OglxSglContext.cpp）
class sglContext;

// ============================================================
// Impl 函数声明（实现见 OglxSglContext.cpp）
// ============================================================
bool sglInitImpl(sglContext* par_s_context, sgl_parameters* par_p_parameters); // sglContext 即 sgl_type_statemachine
sglContext* sglCreateContextImpl(void);
void sglDestroyContextImpl(sglContext* par_s_context);
void sglResetImpl(sglContext* ctx);
void sglTerminateImpl(sglContext* ctx);
void sglDrawImpl(sglContext* ctx);
void sglClearErrorsImpl(sglContext* ctx);
std::uint8_t sglGetErrorsImpl(sglContext* ctx, std::uint32_t* par_pul_error_buffer,
                               std::uint32_t* par_pul_error_number);
void sglIndexColoriImpl(sglContext* ctx, unsigned int par_l_index);
void sglIndexHaloColoriImpl(sglContext* ctx, std::int32_t par_l_index);
void sglTransparency8Impl(sglContext* ctx, float par_l_alpha);
void sglBeginImpl(sglContext* ctx, GraphicType par_b_mode);
void sglEndImpl(sglContext* ctx);
void sglVertex2fImpl(sglContext* ctx, float par_f_x, float par_f_y);
void sglIndexLineWidthiImpl(sglContext* ctx, std::int32_t par_l_index);
void sglIndexLineStippleiImpl(sglContext* ctx, std::int32_t par_l_index);
void sglEnableImpl(sglContext* ctx, RenderState par_b_cap);
void sglDisableImpl(sglContext* ctx, RenderState par_b_cap);
void sglSetLineCapsImpl(sglContext* ctx, bool par_l_type);
void sglTexVertex4fImpl(sglContext* ctx, float par_f_x, float par_f_y, float par_f_u, float par_f_v);
void sglDrawString8Impl(sglContext* ctx, const SGLbyte* par_pb_str, float par_f_x, float par_f_y);
void sgluArcSegmentImpl(sglContext* ctx, bool par_b_clockwise, float par_f_angle);
void sglGetArcSegmentBoundsImpl(sglContext* ctx, bool par_b_clockwise, float par_f_angle,
    float par_f_x1, float par_f_y1, float par_f_x2, float par_f_y2,
    float* par_pf_x1, float* par_pf_y1, float* par_pf_x2, float* par_pf_y2);
void sgluArcSector2fImpl(sglContext* ctx, float par_f_centerx, float par_f_centery, float par_f_radius,
    float par_f_start_angle, float par_f_end_angle,
    bool par_b_clockwise, std::uint8_t par_b_mode);
void sgluArcEllipse2fImpl(sglContext* ctx, float par_f_centerx, float par_f_centery,
    float par_f_x_radius, float par_f_y_radius,
    float par_f_start_angle, float par_f_end_angle,
    bool par_b_clockwise, std::uint8_t par_b_mode);
void sgluCrown2fImpl(sglContext* ctx, float par_f_centerx, float par_f_centery,
    float par_f_radius, float par_f_thickness,
    float par_f_start_angle, float par_f_end_angle,
    bool par_b_clockwise, std::uint8_t par_b_crown_value);
void sglBeginPathImpl(sglContext* ctx, std::uint8_t par_b_mode);
void sglEndPathImpl(sglContext* ctx);
void sglClosePathImpl(sglContext* ctx);
void sglMoveToImpl(sglContext* ctx, float par_f_x, float par_f_y);
void sglLineToImpl(sglContext* ctx, float par_f_x, float par_f_y);
void sglCubicBezierImpl(sglContext* ctx, float par_f_x1, float par_f_y1,
    float par_f_x2, float par_f_y2, float par_f_x, float par_f_y);
void sglCubicBezierBoundsImpl(sglContext* ctx, float par_f_prev_x, float par_f_prev_y,
    float par_f_x1, float par_f_y1, float par_f_x2, float par_f_y2,
    float par_f_x, float par_f_y,
    float* par_pf_x1, float* par_pf_y1, float* par_pf_x2, float* par_pf_y2);
void sglHorizontalLineToImpl(sglContext* ctx, float par_f_x);
void sglVerticalLineToImpl(sglContext* ctx, float par_f_y);
void sglQuadraticBezierImpl(sglContext* ctx, float par_f_x1, float par_f_y1,
    float par_f_x, float par_f_y);
void sglQuadraticBezierBoundsImpl(sglContext* ctx, float par_f_prev_x, float par_f_prev_y,
    float par_f_x1, float par_f_y1, float par_f_x, float par_f_y,
    float* par_pf_x1, float* par_pf_y1, float* par_pf_x2, float* par_pf_y2);
void sglSmoothCubicBezierImpl(sglContext* ctx, float par_f_x2, float par_f_y2,
    float par_f_x, float par_f_y);
void sglSmoothCubicBezierBoundsImpl(sglContext* ctx, float par_f_prev_x, float par_f_prev_y,
    float par_f_prev_control_x, float par_f_prev_control_y,
    float par_f_x2, float par_f_y2, float par_f_x, float par_f_y,
    float* par_pf_x1, float* par_pf_y1, float* par_pf_x2, float* par_pf_y2);
void sglSmoothQuadraticBezierImpl(sglContext* ctx, float par_f_x, float par_f_y);
void sglSmoothQuadraticBezierBoundsImpl(sglContext* ctx, float par_f_prev_x, float par_f_prev_y,
    float par_f_prev_control_x, float par_f_prev_control_y,
    float par_f_x, float par_f_y,
    float* par_pf_x1, float* par_pf_y1, float* par_pf_x2, float* par_pf_y2);
void sglEllipticalArcImpl(sglContext* ctx, float par_f_rx, float par_f_ry, float par_f_x_axis_rotation,
    std::uint8_t par_b_large_arc_flag, std::uint8_t par_b_sweep_flag,
    float par_f_x, float par_f_y);
void sglEllipticalArcBoundsImpl(sglContext* ctx, float par_f_prev_x, float par_f_prev_y,
    float par_f_rx, float par_f_ry, float par_f_x_axis_rotation,
    std::uint8_t par_b_large_arc_flag, std::uint8_t par_b_sweep_flag,
    float par_f_x, float par_f_y,
    float* par_pf_x1, float* par_pf_y1, float* par_pf_x2, float* par_pf_y2);
void sglOrthoImpl(sglContext* ctx, float par_f_left, float par_f_right,
    float par_f_bottom, float par_f_top);
void sglViewportImpl(sglContext* ctx, std::int32_t par_l_x, std::int32_t par_l_y,
    std::int32_t par_l_width, std::int32_t par_l_height);
void sglRotatefImpl(sglContext* ctx, float par_f_angle);
void sglTranslatefImpl(sglContext* ctx, float par_f_x, float par_f_y);
void sglScalefImpl(sglContext* ctx, float par_f_x, float par_f_y);
void sglMatrixtfImpl(sglContext* ctx, const float par_pf_matrix[3][3]);
void sglLoadIdentityImpl(sglContext* ctx);
void sglPushMatrixImpl(sglContext* ctx);
void sglPopMatrixImpl(sglContext* ctx);
void sglPushMatrixAndTranslateImpl(sglContext* ctx, float par_f_x, float par_f_y);
void sglPopMatrixAndTranslateImpl(sglContext* ctx);
void sglConvertPointToPixelImpl(sglContext* ctx, float par_f_x, float par_f_y,
    float* par_pf_pixel_x, float* par_pf_pixel_y);
void sglConvertPixelToPointImpl(sglContext* ctx, float par_f_x, float par_f_y,
    float* par_pf_user_x, float* par_pf_user_y);
void sglConvertPointToScreenImpl(sglContext* ctx, float par_f_x, float par_f_y,
    float* par_pf_screen_x, float* par_pf_screen_y);
void sglConvertScreenToPointImpl(sglContext* ctx, float par_f_x, float par_f_y,
    float* par_pf_user_x, float* par_pf_user_y);
bool sglCircleActiveAreaGetStatusImpl(sglContext* ctx, float par_f_mouse_x, float par_f_mouse_y,
    float par_f_origin_x, float par_f_origin_y, float par_f_radius);
float sglCircleActiveAreaGetAngleImpl(sglContext* ctx, float par_f_mouse_x, float par_f_mouse_y,
    float par_f_origin_x, float par_f_origin_y);
float sglCircleActiveAreaGetRateImpl(sglContext* ctx, float par_f_mouse_x, float par_f_mouse_y,
    float par_f_origin_x, float par_f_origin_y, float par_f_radius);
bool sglRectangleActiveAreaGetStatusImpl(sglContext* ctx, float par_f_mouse_x, float par_f_mouse_y,
    float par_f_x1, float par_f_y1, float par_f_x2, float par_f_y2);
float sglRectangleActiveAreaGetWidthRateImpl(sglContext* ctx, float par_f_mouse_x, float par_f_mouse_y,
    float par_f_x1, float par_f_y1, float par_f_x2, float par_f_y2);
float sglRectangleActiveAreaGetHeightRateImpl(sglContext* ctx, float par_f_mouse_x, float par_f_mouse_y,
    float par_f_x1, float par_f_y1, float par_f_x2, float par_f_y2);
bool sglShapeActiveAreaGetStatusImpl(sglContext* ctx, float par_f_mouse_x, float par_f_mouse_y,
    std::uint32_t par_ul_nb_points, const float par_pf_points[][2]);
void sglRestoreStatesImpl(sglContext* ctx);
bool sgluFloatIsEqualImpl(sglContext* ctx, float par_f_float_1, float par_f_float_2);
std::int32_t sgluGetTableIndexImpl(sglContext* ctx, std::int32_t par_l_index, std::int32_t par_l_size);
std::int32_t sgluLongDivImpl(sglContext* ctx, std::int32_t par_1_long_1, std::int32_t par_1_long_2);
float sgluFloatDivImpl(sglContext* ctx, float par_f_float_1, float par_f_float_2);
double sgluDoubleDivImpl(sglContext* ctx, double par_d_double_1, double par_d_double_2);
float sgluModuloAngleImpl(sglContext* ctx, float par_f_angle);

// Phase 4 extended API bridge declarations
void sglSetCurrentContextImpl(sglContext* par_s_context);
sglContext* sglGetCurrentContextImpl(void);
const char* sglGetVersionImpl(void);
void sglResetOpenGLSettingsImpl(sglContext* ctx);
void sglReset_es2Impl(sglContext* ctx);
void sglReset_sc2Impl(sglContext* ctx);
void sglColorPointerfImpl(sglContext* ctx, const sgl_color* par_paf_color_table, std::uint32_t par_ul_number_of_entries);
void sglLineWidthPointerfImpl(sglContext* ctx, const sgl_line_width* par_paf_line_width_table, std::uint32_t par_ul_number_of_entries);
void sglLineStipplePointerImpl(sglContext* ctx, const sgl_linestipple* par_pab_line_stipple_table, std::uint32_t par_ul_number_of_entries);
void sglSetRenderModeImpl(sglContext* ctx, std::int8_t par_b_mode);
void sglSetTextureInternalFormatImpl(sglContext* ctx, SGLlong par_l_internal_format_opaque,
                                     SGLlong par_l_internal_format_transparent);
void sglBindTextureImpl(sglContext* ctx, std::uint32_t par_ui_texture);
void sglFormatGradientImpl(sglContext* ctx, std::uint32_t par_ui_gradient, std::uint8_t par_b_mode);
void sglFormatTextureImpl(sglContext* ctx, std::uint8_t par_b_mode);
void sglGradientTextureImpl(sglContext* ctx, std::uint32_t par_ui_gradient, const std::uint8_t* par_pub_gradient_buffer);
void sglTexImage2DubvImpl(sglContext* ctx, std::uint32_t par_ul_texture_id, std::int8_t par_b_format,
                          std::uint32_t par_ul_width, std::uint32_t par_ul_height,
                          const std::uint8_t* par_pub_pixels, std::int8_t par_b_texture_application_mode);
void sglCompressedTexImage2DImpl(sglContext* ctx, std::uint32_t par_ul_texture_id, std::uint32_t par_ul_width,
                                  std::uint32_t par_ul_height, std::uint32_t par_ul_format,
                                  std::uint32_t par_ul_size, const std::uint8_t* par_pub_data,
                                  std::int8_t par_b_texture_application_mode);
void sglIndexFontiImpl(sglContext* ctx, std::int32_t par_l_index);
void sglIndexFontLineWidthiImpl(sglContext* ctx, std::int32_t par_l_index);
void sglIndexGradientiImpl(sglContext* ctx, std::int32_t par_l_index);
void sglSetTextAlignmentImpl(sglContext* ctx, std::int32_t par_l_horizontal, std::int32_t par_l_vertical);
void sglSetCharsetEncodingImpl(sglContext* ctx, std::int8_t par_b_charset);
void sglBeginMaskDefinitionImpl(sglContext* ctx, std::uint32_t par_ul_mask_id);
void sglEndMaskDefinitionImpl(sglContext* ctx);
void sglClipPlaneImpl(sglContext* ctx, std::uint32_t par_ul_mask_id, float par_f_x, float par_f_y, float par_f_angle);
void sglClipBoxImpl(sglContext* ctx, std::uint32_t par_ul_mask_id, float par_f_x1, float par_f_y1, float par_f_x2, float par_f_y2);
void sglBeginScissorImpl(sglContext* ctx, float par_f_x1, float par_f_y1, float par_f_x2, float par_f_y2);
void sglEndScissorImpl(sglContext* ctx);
bool sglPointIsInsideScissorsImpl(sglContext* ctx, float par_f_x, float par_f_y);
bool sglRectangleIntersectsScissorsImpl(sglContext* ctx, float par_f_x1, float par_f_y1, float par_f_x2, float par_f_y2);
std::uint32_t sglAllocateMaskIDImpl(sglContext* ctx, SGLulong par_ul_mask_kind);
void sglFreeMaskIDImpl(sglContext* ctx, std::uint32_t par_ul_mask_id);
void sglSetActiveMasksImpl(sglContext* ctx, std::uint32_t par_ul_masks);
std::uint32_t sglGetActiveMasksImpl(sglContext* ctx);
void sglContinueStencilImpl(sglContext* ctx, bool par_b_continue_stencil);
void sglBeginStaticSequenceImpl(sglContext* ctx, std::uint32_t par_ul_sequence_id);
void sglEndStaticSequenceImpl(sglContext* ctx);
void sglCallStaticSequenceImpl(sglContext* ctx, std::uint32_t par_ul_sequence_id);
void sglCreateStaticBitmapImpl(sglContext* ctx, std::uint32_t par_ul_bitmap_id, float par_f_x1, float par_f_y1, float par_f_x2, float par_f_y2);
void sglDrawStaticBitmapImpl(sglContext* ctx, std::uint32_t par_ul_bitmap_id);

// Phase 5：Text 家族 Impl 声明
void sgluLoadFontsImpl(sglContext* ctx, const sgl_font_entry* par_p_font_table, std::uint32_t par_ul_count);
void sgluWriteLongImpl(sglContext* ctx, std::int32_t par_l_value, std::int32_t par_l_nb_digits,
                       float par_f_x, float par_f_y);
void sgluWriteFloatImpl(sglContext* ctx, float par_f_value, std::int32_t par_l_nb_int_digits,
                        std::int32_t par_l_nb_frac_digits, std::int32_t par_l_format,
                        float par_f_x, float par_f_y);
void sgluWriteTextImpl(sglContext* ctx, float par_f_x, float par_f_y,
                       const SGLbyte* par_pb_str, std::int32_t par_l_length);
void sgluWriteTextAreaImpl(sglContext* ctx, const SGLbyte* par_pb_str,
                           float par_f_x1, float par_f_y1,
                           float par_f_x2, float par_f_y2,
                           std::uint8_t par_b_wrap_mode);
void sgluWriteRichTextImpl(sglContext* ctx, const SGLbyte* par_pb_str, float par_f_x, float par_f_y,
                           const sgl_rich_text_attrib* par_p_attrib);
void sglGetStringBoundsImpl(sglContext* ctx, const SGLbyte* par_pb_str,
                            float* par_pf_x1, float* par_pf_y1,
                            float* par_pf_x2, float* par_pf_y2);
void sglGetLongBoundsImpl(sglContext* ctx, std::int32_t par_l_value, std::int32_t par_l_nb_digits,
                          float* par_pf_x1, float* par_pf_y1,
                          float* par_pf_x2, float* par_pf_y2);
void sglGetFloatBoundsImpl(sglContext* ctx, float par_f_value, std::int32_t par_l_nb_int_digits,
                           std::int32_t par_l_nb_frac_digits, std::int32_t par_l_format,
                           float* par_pf_x1, float* par_pf_y1,
                           float* par_pf_x2, float* par_pf_y2);
float sglGetFontValueImpl(sglContext* ctx, std::int32_t par_l_font_index, std::int32_t par_l_attribute);
void sglSetLineSeparatorsImpl(sglContext* ctx, SGLbyte* par_pb_separators, std::uint32_t par_ul_count);
void sglSetWordSeparatorsImpl(sglContext* ctx, const SGLbyte* par_pb_separators, std::uint32_t par_ul_count);
void sglSetDefaultRichTextAttributesImpl(sglContext* ctx, SGLlong par_l_foreground, SGLlong par_l_background,
                                          SGLlong par_l_font, SGLlong par_l_outline, SGLlong par_l_enable);

// 桌面宿主 / 演示观测入口见 oglx/platform/OglxHostDemoApi.hpp（实现于 OglxSglContext.cpp，非 sgl* 对外 ABI）
