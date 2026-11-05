#include "aiw/core/document.h"

#include <algorithm>
#include <array>
#include <cctype>

namespace aiw {
namespace {

bool is_digits(std::string_view text) {
    if (text.empty()) return false;
    return std::all_of(text.begin(), text.end(), [](unsigned char c) {
        return std::isdigit(c) != 0;
    });
}

int days_in_month(int year, int month) noexcept {
    static constexpr std::array<int, 12> kDays{31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12) return 0;
    if (month == 2) {
        const bool leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
        return leap ? 29 : 28;
    }
    return kDays[static_cast<std::size_t>(month - 1)];
}

void replace_all(std::string& text, std::string_view from, std::string_view to) {
    if (from.empty()) return;
    std::size_t pos = 0;
    while ((pos = text.find(from, pos)) != std::string::npos) {
        text.replace(pos, from.size(), to);
        pos += to.size();
    }
}

}  // namespace

bool CivilDate::valid() const noexcept {
    return year >= 1901 && year <= 2999 && month >= 1 && month <= 12 && day >= 1 &&
           day <= days_in_month(year, month);
}

std::string CivilDate::to_string() const {
    // 公文里月、日不补零：2026年11月6日。
    return std::to_string(year) + "年" + std::to_string(month) + "月" + std::to_string(day) + "日";
}

std::optional<CivilDate> CivilDate::parse(std::string_view text) {
    std::string normalized;
    normalized.reserve(text.size());
    for (char c : text) {
        if (!std::isspace(static_cast<unsigned char>(c))) normalized.push_back(c);
    }
    if (normalized.empty()) return std::nullopt;

    replace_all(normalized, "年", "-");
    replace_all(normalized, "月", "-");
    replace_all(normalized, "日", "");
    for (auto& c : normalized) {
        if (c == '/' || c == '.' || c == '\\' || c == '、') c = '-';
    }

    std::array<int, 3> parts{};
    std::size_t index = 0;
    std::size_t start = 0;
    while (start <= normalized.size() && index < parts.size()) {
        const auto dash = normalized.find('-', start);
        const auto piece = normalized.substr(
            start, dash == std::string::npos ? std::string::npos : dash - start);
        if (piece.empty() || piece.size() > 4 || !is_digits(piece)) return std::nullopt;
        parts[index++] = std::stoi(piece);
        if (dash == std::string::npos) {
            start = normalized.size() + 1;
        } else {
            start = dash + 1;
        }
    }
    if (index != parts.size() || start <= normalized.size()) return std::nullopt;

    CivilDate date{parts[0], parts[1], parts[2]};
    if (!date.valid()) return std::nullopt;
    return date;
}

std::uint8_t GongwenDocument::flow() const noexcept {
    if (flow_override.has_value() && *flow_override != 0) {
        return static_cast<std::uint8_t>(*flow_override & 0x07u);
    }
    const auto dirs = kind_info(kind).dirs;
    const bool unambiguous = dirs == kFlowUp || dirs == kFlowDown || dirs == kFlowParallel;
    return unambiguous ? dirs : static_cast<std::uint8_t>(kFlowDown);
}

GongwenDocument scaffold(DocumentKind kind) {
    GongwenDocument document;
    document.kind = kind;
    const auto& info = kind_info(kind);

    document.header.issuer_mark = "XX市人民政府" + std::string(info.mark_suffix);
    document.body.issuer = "XX市人民政府";
    document.footer.printing_office = "XX市人民政府办公室";
    document.sealed = info.sealable;

    return document;
}

}  // namespace aiw
