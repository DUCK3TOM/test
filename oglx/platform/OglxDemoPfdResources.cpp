#include "oglx/platform/OglxDemoPfdResources.hpp"

#include <array>

#include "oglx/api/sgl_api.hpp"
#include "oglx/api/sgl_types.hpp"

namespace oglx::platform {

namespace {

std::array<sgl_color, 64> BuildDemoPfdColorTable() {
    std::array<sgl_color, 64> colors{};
    for (auto& c : colors) {
        c.f_red = 0.0f;
        c.f_green = 0.0f;
        c.f_blue = 0.0f;
        c.f_alpha = 1.0f;
    }

    // Keep indexes aligned with legacy ADI/PFD usage.
    colors[0] = {1.0f, 1.0f, 1.0f, 1.0f};   // default white
    colors[1] = {0.0f, 0.0f, 0.0f, 1.0f};   // black
    colors[6] = {0.0f, 0.0f, 0.8f, 1.0f};   // deep blue
    colors[11] = {1.0f, 0.0f, 1.0f, 1.0f};  // magenta
    colors[17] = {1.0f, 0.0f, 1.0f, 1.0f};  // bug ref
    colors[18] = {0.2f, 0.5f, 0.8f, 1.0f};  // sky
    colors[23] = {0.8f, 0.2f, 0.2f, 1.0f};  // warning red
    colors[33] = {0.6f, 0.4f, 0.2f, 1.0f};  // earth
    colors[36] = {1.0f, 0.7f, 0.0f, 1.0f};  // amber
    colors[41] = {0.2f, 0.8f, 0.2f, 1.0f};  // green
    colors[46] = {0.0f, 0.8f, 0.8f, 1.0f};  // cyan
    // Demo top tab strip (neutral, avoids red/green chrome)
    colors[48] = {0.30f, 0.30f, 0.32f, 1.0f};  // tab unselected fill
    colors[49] = {0.52f, 0.52f, 0.55f, 1.0f};  // tab selected fill
    colors[50] = {0.72f, 0.72f, 0.74f, 1.0f};  // tab unselected label
    return colors;
}

std::array<sgl_line_width, 100> BuildDemoPfdLineWidthTable() {
    std::array<sgl_line_width, 100> widths{};
    for (size_t i = 0; i < widths.size(); ++i) {
        const float v = static_cast<float>(i + 4U);
        widths[i] = {v, v, 0.0f};
    }
    return widths;
}

std::array<sgl_linestipple, 8> BuildDemoPfdStippleTable() {
    std::array<sgl_linestipple, 8> table{};
    for (auto& e : table) {
        e = {};
        e.b_all_on = 1;
    }

    auto set_pattern = [](sgl_linestipple& dst, uint16_t bits) {
        dst = {};
        dst.b_all_on = 0;
        dst.b_number = SGL_MAX_STIPPLES_LENGTH;
        for (int i = 0; i < SGL_MAX_STIPPLES_LENGTH; ++i) {
            dst.tb_length[i] = 1;
            dst.tb_on_off[i] = ((bits >> i) & 0x1U) ? static_cast<SGLbyte>(1) : static_cast<SGLbyte>(0);
        }
    };

    set_pattern(table[1], 0xF0F0U);
    set_pattern(table[2], 0xCCCCU);
    set_pattern(table[3], 0xAAAAU);
    set_pattern(table[4], 0xF8F8U);
    return table;
}

} // namespace

void RegisterDemoPfdResources() noexcept {
    static const std::array<sgl_color, 64> kColors = BuildDemoPfdColorTable();
    static const std::array<sgl_line_width, 100> kLineWidths = BuildDemoPfdLineWidthTable();
    static const std::array<sgl_linestipple, 8> kStipples = BuildDemoPfdStippleTable();
    static bool registered = false;
    if (registered) {
        return;
    }

    sglColorPointerf(kColors.data(), static_cast<SGLulong>(kColors.size()));
    sglLineWidthPointerf(kLineWidths.data(), static_cast<SGLulong>(kLineWidths.size()));
    sglLineStipplePointer(kStipples.data(), static_cast<SGLulong>(kStipples.size()));
    registered = true;
}

} // namespace oglx::platform

