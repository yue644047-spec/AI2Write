#include "aiw/render/layout.h"

#include <algorithm>
#include <cctype>
#include <string>

namespace aiw {
namespace {

using std::string_view;

string_view trim(string_view text) {
    auto begin = text.begin();
    auto end = text.end();
    while (begin != end && std::isspace(static_cast<unsigned char>(*begin))) ++begin;
    while (end != begin && std::isspace(static_cast<unsigned char>(*(end - 1)))) --end;
    if (begin == end) return {};
    return string_view(&*begin, static_cast<std::size_t>(end - begin));
}

std::vector<string_view> split_lines(string_view text) {
    std::vector<string_view> lines;
    std::size_t start = 0;
    while (true) {
        const auto pos = text.find('\n', start);
        if (pos == string_view::npos) {
            lines.push_back(text.substr(start));
            break;
        }
        lines.push_back(text.substr(start, pos - start));
        start = pos + 1;
    }
    return lines;
}

// 首行缩进用两个全角空格，占两格也占两字。
constexpr string_view kIndent = "　　";

// 西文词组（电话、网址、编号）尽量整块不拆行，拆开反而看不懂。
bool is_word_char(char c) noexcept {
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '-' ||
           c == '.' || c == '/' || c == '_' || c == ':' || c == '%' || c == '@' || c == '~';
}

}  // namespace

std::vector<std::string> wrap_text(std::string_view text, std::size_t chars_per_line,
                                   bool indent_first_line) {
    std::vector<std::string> lines;
    if (chars_per_line == 0) return lines;

    for (const auto paragraph : split_lines(text)) {
        const auto content = trim(paragraph);
        if (content.empty()) {
            lines.emplace_back();
            continue;
        }

        std::string line;
        std::size_t used = 0;
        if (indent_first_line) {
            line.append(kIndent);
            used = 2;
        }

        std::size_t i = 0;
        while (i < content.size()) {
            if (used >= chars_per_line) {
                lines.push_back(line);
                line.clear();
                used = 0;
            }

            // 连续的西文字符当一个整体。
            if (utf8_char_size(content, i) == 1 && is_word_char(content[i])) {
                std::size_t end = i;
                while (end < content.size() && utf8_char_size(content, end) == 1 &&
                       is_word_char(content[end])) {
                    ++end;
                }
                const auto word_length = end - i;
                if (used > 0 && used + word_length > chars_per_line) {
                    lines.push_back(line);
                    line.clear();
                    used = 0;
                }
                line.append(content.substr(i, word_length));
                used += word_length;
                i = end;
                continue;
            }

            const auto size = utf8_char_size(content, i);
            line.append(content.substr(i, size));
            ++used;
            i += size;
        }
        lines.push_back(line);
    }
    return lines;
}

BodyLayout layout_body(std::string_view text, const FormatSpec& spec) {
    BodyLayout layout;
    const auto per_line = static_cast<std::size_t>(std::max(spec.type.chars_per_line, 1));
    const auto per_page = static_cast<std::size_t>(std::max(spec.type.lines_per_page, 1));

    layout.total_chars = utf8_length(text);
    const auto lines = wrap_text(text, per_line, spec.type.paragraph_indent_chars > 0);
    layout.total_lines = lines.size();

    for (std::size_t index = 0; index < lines.size(); index += per_page) {
        Page page;
        page.number = static_cast<int>(layout.pages.size()) + 1;
        const auto stop = std::min(lines.size(), index + per_page);
        for (std::size_t i = index; i < stop; ++i) page.lines.push_back(lines[i]);
        layout.pages.push_back(std::move(page));
    }
    return layout;
}

}  // namespace aiw
