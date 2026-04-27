#include <cstdint>
#include <memory>
#include "oglx/api/sgl_types.hpp"
#include "oglx/api/sgl_api.hpp"
#include "oglx/api/sglu_api.hpp"
#include "oglx/core/OglxApiBridge.hpp"

namespace {
inline sglContext* OglxCurrentCtx() noexcept {
    return sglGetCurrentContextImpl();
}
}

extern "C" {

sglContext* sglCreateContext(void) {
    return sglCreateContextImpl();
}

void sglDestroyContext(sglContext* par_s_context) {
    sglDestroyContextImpl(par_s_context);
}

SGLbool sglInit(sgl_type_statemachine* par_s_state, sgl_parameters* par_p_parameters) {
    return sglInitImpl(par_s_state, par_p_parameters) ? SGL_TRUE : SGL_FALSE;
}

void sglSetCurrentContext(sglContext* par_s_context) {
    sglSetCurrentContextImpl(par_s_context);
}

sglContext* sglGetCurrentContext(void) {
    return sglGetCurrentContextImpl();
}

const char* sglGetVersion(void) {
    return sglGetVersionImpl();
}

void sglReset(void) {
    sglResetImpl(OglxCurrentCtx());
}

void sglResetOpenGLSettings(SGLulong par_ul_settings) {
    (void)par_ul_settings;
    sglResetOpenGLSettingsImpl(OglxCurrentCtx());
}

void sglReset_es2(void) {
    sglReset_es2Impl(OglxCurrentCtx());
}

void sglReset_sc2(void) {
    sglReset_sc2Impl(OglxCurrentCtx());
}

void sglTerminate(void) {
    sglTerminateImpl(OglxCurrentCtx());
}

void sglDraw(void) {
    sglDrawImpl(OglxCurrentCtx());
}

void sglColorPointerf(const sgl_color* par_paf_color_table, SGLulong par_ul_number_of_entries) {
    sglColorPointerfImpl(OglxCurrentCtx(), par_paf_color_table, static_cast<std::uint32_t>(par_ul_number_of_entries));
}

void sglLineWidthPointerf(const sgl_line_width* par_paf_line_width_table, SGLulong par_ul_number_of_entries) {
    sglLineWidthPointerfImpl(OglxCurrentCtx(), par_paf_line_width_table, static_cast<std::uint32_t>(par_ul_number_of_entries));
}

void sglLineStipplePointer(const sgl_linestipple* par_pab_line_stipple_table, SGLulong par_ul_number_of_entries) {
    sglLineStipplePointerImpl(OglxCurrentCtx(), par_pab_line_stipple_table, static_cast<std::uint32_t>(par_ul_number_of_entries));
}

void sglSetRenderMode(SGLbyte par_b_mode) {
    sglSetRenderModeImpl(OglxCurrentCtx(), static_cast<std::int8_t>(par_b_mode));
}

void sglSetTextureInternalFormat(SGLlong par_l_internal_format_opaque, SGLlong par_l_internal_format_transparent) {
    sglSetTextureInternalFormatImpl(OglxCurrentCtx(), par_l_internal_format_opaque, par_l_internal_format_transparent);
}

void sglClearErrors(void) {
    sglClearErrorsImpl(OglxCurrentCtx());
}

SGLbyte sglGetErrors(SGLulong* par_pul_error_buffer, SGLulong* par_pul_error_number) {
    return static_cast<SGLbyte>(
        sglGetErrorsImpl(OglxCurrentCtx(), reinterpret_cast<std::uint32_t*>(par_pul_error_buffer),
                         reinterpret_cast<std::uint32_t*>(par_pul_error_number))
    );
}

void sglIndexColori(unsigned int par_l_index) {
    sglIndexColoriImpl(OglxCurrentCtx(), par_l_index);
}

void sglIndexHaloColori(std::int32_t par_l_index) {
    sglIndexHaloColoriImpl(OglxCurrentCtx(), par_l_index);
}

void sglTransparency8(float par_l_alpha) {
    sglTransparency8Impl(OglxCurrentCtx(), par_l_alpha);
}

void sglBegin(GraphicType par_b_mode) {
    sglBeginImpl(OglxCurrentCtx(), par_b_mode);
}

void sglEnd(void) {
    sglEndImpl(OglxCurrentCtx());
}

void sglVertex2f(float par_f_x, float par_f_y) {
    sglVertex2fImpl(OglxCurrentCtx(), par_f_x, par_f_y);
}

void sglIndexLineWidthi(std::int32_t par_l_index) {
    sglIndexLineWidthiImpl(OglxCurrentCtx(), par_l_index);
}

void sglIndexLineStipplei(std::int32_t par_l_index) {
    sglIndexLineStippleiImpl(OglxCurrentCtx(), par_l_index);
}

void sglEnable(RenderState par_b_cap) {
    sglEnableImpl(OglxCurrentCtx(), par_b_cap);
}

void sglDisable(RenderState par_b_cap) {
    sglDisableImpl(OglxCurrentCtx(), par_b_cap);
}

void sglSetLineCaps(bool par_l_type) {
    sglSetLineCapsImpl(OglxCurrentCtx(), par_l_type);
}

void sglBindTexture(SGLuint par_ui_texture) {
    sglBindTextureImpl(OglxCurrentCtx(), par_ui_texture);
}

void sglFormatGradient(SGLuint par_ui_gradient, SGLubyte par_b_mode) {
    sglFormatGradientImpl(OglxCurrentCtx(), par_ui_gradient, par_b_mode);
}

void sglFormatTexture(SGLubyte par_b_mode) {
    sglFormatTextureImpl(OglxCurrentCtx(), par_b_mode);
}

void sglGradientTexture(SGLuint par_ui_gradient, const SGLubyte* par_pub_gradient_buffer) {
    sglGradientTextureImpl(OglxCurrentCtx(), par_ui_gradient, par_pub_gradient_buffer);
}

void sglTexImage2Dubv(SGLulong par_ul_texture_number, SGLbyte par_b_format, SGLulong par_ul_width, SGLulong par_ul_height,
                      const SGLubyte* par_pub_pixels, SGLbyte par_b_texture_application_mode) {
    sglTexImage2DubvImpl(OglxCurrentCtx(), static_cast<std::uint32_t>(par_ul_texture_number),
                         static_cast<std::int8_t>(par_b_format),
                         static_cast<std::uint32_t>(par_ul_width),
                         static_cast<std::uint32_t>(par_ul_height),
                         par_pub_pixels,
                         static_cast<std::int8_t>(par_b_texture_application_mode));
}

void sglCompressedTexImage2D(SGLulong par_ul_texture_id, SGLulong par_ul_width, SGLulong par_ul_height,
                              SGLulong par_ul_format, SGLulong par_ul_size,
                              const SGLubyte* par_pub_data,
                              SGLbyte par_b_texture_application_mode) {
    sglCompressedTexImage2DImpl(OglxCurrentCtx(), static_cast<std::uint32_t>(par_ul_texture_id),
                                static_cast<std::uint32_t>(par_ul_width),
                                static_cast<std::uint32_t>(par_ul_height),
                                static_cast<std::uint32_t>(par_ul_format),
                                static_cast<std::uint32_t>(par_ul_size),
                                par_pub_data,
                                static_cast<std::int8_t>(par_b_texture_application_mode));
}

void sglIndexFonti(SGLint par_l_index) {
    sglIndexFontiImpl(OglxCurrentCtx(), par_l_index);
}

void sglIndexFontLineWidthi(SGLint par_l_index) {
    sglIndexFontLineWidthiImpl(OglxCurrentCtx(), par_l_index);
}

void sglIndexGradienti(SGLint par_l_index) {
    sglIndexGradientiImpl(OglxCurrentCtx(), par_l_index);
}

void sglSetTextAlignment(SGLlong par_l_horizontal, SGLlong par_l_vertical) {
    sglSetTextAlignmentImpl(OglxCurrentCtx(), par_l_horizontal, par_l_vertical);
}

void sglSetCharsetEncoding(SGLbyte par_b_charset) {
    sglSetCharsetEncodingImpl(OglxCurrentCtx(), static_cast<std::int8_t>(par_b_charset));
}

void sglTexVertex4f(float par_f_x, float par_f_y, float par_f_u, float par_f_v) {
    sglTexVertex4fImpl(OglxCurrentCtx(), par_f_x, par_f_y, par_f_u, par_f_v);
}

void sglDrawString8(const SGLbyte* par_pb_str, float par_f_x, float par_f_y) {
    sglDrawString8Impl(OglxCurrentCtx(), par_pb_str, par_f_x, par_f_y);
}

void sgluArcSegment(bool par_b_clockwise, float par_f_angle) {
    sgluArcSegmentImpl(OglxCurrentCtx(), par_b_clockwise, par_f_angle);
}

void sglGetArcSegmentBounds(bool par_b_clockwise, float par_f_angle,
    float par_f_x1, float par_f_y1, float par_f_x2, float par_f_y2,
    float* par_pf_x1, float* par_pf_y1, float* par_pf_x2, float* par_pf_y2) {
    sglGetArcSegmentBoundsImpl(OglxCurrentCtx(), par_b_clockwise, par_f_angle, par_f_x1, par_f_y1, par_f_x2, par_f_y2,
        par_pf_x1, par_pf_y1, par_pf_x2, par_pf_y2);
}

void sgluArcSector2f(float par_f_centerx, float par_f_centery, float par_f_radius,
    float par_f_start_angle, float par_f_end_angle, bool par_b_clockwise, std::uint8_t par_b_mode) {
    sgluArcSector2fImpl(OglxCurrentCtx(), par_f_centerx, par_f_centery, par_f_radius, par_f_start_angle, par_f_end_angle, par_b_clockwise, par_b_mode);
}

void sgluArcEllipse2f(float par_f_centerx, float par_f_centery,
    float par_f_x_radius, float par_f_y_radius, float par_f_start_angle, float par_f_end_angle,
    bool par_b_clockwise, std::uint8_t par_b_mode) {
    sgluArcEllipse2fImpl(OglxCurrentCtx(), par_f_centerx, par_f_centery, par_f_x_radius, par_f_y_radius, par_f_start_angle, par_f_end_angle, par_b_clockwise, par_b_mode);
}

void sgluCrown2f(float par_f_centerx, float par_f_centery, float par_f_radius, float par_f_thickness,
    float par_f_start_angle, float par_f_end_angle, bool par_b_clockwise, std::uint8_t par_b_crown_value) {
    sgluCrown2fImpl(OglxCurrentCtx(), par_f_centerx, par_f_centery, par_f_radius, par_f_thickness, par_f_start_angle, par_f_end_angle, par_b_clockwise, par_b_crown_value);
}

void sglBeginPath(std::uint8_t par_b_mode) {
    sglBeginPathImpl(OglxCurrentCtx(), par_b_mode);
}

void sglEndPath(void) {
    sglEndPathImpl(OglxCurrentCtx());
}

void sglClosePath(void) {
    sglClosePathImpl(OglxCurrentCtx());
}

void sglMoveTo(float par_f_x, float par_f_y) {
    sglMoveToImpl(OglxCurrentCtx(), par_f_x, par_f_y);
}

void sglLineTo(float par_f_x, float par_f_y) {
    sglLineToImpl(OglxCurrentCtx(), par_f_x, par_f_y);
}

void sglCubicBezier(float par_f_x1, float par_f_y1, float par_f_x2, float par_f_y2, float par_f_x, float par_f_y) {
    sglCubicBezierImpl(OglxCurrentCtx(), par_f_x1, par_f_y1, par_f_x2, par_f_y2, par_f_x, par_f_y);
}

void sglCubicBezierBounds(float par_f_prev_x, float par_f_prev_y,
    float par_f_x1, float par_f_y1, float par_f_x2, float par_f_y2, float par_f_x, float par_f_y,
    float* par_pf_x1, float* par_pf_y1, float* par_pf_x2, float* par_pf_y2) {
    sglCubicBezierBoundsImpl(OglxCurrentCtx(), par_f_prev_x, par_f_prev_y, par_f_x1, par_f_y1, par_f_x2, par_f_y2, par_f_x, par_f_y,
        par_pf_x1, par_pf_y1, par_pf_x2, par_pf_y2);
}

void sglHorizontalLineTo(float par_f_x) {
    sglHorizontalLineToImpl(OglxCurrentCtx(), par_f_x);
}

void sglVerticalLineTo(float par_f_y) {
    sglVerticalLineToImpl(OglxCurrentCtx(), par_f_y);
}

void sglQuadraticBezier(float par_f_x1, float par_f_y1, float par_f_x, float par_f_y) {
    sglQuadraticBezierImpl(OglxCurrentCtx(), par_f_x1, par_f_y1, par_f_x, par_f_y);
}

void sglQuadraticBezierBounds(float par_f_prev_x, float par_f_prev_y,
    float par_f_x1, float par_f_y1, float par_f_x, float par_f_y,
    float* par_pf_x1, float* par_pf_y1, float* par_pf_x2, float* par_pf_y2) {
    sglQuadraticBezierBoundsImpl(OglxCurrentCtx(), par_f_prev_x, par_f_prev_y, par_f_x1, par_f_y1, par_f_x, par_f_y,
        par_pf_x1, par_pf_y1, par_pf_x2, par_pf_y2);
}

void sglSmoothCubicBezier(float par_f_x2, float par_f_y2, float par_f_x, float par_f_y) {
    sglSmoothCubicBezierImpl(OglxCurrentCtx(), par_f_x2, par_f_y2, par_f_x, par_f_y);
}

void sglSmoothCubicBezierBounds(float par_f_prev_x, float par_f_prev_y,
    float par_f_prev_control_x, float par_f_prev_control_y,
    float par_f_x2, float par_f_y2, float par_f_x, float par_f_y,
    float* par_pf_x1, float* par_pf_y1, float* par_pf_x2, float* par_pf_y2) {
    sglSmoothCubicBezierBoundsImpl(OglxCurrentCtx(), par_f_prev_x, par_f_prev_y, par_f_prev_control_x, par_f_prev_control_y,
        par_f_x2, par_f_y2, par_f_x, par_f_y, par_pf_x1, par_pf_y1, par_pf_x2, par_pf_y2);
}

void sglSmoothQuadraticBezier(float par_f_x, float par_f_y) {
    sglSmoothQuadraticBezierImpl(OglxCurrentCtx(), par_f_x, par_f_y);
}

void sglSmoothQuadraticBezierBounds(float par_f_prev_x, float par_f_prev_y,
    float par_f_prev_control_x, float par_f_prev_control_y,
    float par_f_x, float par_f_y,
    float* par_pf_x1, float* par_pf_y1, float* par_pf_x2, float* par_pf_y2) {
    sglSmoothQuadraticBezierBoundsImpl(OglxCurrentCtx(), par_f_prev_x, par_f_prev_y, par_f_prev_control_x, par_f_prev_control_y,
        par_f_x, par_f_y, par_pf_x1, par_pf_y1, par_pf_x2, par_pf_y2);
}

void sglEllipticalArc(float par_f_rx, float par_f_ry, float par_f_x_axis_rotation,
    std::uint8_t par_b_large_arc_flag, std::uint8_t par_b_sweep_flag,
    float par_f_x, float par_f_y) {
    sglEllipticalArcImpl(OglxCurrentCtx(), par_f_rx, par_f_ry, par_f_x_axis_rotation, par_b_large_arc_flag, par_b_sweep_flag, par_f_x, par_f_y);
}

void sglEllipticalArcBounds(float par_f_prev_x, float par_f_prev_y,
    float par_f_rx, float par_f_ry, float par_f_x_axis_rotation,
    std::uint8_t par_b_large_arc_flag, std::uint8_t par_b_sweep_flag,
    float par_f_x, float par_f_y,
    float* par_pf_x1, float* par_pf_y1, float* par_pf_x2, float* par_pf_y2) {
    sglEllipticalArcBoundsImpl(OglxCurrentCtx(), par_f_prev_x, par_f_prev_y, par_f_rx, par_f_ry, par_f_x_axis_rotation,
        par_b_large_arc_flag, par_b_sweep_flag, par_f_x, par_f_y, par_pf_x1, par_pf_y1, par_pf_x2, par_pf_y2);
}

void sglOrtho(float par_f_left, float par_f_right, float par_f_bottom, float par_f_top) {
    sglOrthoImpl(OglxCurrentCtx(), par_f_left, par_f_right, par_f_bottom, par_f_top);
}

void sglViewport(std::int32_t par_l_x, std::int32_t par_l_y, std::int32_t par_l_width, std::int32_t par_l_height) {
    sglViewportImpl(OglxCurrentCtx(), par_l_x, par_l_y, par_l_width, par_l_height);
}

void sglRotatef(float par_f_angle) {
    sglRotatefImpl(OglxCurrentCtx(), par_f_angle);
}

void sglTranslatef(float par_f_x, float par_f_y) {
    sglTranslatefImpl(OglxCurrentCtx(), par_f_x, par_f_y);
}

void sglScalef(float par_f_x, float par_f_y) {
    sglScalefImpl(OglxCurrentCtx(), par_f_x, par_f_y);
}

void sglMatrixtf(const float par_pf_matrix[3][3]) {
    sglMatrixtfImpl(OglxCurrentCtx(), par_pf_matrix);
}

void sglLoadIdentity(void) {
    sglLoadIdentityImpl(OglxCurrentCtx());
}

void sglPushMatrix(void) {
    sglPushMatrixImpl(OglxCurrentCtx());
}

void sglPopMatrix(void) {
    sglPopMatrixImpl(OglxCurrentCtx());
}

void sglPushMatrixAndTranslate(float par_f_x, float par_f_y) {
    sglPushMatrixAndTranslateImpl(OglxCurrentCtx(), par_f_x, par_f_y);
}

void sglPopMatrixAndTranslate(void) {
    sglPopMatrixAndTranslateImpl(OglxCurrentCtx());
}

void sglConvertPointToPixel(float par_f_x, float par_f_y, float* par_pf_pixel_x, float* par_pf_pixel_y) {
    sglConvertPointToPixelImpl(OglxCurrentCtx(), par_f_x, par_f_y, par_pf_pixel_x, par_pf_pixel_y);
}

void sglConvertPixelToPoint(float par_f_x, float par_f_y, float* par_pf_user_x, float* par_pf_user_y) {
    sglConvertPixelToPointImpl(OglxCurrentCtx(), par_f_x, par_f_y, par_pf_user_x, par_pf_user_y);
}

void sglConvertPointToScreen(float par_f_x, float par_f_y, float* par_pf_screen_x, float* par_pf_screen_y) {
    sglConvertPointToScreenImpl(OglxCurrentCtx(), par_f_x, par_f_y, par_pf_screen_x, par_pf_screen_y);
}

void sglConvertScreenToPoint(float par_f_x, float par_f_y, float* par_pf_user_x, float* par_pf_user_y) {
    sglConvertScreenToPointImpl(OglxCurrentCtx(), par_f_x, par_f_y, par_pf_user_x, par_pf_user_y);
}

void sglBeginMaskDefinition(SGLulong par_ul_mask_id) {
    sglBeginMaskDefinitionImpl(OglxCurrentCtx(), static_cast<std::uint32_t>(par_ul_mask_id));
}

void sglEndMaskDefinition(void) {
    sglEndMaskDefinitionImpl(OglxCurrentCtx());
}

void sglClipPlane(SGLulong par_ul_mask_id, SGLfloat par_f_x, SGLfloat par_f_y, SGLfloat par_f_angle) {
    sglClipPlaneImpl(OglxCurrentCtx(), static_cast<std::uint32_t>(par_ul_mask_id), par_f_x, par_f_y, par_f_angle);
}

void sglClipBox(SGLulong par_ul_mask_id, SGLfloat par_f_x1, SGLfloat par_f_y1, SGLfloat par_f_x2, SGLfloat par_f_y2) {
    sglClipBoxImpl(OglxCurrentCtx(), static_cast<std::uint32_t>(par_ul_mask_id), par_f_x1, par_f_y1, par_f_x2, par_f_y2);
}

void sglBeginScissor(SGLfloat par_f_x1, SGLfloat par_f_y1, SGLfloat par_f_x2, SGLfloat par_f_y2) {
    sglBeginScissorImpl(OglxCurrentCtx(), par_f_x1, par_f_y1, par_f_x2, par_f_y2);
}

void sglEndScissor(void) {
    sglEndScissorImpl(OglxCurrentCtx());
}

bool sglPointIsInsideScissors(SGLfloat par_f_x, SGLfloat par_f_y) {
    return sglPointIsInsideScissorsImpl(OglxCurrentCtx(), par_f_x, par_f_y);
}

bool sglRectangleIntersectsScissors(SGLfloat par_f_x1, SGLfloat par_f_y1, SGLfloat par_f_x2, SGLfloat par_f_y2) {
    return sglRectangleIntersectsScissorsImpl(OglxCurrentCtx(), par_f_x1, par_f_y1, par_f_x2, par_f_y2);
}

SGLulong sglAllocateMaskID(SGLulong par_ul_mask_kind) {
    return static_cast<SGLulong>(sglAllocateMaskIDImpl(OglxCurrentCtx(), par_ul_mask_kind));
}

void sglFreeMaskID(SGLulong par_ul_mask_id) {
    sglFreeMaskIDImpl(OglxCurrentCtx(), static_cast<std::uint32_t>(par_ul_mask_id));
}

void sglSetActiveMasks(SGLulong par_ul_masks) {
    sglSetActiveMasksImpl(OglxCurrentCtx(), static_cast<std::uint32_t>(par_ul_masks));
}

SGLulong sglGetActiveMasks(void) {
    return static_cast<SGLulong>(sglGetActiveMasksImpl(OglxCurrentCtx()));
}

void sglContinueStencil(SGLbool par_b_continue_stencil) {
    sglContinueStencilImpl(OglxCurrentCtx(), par_b_continue_stencil != 0U);
}

bool sglCircleActiveAreaGetStatus(float par_f_mouse_x, float par_f_mouse_y, float par_f_origin_x, float par_f_origin_y, float par_f_radius) {
    return sglCircleActiveAreaGetStatusImpl(OglxCurrentCtx(), par_f_mouse_x, par_f_mouse_y, par_f_origin_x, par_f_origin_y, par_f_radius);
}

float sglCircleActiveAreaGetAngle(float par_f_mouse_x, float par_f_mouse_y, float par_f_origin_x, float par_f_origin_y) {
    return sglCircleActiveAreaGetAngleImpl(OglxCurrentCtx(), par_f_mouse_x, par_f_mouse_y, par_f_origin_x, par_f_origin_y);
}

float sglCircleActiveAreaGetRate(float par_f_mouse_x, float par_f_mouse_y, float par_f_origin_x, float par_f_origin_y, float par_f_radius) {
    return sglCircleActiveAreaGetRateImpl(OglxCurrentCtx(), par_f_mouse_x, par_f_mouse_y, par_f_origin_x, par_f_origin_y, par_f_radius);
}

bool sglRectangleActiveAreaGetStatus(float par_f_mouse_x, float par_f_mouse_y, float par_f_x1, float par_f_y1, float par_f_x2, float par_f_y2) {
    return sglRectangleActiveAreaGetStatusImpl(OglxCurrentCtx(), par_f_mouse_x, par_f_mouse_y, par_f_x1, par_f_y1, par_f_x2, par_f_y2);
}

float sglRectangleActiveAreaGetWidthRate(float par_f_mouse_x, float par_f_mouse_y, float par_f_x1, float par_f_y1, float par_f_x2, float par_f_y2) {
    return sglRectangleActiveAreaGetWidthRateImpl(OglxCurrentCtx(), par_f_mouse_x, par_f_mouse_y, par_f_x1, par_f_y1, par_f_x2, par_f_y2);
}

float sglRectangleActiveAreaGetHeightRate(float par_f_mouse_x, float par_f_mouse_y, float par_f_x1, float par_f_y1, float par_f_x2, float par_f_y2) {
    return sglRectangleActiveAreaGetHeightRateImpl(OglxCurrentCtx(), par_f_mouse_x, par_f_mouse_y, par_f_x1, par_f_y1, par_f_x2, par_f_y2);
}

bool sglShapeActiveAreaGetStatus(float par_f_mouse_x, float par_f_mouse_y, std::uint32_t par_ul_nb_points, const float par_pf_points[][2]) {
    return sglShapeActiveAreaGetStatusImpl(OglxCurrentCtx(), par_f_mouse_x, par_f_mouse_y, par_ul_nb_points, par_pf_points);
}

void sglRestoreStates(void) {
    sglRestoreStatesImpl(OglxCurrentCtx());
}

void sglBeginStaticSequence(SGLulong par_ul_sequence_id) {
    sglBeginStaticSequenceImpl(OglxCurrentCtx(), static_cast<std::uint32_t>(par_ul_sequence_id));
}

void sglEndStaticSequence(void) {
    sglEndStaticSequenceImpl(OglxCurrentCtx());
}

void sglCallStaticSequence(SGLulong par_ul_sequence_id) {
    sglCallStaticSequenceImpl(OglxCurrentCtx(), static_cast<std::uint32_t>(par_ul_sequence_id));
}

void sglCreateStaticBitmap(SGLulong par_ul_bitmap_id, SGLfloat par_f_x1, SGLfloat par_f_y1, SGLfloat par_f_x2, SGLfloat par_f_y2) {
    sglCreateStaticBitmapImpl(OglxCurrentCtx(), static_cast<std::uint32_t>(par_ul_bitmap_id), par_f_x1, par_f_y1, par_f_x2, par_f_y2);
}

void sglDrawStaticBitmap(SGLulong par_ul_bitmap_id) {
    sglDrawStaticBitmapImpl(OglxCurrentCtx(), static_cast<std::uint32_t>(par_ul_bitmap_id));
}

bool sgluFloatIsEqual(float par_f_float_1, float par_f_float_2) {
    return sgluFloatIsEqualImpl(OglxCurrentCtx(), par_f_float_1, par_f_float_2);
}

std::int32_t sgluGetTableIndex(std::int32_t par_l_index, std::int32_t par_l_size) {
    return sgluGetTableIndexImpl(OglxCurrentCtx(), par_l_index, par_l_size);
}

std::int32_t sgluLongDiv(std::int32_t par_1_long_1, std::int32_t par_1_long_2) {
    return sgluLongDivImpl(OglxCurrentCtx(), par_1_long_1, par_1_long_2);
}

float sgluFloatDiv(float par_f_float_1, float par_f_float_2) {
    return sgluFloatDivImpl(OglxCurrentCtx(), par_f_float_1, par_f_float_2);
}

double sgluDoubleDiv(double par_d_double_1, double par_d_double_2) {
    return sgluDoubleDivImpl(OglxCurrentCtx(), par_d_double_1, par_d_double_2);
}

float sgluModuloAngle(float par_f_angle) {
    return sgluModuloAngleImpl(OglxCurrentCtx(), par_f_angle);
}

// ============================================================
// 阶段5：Text 家族转发（sgl_api.hpp 中声明的部分）
// ============================================================

SGLfloat sglGetFontValue(SGLlong par_l_font_index, SGLlong par_l_attribute) {
    return sglGetFontValueImpl(OglxCurrentCtx(), static_cast<std::int32_t>(par_l_font_index),
                               static_cast<std::int32_t>(par_l_attribute));
}

void sglGetStringBounds(const SGLbyte* par_pb_str,
                        SGLfloat* par_pf_x1, SGLfloat* par_pf_y1,
                        SGLfloat* par_pf_x2, SGLfloat* par_pf_y2) {
    sglGetStringBoundsImpl(OglxCurrentCtx(), par_pb_str, par_pf_x1, par_pf_y1, par_pf_x2, par_pf_y2);
}

void sglGetLongBounds(SGLlong par_l_value, SGLlong par_l_nb_digits,
                      SGLfloat* par_pf_x1, SGLfloat* par_pf_y1,
                      SGLfloat* par_pf_x2, SGLfloat* par_pf_y2) {
    sglGetLongBoundsImpl(OglxCurrentCtx(), static_cast<std::int32_t>(par_l_value),
                         static_cast<std::int32_t>(par_l_nb_digits),
                         par_pf_x1, par_pf_y1, par_pf_x2, par_pf_y2);
}

void sglGetFloatBounds(SGLfloat par_f_value, SGLlong par_l_nb_int_digits,
                       SGLlong par_l_nb_frac_digits, SGLlong par_l_format,
                       SGLfloat* par_pf_x1, SGLfloat* par_pf_y1,
                       SGLfloat* par_pf_x2, SGLfloat* par_pf_y2) {
    sglGetFloatBoundsImpl(OglxCurrentCtx(), par_f_value,
                          static_cast<std::int32_t>(par_l_nb_int_digits),
                          static_cast<std::int32_t>(par_l_nb_frac_digits),
                          static_cast<std::int32_t>(par_l_format),
                          par_pf_x1, par_pf_y1, par_pf_x2, par_pf_y2);
}

// ============================================================
// 阶段5：sglu_api.hpp 中声明的 Text 家族转发
// ============================================================

void sgluLoadFonts(const sgl_font_entry* par_p_font_table, SGLulong par_ul_count) {
    sgluLoadFontsImpl(OglxCurrentCtx(), par_p_font_table, static_cast<std::uint32_t>(par_ul_count));
}

void sgluWriteLong(SGLlong par_l_value, SGLlong par_l_nb_digits,
                   SGLfloat par_f_x, SGLfloat par_f_y) {
    sgluWriteLongImpl(OglxCurrentCtx(), static_cast<std::int32_t>(par_l_value),
                      static_cast<std::int32_t>(par_l_nb_digits),
                      par_f_x, par_f_y);
}

void sgluWriteFloat(SGLfloat par_f_value, SGLlong par_l_nb_int_digits,
                    SGLlong par_l_nb_frac_digits, SGLlong par_l_format,
                    SGLfloat par_f_x, SGLfloat par_f_y) {
    sgluWriteFloatImpl(OglxCurrentCtx(), par_f_value,
                       static_cast<std::int32_t>(par_l_nb_int_digits),
                       static_cast<std::int32_t>(par_l_nb_frac_digits),
                       static_cast<std::int32_t>(par_l_format),
                       par_f_x, par_f_y);
}

void sgluWriteText(SGLfloat par_f_x, SGLfloat par_f_y,
                   const SGLbyte* par_pb_str, SGLlong par_l_length) {
    sgluWriteTextImpl(OglxCurrentCtx(), par_f_x, par_f_y, par_pb_str,
                      static_cast<std::int32_t>(par_l_length));
}

void sgluWriteString(const SGLbyte* par_pb_str,
                     SGLfloat par_f_x, SGLfloat par_f_y) {
    sgluWriteText(par_f_x, par_f_y, par_pb_str, static_cast<SGLlong>(-1));
}

void sgluWriteTextArea(const SGLbyte* par_pb_str,
                       SGLfloat par_f_x1, SGLfloat par_f_y1,
                       SGLfloat par_f_x2, SGLfloat par_f_y2,
                       SGLubyte par_b_wrap_mode) {
    sgluWriteTextAreaImpl(OglxCurrentCtx(), par_pb_str, par_f_x1, par_f_y1, par_f_x2, par_f_y2,
                          static_cast<std::uint8_t>(par_b_wrap_mode));
}

void sgluWriteRichText(const SGLbyte* par_pb_str,
                       SGLfloat par_f_x, SGLfloat par_f_y,
                       const sgl_rich_text_attrib* par_p_attrib) {
    sgluWriteRichTextImpl(OglxCurrentCtx(), par_pb_str, par_f_x, par_f_y, par_p_attrib);
}

void sglSetLineSeparators(SGLbyte* par_pb_separators, SGLulong par_ul_count) {
    sglSetLineSeparatorsImpl(OglxCurrentCtx(), par_pb_separators, static_cast<std::uint32_t>(par_ul_count));
}

void sglSetLinesSeparators(SGLbyte* par_pb_separators, SGLulong par_ul_count) {
    sglSetLineSeparatorsImpl(OglxCurrentCtx(), par_pb_separators, static_cast<std::uint32_t>(par_ul_count));
}

void sglSetWordSeparators(const SGLbyte* par_pb_separators, SGLulong par_ul_count) {
    sglSetWordSeparatorsImpl(OglxCurrentCtx(), par_pb_separators, static_cast<std::uint32_t>(par_ul_count));
}

void sglSetDefaultRichTextAttributes(SGLlong par_l_foreground, SGLlong par_l_background, SGLlong par_l_font,
                                     SGLlong par_l_outline, SGLlong par_l_enable) {
    sglSetDefaultRichTextAttributesImpl(OglxCurrentCtx(), par_l_foreground, par_l_background, par_l_font,
                                        par_l_outline, par_l_enable);
}

} // extern "C"
