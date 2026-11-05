#pragma once

#include <string>

#include "aiw/core/document.h"
#include "aiw/core/format_spec.h"

namespace aiw {

// 要素清单：左侧要素名、右侧取值，缺项标"（缺）"，给人对着改。
[[nodiscard]] std::string render_element_list(const GongwenDocument& document);

// 文本预览：版头要素 → 正文按版心折行分页 → 版记。
// 是"字数、折行、分页"是否正确的大致预览，不是最终版面。
[[nodiscard]] std::string render_text_preview(const GongwenDocument& document,
                                             const FormatSpec& spec = gb_standard_spec());

}  // namespace aiw
