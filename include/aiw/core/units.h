#pragma once

#include <string_view>

namespace aiw {

// 公文版式一律用毫米(mm) 定死，字体字号一律用磅(pt)。
// 换算关系固定：1 英寸 = 25.4 毫米 = 72 磅。
inline constexpr double kMmPerInch = 25.4;
inline constexpr double kPtPerInch = 72.0;

constexpr double mm_to_pt(double mm) noexcept { return mm / kMmPerInch * kPtPerInch; }
constexpr double pt_to_mm(double pt) noexcept { return pt / kPtPerInch * kMmPerInch; }

// 中文字号 → 磅。查不到返回 0。
[[nodiscard]] double font_size_pt(std::string_view named) noexcept;

}  // namespace aiw
