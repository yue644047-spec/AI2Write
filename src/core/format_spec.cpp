#include "aiw/core/format_spec.h"

namespace aiw {

double PageSpec::body_width_mm() const noexcept {
    return paper_width_mm - margin_left_mm - margin_right_mm;
}

double PageSpec::body_height_mm() const noexcept {
    return paper_height_mm - margin_top_mm - margin_bottom_mm;
}

double TypeSpec::line_pitch_mm(double body_height_mm) const noexcept {
    return lines_per_page > 0 ? body_height_mm / static_cast<double>(lines_per_page) : 0.0;
}

double TypeSpec::char_pitch_mm(double body_width_mm) const noexcept {
    return chars_per_line > 0 ? body_width_mm / static_cast<double>(chars_per_line) : 0.0;
}

const FormatSpec& gb_standard_spec() {
    static const FormatSpec spec{};
    return spec;
}

}  // namespace aiw
