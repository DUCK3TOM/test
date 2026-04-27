#include "oglx/core/OglxResourceTable.hpp"
#include <cstring>
#include <algorithm>

// 静态默认值
const OglxColorEntry      OglxResourceTable::kDefaultColor     { 1.0f, 1.0f, 1.0f };
const OglxLineWidthEntry  OglxResourceTable::kDefaultLineWidth  { 1.0f, 1.0f, 0.0f };
const OglxLineStippleEntry OglxResourceTable::kDefaultStipple   { 0xFFFFU, 1.0f };

void OglxResourceTable::Reset() noexcept {
    colorCount_     = 0U;
    lineWidthCount_ = 0U;
    stippleCount_   = 0U;
    colorTable_[0]     = kDefaultColor;
    lineWidthTable_[0] = kDefaultLineWidth;
    stippleTable_[0]   = kDefaultStipple;
}

bool OglxResourceTable::InitColorTable(const sgl_color* colors, uint32_t count) noexcept {
    if (colors == nullptr || count == 0U || count > OGLX_MAX_COLORS) {
        return false;
    }
    for (uint32_t i = 0U; i < count; ++i) {
        colorTable_[i].r = colors[i].f_red;
        colorTable_[i].g = colors[i].f_green;
        colorTable_[i].b = colors[i].f_blue;
    }
    colorCount_ = count;
    return true;
}

bool OglxResourceTable::InitLineWidthTable(const sgl_line_width* widths, uint32_t count) noexcept {
    if (widths == nullptr || count == 0U || count > OGLX_MAX_LINE_WIDTHS) {
        return false;
    }
    for (uint32_t i = 0U; i < count; ++i) {
        lineWidthTable_[i].lineWidth  = widths[i].f_line_width;
        lineWidthTable_[i].colorWidth = widths[i].f_color_width;
        lineWidthTable_[i].haloWidth  = widths[i].f_halo_width;
    }
    lineWidthCount_ = count;
    return true;
}

bool OglxResourceTable::InitStippleTable(const sgl_linestipple* stipples, uint32_t count) noexcept {
    if (stipples == nullptr || count == 0U || count > OGLX_MAX_STIPPLES) {
        return false;
    }
    for (uint32_t i = 0U; i < count; ++i) {
        const sgl_linestipple& src = stipples[i];
        if (src.b_all_on != 0) {
            stippleTable_[i].pattern = 0xFFFFU;
            stippleTable_[i].factor  = 1.0f;
        } else {
            // 将 tb_length / tb_on_off 编码为 16 位模式
            uint16_t pat   = 0U;
            float    total = 0.0f;
            uint8_t  bit   = 0U;
            const uint8_t n = static_cast<uint8_t>(src.b_number);
            for (uint8_t seg = 0U; seg < n && seg < SGL_MAX_STIPPLES_LENGTH; ++seg) {
                total += static_cast<float>(src.tb_length[seg]);
                const bool on = (src.tb_on_off[seg] != 0);
                for (uint8_t b = 0U; b < src.tb_length[seg] && bit < 16U; ++b, ++bit) {
                    if (on) {
                        pat = static_cast<uint16_t>(pat | static_cast<uint16_t>(1U << bit));
                    }
                }
            }
            stippleTable_[i].pattern = pat;
            stippleTable_[i].factor  = (total > 0.0f) ? total : 1.0f;
        }
    }
    stippleCount_ = count;
    return true;
}

uint32_t OglxResourceTable::ClampColorIndex(uint32_t idx) const noexcept {
    if (colorCount_ == 0U) { return 0U; }
    return (idx < colorCount_) ? idx : (colorCount_ - 1U);
}

uint32_t OglxResourceTable::ClampLineWidthIndex(uint32_t idx) const noexcept {
    if (lineWidthCount_ == 0U) { return 0U; }
    return (idx < lineWidthCount_) ? idx : (lineWidthCount_ - 1U);
}

uint32_t OglxResourceTable::ClampStippleIndex(uint32_t idx) const noexcept {
    if (stippleCount_ == 0U) { return 0U; }
    return (idx < stippleCount_) ? idx : (stippleCount_ - 1U);
}

const OglxColorEntry& OglxResourceTable::GetColor(uint32_t idx) const noexcept {
    if (idx >= colorCount_) { return kDefaultColor; }
    return colorTable_[idx];
}

const OglxLineWidthEntry& OglxResourceTable::GetLineWidth(uint32_t idx) const noexcept {
    if (idx >= lineWidthCount_) { return kDefaultLineWidth; }
    return lineWidthTable_[idx];
}

const OglxLineStippleEntry& OglxResourceTable::GetStipple(uint32_t idx) const noexcept {
    if (idx >= stippleCount_) { return kDefaultStipple; }
    return stippleTable_[idx];
}
