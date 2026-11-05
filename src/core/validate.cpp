#include "aiw/core/validate.h"

#include <algorithm>
#include <cctype>
#include <initializer_list>
#include <sstream>
#include <string_view>
#include <vector>

#include "aiw/core/document_kind.h"
#include "aiw/core/text.h"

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
constexpr string_view kBasisSigner = "GB/T 9704-2012 7.2.5";
constexpr string_view kBasisTitle = "GB/T 9704-2012 7.3.1";
constexpr string_view kBasisBody = "GB/T 9704-2012 7.3.3";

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

// 标题结尾应与文种一致："关于……的通知"。
bool title_matches_kind(DocumentKind kind, string_view title) {
    if (kind == DocumentKind::Mingling) {
        return title.ends_with("命令") || title.ends_with("令");
    }
    return title.ends_with(kind_info(kind).name);
}

// 公告、公报、通告、决议、纪要、命令这几类一般不写主送机关。
bool needs_recipient(DocumentKind kind) {
    switch (kind) {
        case DocumentKind::Gongbao:
        case DocumentKind::Gonggao:
        case DocumentKind::Tonggao:
        case DocumentKind::Jueyi:
        case DocumentKind::Jiyao:
        case DocumentKind::Mingling: return false;
        default: return true;
    }
}

