#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "aiw/core/document.h"
#include "aiw/core/format_spec.h"

namespace aiw {

enum class Severity {
    Error,    // 不合规，必须改
    Warning,  // 有风险或不合惯例
    Info,     // 提示，可用于自检
};

[[nodiscard]] std::string_view severity_label(Severity severity) noexcept;

struct Issue {
    Severity severity = Severity::Error;
    std::string field;    // 出问题的要素，如 "发文字号"
    std::string message;  // 人话说明
    std::string basis;    // 依据，如 "GB/T 9704-2012 7.2.4"

    bool operator==(const Issue&) const = default;
};

struct ValidationReport {
    std::vector<Issue> issues;

    void add(Severity severity, std::string field, std::string message, std::string basis = {});
    [[nodiscard]] std::size_t count(Severity severity) const;
    [[nodiscard]] bool ok() const noexcept;  // 没有 Error 即视为通过
    [[nodiscard]] std::string summary() const;
};

// 核心校验：只查要素是否齐全、格式是否合国标，不查业务规则。
// 业务规则写到 modules/ 下的模块里，由 ModuleRegistry 汇总。
[[nodiscard]] ValidationReport validate(const GongwenDocument& document,
                                       const FormatSpec& spec = gb_standard_spec());

}  // namespace aiw
