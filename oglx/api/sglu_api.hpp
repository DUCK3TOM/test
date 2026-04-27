#pragma once

#include "oglx/api/sgl_types.hpp"

class sglContext;

extern "C" {

// 按起点与终点补全圆弧线段。
void sgluArcSegment(bool par_b_clockwise, SGLfloat par_f_angle);
// 计算圆弧线段的轴对齐包围盒。
void sglGetArcSegmentBounds(
    bool par_b_clockwise, SGLfloat par_f_angle,
    SGLfloat par_f_x1, SGLfloat par_f_y1,
    SGLfloat par_f_x2, SGLfloat par_f_y2,
    SGLfloat* par_pf_x1, SGLfloat* par_pf_y1,
    SGLfloat* par_pf_x2, SGLfloat* par_pf_y2);

// 绘制圆扇形或圆弧轮廓。
void sgluArcSector2f(
    SGLfloat par_f_centerx, SGLfloat par_f_centery,
    SGLfloat par_f_radius,
    SGLfloat par_f_start_angle, SGLfloat par_f_end_angle,
    bool par_b_clockwise, SGLubyte par_b_mode);

// 绘制椭圆扇形或椭圆弧轮廓。
void sgluArcEllipse2f(
    SGLfloat par_f_centerx, SGLfloat par_f_centery,
    SGLfloat par_f_x_radius, SGLfloat par_f_y_radius,
    SGLfloat par_f_start_angle, SGLfloat par_f_end_angle,
    bool par_b_clockwise, SGLubyte par_b_mode);

// 绘制圆环扇区图元。
void sgluCrown2f(
    SGLfloat par_f_centerx, SGLfloat par_f_centery,
    SGLfloat par_f_radius, SGLfloat par_f_thickness,
    SGLfloat par_f_start_angle, SGLfloat par_f_end_angle,
    bool par_b_clockwise, SGLubyte par_b_crown_value);

// 判断两个浮点值是否近似相等。
bool sgluFloatIsEqual(SGLfloat par_f_float_1, SGLfloat par_f_float_2);
// 将索引映射到循环表范围内。
SGLint sgluGetTableIndex(SGLint par_l_index, SGLint par_l_size);
// 计算整数除法并处理接口约束。
SGLint sgluLongDiv(SGLint par_1_long_1, SGLint par_1_long_2);
// 计算单精度浮点除法。
SGLfloat sgluFloatDiv(SGLfloat par_f_float_1, SGLfloat par_f_float_2);
// 计算双精度浮点除法。
SGLdouble sgluDoubleDiv(SGLdouble par_d_double_1, SGLdouble par_d_double_2);
// 将角度归一化到标准范围。
SGLfloat sgluModuloAngle(SGLfloat par_f_angle);
// 加载字体表供文本绘制使用。
void sgluLoadFonts(const sgl_font_entry* par_p_font_table, SGLulong par_ul_count);

// 以固定整数位宽绘制整数文本。
void sgluWriteLong(SGLlong par_l_value, SGLlong par_l_nb_digits,
                   SGLfloat par_f_x, SGLfloat par_f_y);

// 以指定格式绘制浮点文本。
void sgluWriteFloat(SGLfloat par_f_value, SGLlong par_l_nb_int_digits,
                    SGLlong par_l_nb_frac_digits, SGLlong par_l_format,
                    SGLfloat par_f_x, SGLfloat par_f_y);

// 按给定长度或空终止方式绘制文本。
void sgluWriteText(SGLfloat par_f_x, SGLfloat par_f_y,
                   const SGLbyte* par_pb_str, SGLlong par_l_length);

// 在指定位置绘制空终止字符串。
void sgluWriteString(const SGLbyte* par_pb_str,
                     SGLfloat par_f_x, SGLfloat par_f_y);

// 在矩形区域内按换行策略绘制文本。
void sgluWriteTextArea(const SGLbyte* par_pb_str,
                       SGLfloat par_f_x1, SGLfloat par_f_y1,
                       SGLfloat par_f_x2, SGLfloat par_f_y2,
                       SGLubyte par_b_wrap_mode);

// 按属性集绘制富文本内容。
void sgluWriteRichText(const SGLbyte* par_pb_str,
                       SGLfloat par_f_x, SGLfloat par_f_y,
                       const sgl_rich_text_attrib* par_p_attrib);

// 查询字符串绘制后的包围盒。
void sglGetStringBounds(const SGLbyte* par_pb_str,
                        SGLfloat* par_pf_x1, SGLfloat* par_pf_y1,
                        SGLfloat* par_pf_x2, SGLfloat* par_pf_y2);

// 查询整数文本绘制后的包围盒。
void sglGetLongBounds(SGLlong par_l_value, SGLlong par_l_nb_digits,
                      SGLfloat* par_pf_x1, SGLfloat* par_pf_y1,
                      SGLfloat* par_pf_x2, SGLfloat* par_pf_y2);

// 查询浮点文本绘制后的包围盒。
void sglGetFloatBounds(SGLfloat par_f_value, SGLlong par_l_nb_int_digits,
                       SGLlong par_l_nb_frac_digits, SGLlong par_l_format,
                       SGLfloat* par_pf_x1, SGLfloat* par_pf_y1,
                       SGLfloat* par_pf_x2, SGLfloat* par_pf_y2);

// 查询字体度量属性值。
SGLfloat sglGetFontValue(SGLlong par_l_font_index, SGLlong par_l_attribute);

// 设置按行拆分文本时使用的分隔符集合。
void sglSetLineSeparators(SGLbyte* par_pb_separators, SGLulong par_ul_count);
// 兼容别名：设置按行拆分分隔符集合。
void sglSetLinesSeparators(SGLbyte* par_pb_separators, SGLulong par_ul_count);

// 设置按词拆分文本时使用的分隔符集合。
void sglSetWordSeparators(const SGLbyte* par_pb_separators, SGLulong par_ul_count);

// 设置富文本默认前景、背景与字体属性。
void sglSetDefaultRichTextAttributes(SGLlong par_l_foreground, SGLlong par_l_background, SGLlong par_l_font,
                                     SGLlong par_l_outline, SGLlong par_l_enable);

} // extern "C"