void check_doc_number(const GongwenDocument& document, ValidationReport& report) {
    const auto number = trim(document.header.doc_number);
    if (number.empty()) {
        report.add(Severity::Error, "发文字号", "缺少发文字号", std::string(kBasisNumber));
        return;
    }
    if (contains_any(number, {"[", "]", "【", "】", "（", "）"})) {
        report.add(Severity::Error, "发文字号", "年份要用六角括号〔〕括入，不能用方括号或圆括号",
                   std::string(kBasisNumber));
    }
    const auto open = number.find(kOpenYear);
    const auto close = number.find(kCloseYear);
    if (open == string_view::npos || close == string_view::npos || close < open + kOpenYear.size()) {
        report.add(Severity::Error, "发文字号",
                   "格式应为「机关代字〔年份〕序号」，例如 XX府发〔2026〕1号", std::string(kBasisNumber));
        return;
    }

    const auto organ = number.substr(0, open);
    const auto year_text = number.substr(open + kOpenYear.size(), close - open - kOpenYear.size());
    const auto serial = number.substr(close + kCloseYear.size());

    if (trim(organ).empty()) {
        report.add(Severity::Error, "发文字号", "缺少机关代字", std::string(kBasisNumber));
    }
    if (!is_digits(year_text) || year_text.size() != 4) {
        report.add(Severity::Error, "发文字号", "年份要写全称，用 4 位阿拉伯数字", std::string(kBasisNumber));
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
        report.add(Severity::Warning, "发文字号", "发文顺序号后应加「号」字", std::string(kBasisNumber));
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

void check_header(const GongwenDocument& document, ValidationReport& report) {
    const auto& header = document.header;
    const auto& info = kind_info(document.kind);

    const auto mark = trim(header.issuer_mark);
    if (mark.empty()) {
        report.add(Severity::Error, "发文机关标志", "缺少发文机关标志", "GB/T 9704-2012 7.2.4");
    } else {
        if (!info.mark_suffix.empty() && !mark.ends_with(info.mark_suffix)) {
            report.add(Severity::Info, "发文机关标志",
                       "「" + std::string(info.name) + "」的发文机关标志一般以「" +
                           std::string(info.mark_suffix) + "」结尾",
                       "GB/T 9704-2012 7.2.4");
        }
        if (info.style == DocStyle::Letter && mark.ends_with("文件")) {
            report.add(Severity::Warning, "发文机关标志",
                       "函一般用信函式版头，不标「文件」二字", "GB/T 9704-2012 7.2.4");
        }
    }

    check_doc_number(document, report);

    if (header.copy_number.has_value()) {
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

    if (header.secrecy.has_value()) {
        const auto secrecy = trim(*header.secrecy);
        if (!is_one_of(secrecy, {"绝密", "机密", "秘密"})) {
            report.add(Severity::Error, "密级", "密级只能是「绝密」「机密」「秘密」之一，用 3 号黑体",
                       std::string(kBasisSecrecy));
        }
        if (!header.secrecy_period.has_value() || trim(*header.secrecy_period).empty()) {
            report.add(Severity::Info, "保密期限",
                       "未标保密期限；涉密公文一般标注，如「秘密★1年」", std::string(kBasisSecrecy));
        }
    }

    if (header.urgency.has_value()) {
        const auto urgency = trim(*header.urgency);
        if (!is_one_of(urgency, {"特提", "特急", "加急", "平急"})) {
            report.add(Severity::Error, "紧急程度", "紧急程度只能标「特急」或「加急」（电报加「特提」「平急」）",
                       "GB/T 9704-2012 7.2.3");
        }
    }

    const bool up = (document.flow() & kFlowUp) != 0;
    const auto signer = header.signer.has_value() ? trim(*header.signer) : string_view{};
    if (up && signer.empty()) {
        report.add(Severity::Error, "签发人", "上行文必须标注签发人：在发文字号右侧空一字标「签发人：姓名」",
                   std::string(kBasisSigner));
    }
    if (!up && !signer.empty() && document.kind != DocumentKind::Mingling) {
        report.add(Severity::Info, "签发人", "下行文一般不标注签发人", std::string(kBasisSigner));
    }
}

void check_body(const GongwenDocument& document, const FormatSpec& spec, ValidationReport& report) {
    const auto& body = document.body;

    // 标题
    const auto title = trim(body.title);
    if (title.empty()) {
        report.add(Severity::Error, "标题", "缺少标题：一般写「发文机关＋关于××的＋文种」",
                   std::string(kBasisTitle));
    } else {
        if (contains_any(title, {"。", "；", "！", "？"})) {
            report.add(Severity::Warning, "标题", "标题一般不用标点符号（法规、规章名称加书名号除外）",
                       std::string(kBasisTitle));
        }
        const auto limit = static_cast<std::size_t>(spec.type.chars_per_line) * 3;
        if (utf8_length(title) > limit) {
            report.add(Severity::Warning, "标题",
                       "标题超过 3 行（每行 " + std::to_string(spec.type.chars_per_line) +
                           " 字），建议压缩到 " + std::to_string(limit) + " 字以内",
                       std::string(kBasisTitle));
        }
        if (utf8_length(title) >= 4 && !title_matches_kind(document.kind, title)) {
            report.add(Severity::Warning, "标题",
                       "标题结尾应与文种一致，当前文种是「" + std::string(kind_info(document.kind).name) +
                           "」",
                       std::string(kBasisTitle));
        }
    }

    // 主送机关
    const auto recipient = trim(body.recipient);
    const bool up = (document.flow() & kFlowUp) != 0;
    if (recipient.empty()) {
        if (up) {
            report.add(Severity::Error, "主送机关", "上行文必须标注主送机关",
                       "GB/T 9704-2012 7.3.1");
        } else if (needs_recipient(document.kind)) {
            report.add(Severity::Warning, "主送机关", "未标主送机关，请确认受文单位",
                       "GB/T 9704-2012 7.3.1");
        }
    }
    if (document.kind == DocumentKind::Qingshi && contains_any(recipient, {"、", "，", ","})) {
        report.add(Severity::Error, "主送机关", "请示应当一文一事、只主送一个机关，不要多头主送",
                   "《党政机关公文处理工作条例》第十五条");
    }

    // 正文
    const auto text = trim(body.text);
    if (text.empty()) {
        report.add(Severity::Error, "正文", "缺少正文", std::string(kBasisBody));
    }
    if (document.kind == DocumentKind::Baogao &&
        contains_any(text, {"请批复", "请批示", "请批准", "请予审批", "妥否，请"})) {
        report.add(Severity::Error, "正文", "报告不得夹带请示事项，需要上级答复的应改用「请示」",
                   "《党政机关公文处理工作条例》第十五条");
    }

    // 附件说明
    for (const auto& attachment : body.attachments) {
        if (trim(attachment.name).empty()) {
            report.add(Severity::Error, "附件说明", "附件名称不能为空", "GB/T 9704-2012 7.3.4");
        }
    }
    if (!body.attachments.empty() && !text.empty() && text.find("附件") == string_view::npos) {
        report.add(Severity::Info, "附件说明", "正文未提及附件，请确认附件说明与正文对应",
                   "GB/T 9704-2012 7.3.4");
    }

    // 发文机关署名与成文日期
    if (trim(body.issuer).empty()) {
        report.add(Severity::Warning, "发文机关署名", "缺少发文机关署名", "GB/T 9704-2012 7.3.5");
    }
    if (!body.issued_date.has_value()) {
        report.add(Severity::Error, "成文日期", "缺少成文日期", "GB/T 9704-2012 7.3.5");
    } else if (!body.issued_date->valid()) {
        report.add(Severity::Error, "成文日期",
                   "成文日期无效；年月日用阿拉伯数字，不补零，如 2026年11月6日", "GB/T 9704-2012 7.3.5");
    }

    if (body.note.has_value()) {
        const auto note = trim(*body.note);
        if (!note.empty() && !note.starts_with("（") && !note.starts_with("(")) {
            report.add(Severity::Warning, "附注", "附注用圆括号括入，如「（此件公开发布）」",
                       "GB/T 9704-2012 7.3.6");
        }
    }

    // 印章
    const auto& info = kind_info(document.kind);
    if (!info.sealable && document.sealed) {
        report.add(Severity::Warning, "印章", "会议纪要一般不加盖印章", "GB/T 9704-2012 7.3.5");
    }
    if (info.sealable && !document.sealed) {
        report.add(Severity::Info, "印章", "未加盖印章，请确认是否用于不盖章的场合",
                   "GB/T 9704-2012 7.3.5");
    }
}

void check_footer(const GongwenDocument& document, ValidationReport& report) {
    const auto& footer = document.footer;
    for (const auto& cc : footer.cc) {
        if (trim(cc).empty()) {
            report.add(Severity::Error, "抄送机关", "抄送机关名称不能为空", "GB/T 9704-2012 7.4.1");
        }
    }
    if (!footer.cc.empty() && trim(footer.printing_office).empty()) {
        report.add(Severity::Warning, "版记", "有抄送机关时应标注印发机关和印发日期",
                   "GB/T 9704-2012 7.4.2");
    }
    if (trim(footer.printing_office).empty()) {
        report.add(Severity::Info, "版记", "未标注印发机关，末页版记可能不完整",
                   "GB/T 9704-2012 7.4.2");
    }
    if (footer.printing_date.has_value() && !footer.printing_date->valid()) {
        report.add(Severity::Error, "印发日期", "印发日期无效", "GB/T 9704-2012 7.4.2");
    }
}

}  // namespace

ValidationReport validate(const GongwenDocument& document, const FormatSpec& spec) {
    ValidationReport report;

    const auto& info = kind_info(document.kind);
    int flow_bits = 0;
    if ((info.dirs & kFlowUp) != 0) ++flow_bits;
    if ((info.dirs & kFlowDown) != 0) ++flow_bits;
    if ((info.dirs & kFlowParallel) != 0) ++flow_bits;

    if (flow_bits > 1 && !document.flow_override.has_value()) {
        report.add(Severity::Info, "文种",
                   "「" + std::string(info.name) + "」可上行、下行、平行，建议在草稿里写明行文方向");
    }

    check_header(document, report);
    check_body(document, spec, report);
    check_footer(document, report);

    return report;
}

}  // namespace aiw
