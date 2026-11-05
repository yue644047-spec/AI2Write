#include "aiw/core/text.h"

namespace aiw {
namespace {

// 解码下一个 UTF-8 码点，返回消耗的字节数；非法字节按单字节处理。
std::size_t decode_utf8(std::string_view text, std::size_t pos, char32_t& cp) noexcept {
    const auto c0 = static_cast<unsigned char>(text[pos]);
    if (c0 < 0x80) {
        cp = c0;
        return 1;
    }
    const auto at = [&](std::size_t i) { return static_cast<unsigned char>(text[i]); };
    const auto is_cont = [&](std::size_t i) {
        return i < text.size() && (at(i) & 0xC0u) == 0x80u;
    };
    if ((c0 & 0xE0u) == 0xC0u && is_cont(pos + 1)) {
        cp = ((c0 & 0x1Fu) << 6) | (at(pos + 1) & 0x3Fu);
        return 2;
    }
    if ((c0 & 0xF0u) == 0xE0u && is_cont(pos + 1) && is_cont(pos + 2)) {
        cp = ((c0 & 0x0Fu) << 12) | ((at(pos + 1) & 0x3Fu) << 6) | (at(pos + 2) & 0x3Fu);
        return 3;
    }
    if ((c0 & 0xF8u) == 0xF0u && is_cont(pos + 1) && is_cont(pos + 2) && is_cont(pos + 3)) {
        cp = ((c0 & 0x07u) << 18) | ((at(pos + 1) & 0x3Fu) << 12) |
             ((at(pos + 2) & 0x3Fu) << 6) | (at(pos + 3) & 0x3Fu);
        return 4;
    }
    cp = c0;
    return 1;
}

// 东亚宽字符的粗略区间，够排版对齐用。
bool is_wide(char32_t cp) noexcept {
    return (cp >= 0x1100 && cp <= 0x115F) ||   // 谚文字母
           (cp >= 0x2E80 && cp <= 0xA4CF) ||   // 中日韩部首、汉字、注音、全角符号
           (cp >= 0xAC00 && cp <= 0xD7A3) ||   // 谚文音节
           (cp >= 0xF900 && cp <= 0xFAFF) ||   // 兼容汉字
           (cp >= 0xFE30 && cp <= 0xFE6F) ||   // 小写变体、兼容标点
           (cp >= 0xFF00 && cp <= 0xFF60) ||   // 全角 ASCII
           (cp >= 0xFFE0 && cp <= 0xFFE6) ||   // 全角货币符号
           (cp >= 0x20000 && cp <= 0x3FFFD);   // 扩展 B 及以后
}

}  // namespace

std::size_t utf8_char_size(std::string_view text, std::size_t pos) noexcept {
    if (pos >= text.size()) return 1;
    char32_t cp = 0;
    return decode_utf8(text, pos, cp);
}

std::size_t utf8_length(std::string_view text) noexcept {
    std::size_t count = 0;
    for (std::size_t i = 0; i < text.size();) {
        char32_t cp = 0;
        i += decode_utf8(text, i, cp);
        ++count;
    }
    return count;
}

std::size_t display_width(std::string_view text) noexcept {
    std::size_t width = 0;
    for (std::size_t i = 0; i < text.size();) {
        char32_t cp = 0;
        i += decode_utf8(text, i, cp);
        width += is_wide(cp) ? 2u : 1u;
    }
    return width;
}

std::string pad_right(std::string_view text, std::size_t width) {
    std::string out(text);
    const auto current = display_width(text);
    if (current < width) out.append(width - current, ' ');
    return out;
}

std::string center_in(std::string_view text, std::size_t width) {
    const auto current = display_width(text);
    if (current >= width) return std::string(text);
    const auto gap = width - current;
    const auto left = gap / 2;
    std::string out(left, ' ');
    out.append(text);
    out.append(gap - left, ' ');
    return out;
}

}  // namespace aiw
