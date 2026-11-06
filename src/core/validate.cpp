#include "aiw/core/validate.h"

#include <algorithm>
#include <cctype>
#include <initializer_list>
#include <sstream>
#include <string_view>

#include "aiw/core/text.h"
#include "aiw/plugin/document_plugin.h"

namespace aiw {

std::string_view severity_label(Severity severity) noexcept {
    switch (severity) {
        case Severity::Error: return "错误";
        case Severity::Warning: return "警告";
        case Severity::Info: return "提示";
    }
    return "未知";
}

void ValidationReport::add(Severity severity, std::string field, std::string message,
                           std::string basis) {
    issues.push_back(Issue{severity, std::move(field), std::move(message), std::move(basis)});
}

std::size_t ValidationReport::count(Severity severity) const {
    return static_cast<std::size_t>(
        std::count_if(issues.begin(), issues.end(),
                      [severity](const Issue& issue) { return issue.severity == severity; }));
}

bool ValidationReport::ok() const noexcept {
    return std::none_of(issues.begin(), issues.end(),
                        [](const Issue& issue) { return issue.severity == Severity::Error; });
}

std::string ValidationReport::summary() const {
    std::ostringstream out;
    out << "错误 " << count(Severity::Error) << " 条，警告 " << count(Severity::Warning) << " 条，提示 "
        << count(Severity::Info) << " 条";
    return out.str();
}

namespace {

using std::string_view;

constexpr string_view kOpenYear = "〔";
constexpr string_view kCloseYear = "〕";
constexpr string_view kBasisNumber = "GB/T 9704-2012 7.2.4";
constexpr string_view kBasisSecrecy = "GB/T 9704-2012 7.2.2";
constexpr string_view kBasisTitle = "GB/T 9704-2012 7.3.1";
constexpr string_view kBasisDate = "GB/T 9704-2012 7.3.5";

string_view trim(string_view text) {
    auto begin = text.begin();
    auto end = text.end();
    while (begin != end && std::isspace(static_cast<unsigned char>(*begin))) ++begin;
    while (end != begin && std::isspace(static_cast<unsigned char>(*(end - 1)))) --end;
    if (begin == end) return {};
    return string_view(&*begin, static_cast<std::size_t>(end - begin));
}

bool is_digits(string_view text) {
    if (text.empty()) return false;
    return std::all_of(text.begin(), text.end(), [](unsigned char c) {
        return std::isdigit(c) != 0;
    });
}

bool contains_any(string_view hay, std::initializer_list<string_view> needles) {
    return std::any_of(needles.begin(), needles.end(), [hay](string_view needle) {
        return hay.find(needle) != string_view::npos;
    });
}

bool is_one_of(string_view value, std::initializer_list<string_view> options) {
    return std::any_of(options.begin(), options.end(),
                       [value](string_view option) { return option == value; });
}

// 发文字号：只查格式，有没有写由插件说了算。
void check_doc_number(const GongwenDocument& document, ValidationReport& report) {
    const auto number = trim(document.header.doc_number);
    if (number.empty()) return;

    if (contains_any(number, {"[", "]", "【", "】", "（", "）"})) {
        report.add(Severity::Error, "发文字号", "年份要用六角括号〔〕括入，不能用方括号或圆括号",
                   std::string(kBasisNumber));
    }
    const auto open = number.find(kOpenYear);
    const auto close = number.find(kCloseYear);
    if (open == string_view::npos || close == string_view::npos || close < open + kOpenYear.size()) {
        report.add(Severity::Error, "发文字号",
                   "格式应为「机关代字〔年份〕序号」，例如 XX府发〔2026〕1号",
                   std::string(kBasisNumber));
        return;
    }

    const auto organ = number.substr(0, open);
    const auto year_text = number.substr(open + kOpenYear.size(), close - open - kOpenYear.size());
    const auto serial = number.substr(close + kCloseYear.size());

    if (trim(organ).empty()) {
        report.add(Severity::Error, "发文字号", "缺少机关代字", std::string(kBasisNumber));
    }
    if (!is_digits(year_text) || year_text.size() != 4) {
        report.add(Severity::Error, "发文字号", "年份要写全称，用 4 位阿拉伯数字",
                   std::string(kBasisNumber));
    }
    if (trim(serial).empty()) {
        report.add(Severity::Error, "发文字号", "缺少发文顺序号", std::string(kBasisNumber));
        return;
    }
    if (serial.find("第") != string_view::npos) {
        report.add(Severity::Error, "发文字号", "发文顺序号不加「第」字", std::string(kBasisNumber));
    }

    auto serial_number = serial;
    if (serial_number.ends_with("号")) {
        serial_number.remove_suffix(3);  // "号" 是 3 字节
    } else {
        report.add(Severity::Warning, "发文字号", "发文顺序号后应加「号」字",
                   std::string(kBasisNumber));
    }
    if (!is_digits(serial_number)) {
        report.add(Severity::Error, "发文字号", "发文顺序号只用阿拉伯数字", std::string(kBasisNumber));
    } else if (serial_number.size() > 1 && serial_number.front() == '0') {
        report.add(Severity::Error, "发文字号", "发文顺序号不编虚位（1 不能写成 01）",
                   std::string(kBasisNumber));
    }

    // 年份与成文日期不一致，多半是套用了旧年份。
    if (is_digits(year_text) && year_text.size() == 4 && document.body.issued_date.has_value() &&
        document.body.issued_date->valid()) {
        const int number_year = std::stoi(std::string(year_text));
        if (number_year != document.body.issued_date->year) {
            report.add(Severity::Warning, "发文字号",
                       "发文字号里的年份（" + std::to_string(number_year) + "）与成文日期年份（" +
                           std::to_string(document.body.issued_date->year) + "）不一致",
                       std::string(kBasisNumber));
        }
    }
}

void check_secrecy(const GongwenDocument& document, ValidationReport& report) {
    const auto& header = document.header;
    if (!header.secrecy.has_value() || trim(*header.secrecy).empty()) return;

    const auto secrecy = trim(*header.secrecy);
    if (!is_one_of(secrecy, {"绝密", "机密", "秘密"})) {
        report.add(Severity::Error, "密级", "密级只能是「绝密」「机密」「秘密」之一，用 3 号黑体",
                   std::string(kBasisSecrecy));
    }
    if (!header.secrecy_period.has_value() || trim(*header.secrecy_period).empty()) {
        report.add(Severity::Info, "保密期限", "未标保密期限；涉密公文一般标注，如「秘密★1年」",
                   std::string(kBasisSecrecy));
    }
}

void check_copy_number(const GongwenDocument& document, ValidationReport& report) {
    const auto& header = document.header;
    if (!header.copy_number.has_value()) return;

    const auto copy = trim(*header.copy_number);
    if (!(is_digits(copy) && copy.size() == 6)) {
        report.add(Severity::Warning, "份号", "份号一般用 6 位阿拉伯数字，顶格编排在版心左上角第一行",
                   "GB/T 9704-2012 7.2.1");
    }
    if (!header.secrecy.has_value()) {
        report.add(Severity::Info, "份号", "份号主要用于涉密公文，未标密级时通常不编份号",
                   "GB/T 9704-2012 7.2.1");
    }
}

void check_urgency(const GongwenDocument& document, ValidationReport& report) {
    const auto& header = document.header;
    if (!header.urgency.has_value() || trim(*header.urgency).empty()) return;

    if (!is_one_of(trim(*header.urgency), {"特提", "特急", "加急", "平急"})) {
        report.add(Severity::Error, "紧急程度", "紧急程度只能标「特急」或「加急」（电报加「特提」「平急」）",
                   "GB/T 9704-2012 7.2.3");
    }
}

// 标题：结尾要带文种（文种名或其别名），不用标点，一般不超过 3 行。
void check_title(const GongwenDocument& document, const FormatSpec& spec,
                 const plugin::IDocumentPlugin& document_plugin, ValidationReport& report) {
    const auto title = trim(document.body.title);
    if (title.empty()) return;

    if (contains_any(title, {"。", "；", "！", "？"})) {
        report.add(Severity::Warning, "标题", "标题一般不用标点符号（法规、规章名称加书名号除外）",
                   std::string(kBasisTitle));
    }
    const auto limit = static_cast<std::size_t>(spec.type.chars_per_line) * 3;
    if (utf8_length(title) > limit) {
        report.add(Severity::Warning, "标题",
                   "标题超过 3 行（每行 " + std::to_string(spec.type.chars_per_line) + " 字），建议压缩到 " +
                       std::to_string(limit) + " 字以内",
                   std::string(kBasisTitle));
    }

    if (utf8_length(title) < 4) return;
    const auto& manifest = document_plugin.manifest();
    bool matches = title.ends_with(manifest.name);
    for (const auto alias : manifest.aliases) {
        matches = matches || title.ends_with(alias);
    }
    if (!matches) {
        report.add(Severity::Warning, "标题",
                   "标题结尾应与文种一致，当前文种是「" + std::string(manifest.name) + "」",
                   std::string(kBasisTitle));
    }
}

void check_dates(const GongwenDocument& document, ValidationReport& report) {
    if (document.body.issued_date.has_value() && !document.body.issued_date->valid()) {
        report.add(Severity::Error, "成文日期",
                   "成文日期无效；年月日用阿拉伯数字，不补零，如 2026年11月6日", std::string(kBasisDate));
    }
    if (document.footer.printing_date.has_value() && !document.footer.printing_date->valid()) {
        report.add(Severity::Error, "印发日期", "印发日期无效", "GB/T 9704-2012 7.4.2");
    }
}

void check_attachments(const GongwenDocument& document, ValidationReport& report) {
    for (const auto& attachment : document.body.attachments) {
        if (trim(attachment.name).empty()) {
            report.add(Severity::Error, "附件说明", "附件名称不能为空", "GB/T 9704-2012 7.3.4");
        }
    }
    const auto text = trim(document.body.text);
    if (!document.body.attachments.empty() && !text.empty() &&
        text.find("附件") == string_view::npos) {
        report.add(Severity::Info, "附件说明", "正文未提及附件，请确认附件说明与正文对应",
                   "GB/T 9704-2012 7.3.4");
    }
}

void check_note(const GongwenDocument& document, ValidationReport& report) {
    if (!document.body.note.has_value()) return;
    const auto note = trim(*document.body.note);
    if (!note.empty() && !note.starts_with("（") && !note.starts_with("(")) {
        report.add(Severity::Warning, "附注", "附注用圆括号括入，如「（此件公开发布）」",
                   "GB/T 9704-2012 7.3.6");
    }
}

void check_footer(const GongwenDocument& document, ValidationReport& report) {
    for (const auto& cc : document.footer.cc) {
        if (trim(cc).empty()) {
            report.add(Severity::Error, "抄送机关", "抄送机关名称不能为空", "GB/T 9704-2012 7.4.1");
        }
    }
}

// 插件声明的方向如果被显式指定覆盖了，先在这儿挡一下。
void check_flow_override(const GongwenDocument& document, const plugin::IDocumentPlugin& document_plugin,
                         ValidationReport& report) {
    if (!document.flow_override.has_value()) return;
    const auto& manifest = document_plugin.manifest();
    const auto flow = document.flow();
    if ((manifest.dirs & flow) == 0) {
        report.add(Severity::Error, "行文方向",
                   "「" + std::string(manifest.name) + "」不能用于" + std::string(flow_dir_label(flow)) +
                       "行文；该文种可用方向是「" + std::string(flow_dir_label(manifest.dirs)) + "」",
                   "《党政机关公文处理工作条例》第八条");
    }
}

}  // namespace

ValidationReport validate(const GongwenDocument& document, const FormatSpec& spec) {
    ValidationReport report;

    const auto* document_plugin = plugin::plugin_for(document);
    if (document_plugin == nullptr) {
        report.add(Severity::Error, "文种",
                   document.kind_id.empty()
                       ? std::string("没有指定文种：草稿里缺「文种」一行，或者对应的文种插件没装")
                       : "未知文种「" + document.kind_id + "」：对应的文种插件没装",
                   "");
        return report;
    }

    // 一、插件声明的要素要求：必须有 / 最好有 / 不该有。
    for (const auto& rule : document_plugin->elements()) {
        const bool present = plugin::element_present(document, rule.field);
        const auto label = std::string(plugin::field_label(rule.field));
        switch (rule.requirement) {
            case plugin::Requirement::Required:
                if (!present) report.add(Severity::Error, label, std::string(rule.note), "");
                break;
            case plugin::Requirement::Recommended:
                if (!present) report.add(Severity::Warning, label, std::string(rule.note), "");
                break;
            case plugin::Requirement::Forbidden:
                if (present) report.add(Severity::Warning, label, std::string(rule.note), "");
                break;
        }
    }

    // 二、通用格式检查：只在要素写了的时候查格式。
    check_flow_override(document, *document_plugin, report);
    check_doc_number(document, report);
    check_secrecy(document, report);
    check_copy_number(document, report);
    check_urgency(document, report);
    check_title(document, spec, *document_plugin, report);
    check_dates(document, report);
    check_attachments(document, report);
    check_note(document, report);
    check_footer(document, report);

    // 三、插件自己的规则。
    document_plugin->check(document, spec, report);

    return report;
}

}  // namespace aiw
