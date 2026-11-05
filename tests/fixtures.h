#pragma once

#include <algorithm>
#include <string>
#include <string_view>

#include "aiw/core/document.h"
#include "aiw/core/document_kind.h"
#include "aiw/core/validate.h"

namespace aiw::test {

// 一份各要素齐全的通知，测试里拿它当基准，再按需改坏某一项。
inline GongwenDocument make_valid_notice() {
    GongwenDocument document;
    document.kind = DocumentKind::Tongzhi;
    document.header.issuer_mark = "XX市人民政府文件";
    document.header.doc_number = "XX府发〔2026〕1号";
    document.body.title = "关于做好冬季安全生产工作的通知";
    document.body.recipient = "各区县人民政府：";
    document.body.text =
        "为做好冬季安全生产工作，现将有关事项通知如下：\n"
        "一、压实责任。\n"
        "二、加强排查。";
    document.body.issuer = "XX市人民政府";
    document.body.issued_date = CivilDate{2026, 11, 6};
    document.footer.printing_office = "XX市人民政府办公室";
    document.footer.printing_date = CivilDate{2026, 11, 7};
    return document;
}

inline bool has_issue(const ValidationReport& report, Severity severity, std::string_view field) {
    return std::any_of(report.issues.begin(), report.issues.end(), [&](const Issue& issue) {
        return issue.severity == severity && issue.field == field;
    });
}

inline std::string repeat_chars(const std::string& unit, std::size_t times) {
    std::string out;
    out.reserve(unit.size() * times);
    for (std::size_t i = 0; i < times; ++i) out += unit;
    return out;
}

}  // namespace aiw::test
