#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace aiw {

// UTF-8 字符数（一个汉字算 1，不按字节）。
[[nodiscard]] std::size_t utf8_length(std::string_view text) noexcept;

// 从 pos 开始的那个字符占几个字节；越界返回 1。
[[nodiscard]] std::size_t utf8_char_size(std::string_view text, std::size_t pos) noexcept;

// 终端显示宽度：汉字和全角标点占 2 格，ASCII 占 1 格。
[[nodiscard]] std::size_t display_width(std::string_view text) noexcept;

// 右侧补半角空格，使显示宽度达到 width；已经够宽就原样返回。
[[nodiscard]] std::string pad_right(std::string_view text, std::size_t width);

// 居中，两侧用半角空格填充，总显示宽度为 width。
[[nodiscard]] std::string center_in(std::string_view text, std::size_t width);

}  // namespace aiw
