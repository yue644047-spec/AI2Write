#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "aiw/core/format_spec.h"
#include "aiw/core/text.h"

namespace aiw {

// 按"每行多少字"折行。原文里的换行保留，空行保留。
// indent_first_line 为真时每段首行前加两个字宽的空白（公文每段左空二字）。
[[nodiscard]] std::vector<std::string> wrap_text(std::string_view text,
                                                 std::size_t chars_per_line,
                                                 bool indent_first_line = false);

struct Page {
    int number = 0;
    std::vector<std::string> lines;
};

struct BodyLayout {
    std::vector<Page> pages;
    std::size_t total_chars = 0;
    std::size_t total_lines = 0;
};

// 把正文排进版心：每行 chars_per_line 字，每页 lines_per_page 行。
[[nodiscard]] BodyLayout layout_body(std::string_view text, const FormatSpec& spec);

}  // namespace aiw
