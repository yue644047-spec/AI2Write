#include "aiw/core/draft_text.h"

#include <array>
#include <cctype>
#include <sstream>
#include <string_view>
#include <utility>
#include <vector>

#include "aiw/core/document_kind.h"
#include "aiw/core/text.h"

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

// 中文键和英文键都认，统一成一个英文键。
constexpr std::pair<string_view, string_view> kAliases[] = {
    {"文种", "kind"},             {"kind", "kind"},
    {"行文方向", "flow"},         {"flow", "flow"},
    {"份号", "copy_number"},      {"copy_number", "copy_number"},
    {"密级", "secrecy"},          {"secrecy", "secrecy"},
    {"保密期限", "secrecy_period"},
    {"secrecy_period", "secrecy_period"},
    {"紧急程度", "urgency"},      {"urgency", "urgency"},
    {"发文机关标志", "issuer_mark"},
    {"issuer_mark", "issuer_mark"},
    {"发文字号", "doc_number"},   {"doc_number", "doc_number"},
    {"签发人", "signer"},         {"signer", "signer"},
    {"标题", "title"},            {"title", "title"},
    {"主送机关", "recipient"},    {"recipient", "recipient"},
    {"正文", "text"},             {"text", "text"},
    {"附件", "attachment"},       {"attachment", "attachment"},
    {"发文机关署名", "issuer"},   {"issuer", "issuer"},
    {"成文日期", "issued_date"},  {"issued_date", "issued_date"},
    {"附注", "note"},             {"note", "note"},
    {"是否盖章", "sealed"},       {"sealed", "sealed"},
    {"抄送", "cc"},               {"cc", "cc"},
    {"印发机关", "printing_office"},
    {"printing_office", "printing_office"},
    {"印发日期", "printing_date"},
    {"printing_date", "printing_date"},
    {"来源", "source"},           {"source", "source"},
};

string_view canonical_key(string_view key) {
    for (const auto& alias : kAliases) {
        if (alias.first == key) return alias.second;
    }
    return {};
}

std::optional<std::string> as_optional(string_view value) {
    const auto text = trim(value);
    if (text.empty()) return std::nullopt;
    return std::string(text);
}

std::vector<std::string> split_list(string_view value) {
    std::vector<std::string> items;
    std::string current;
    for (std::size_t i = 0; i < value.size();) {
        const auto size = utf8_char_size(value, i);
        const auto ch = value.substr(i, size);
        if (ch == "、" || ch == "，" || ch == "," || ch == "；" || ch == ";") {
            const auto item = trim(current);
            if (!item.empty()) items.emplace_back(item);
            current.clear();
        } else {
            current.append(ch.data(), ch.size());
        }
        i += size;
    }
    const auto item = trim(current);
    if (!item.empty()) items.emplace_back(item);
    return items;
}

std::string join_list(const std::vector<std::string>& items, string_view separator) {
    std::string out;
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (i != 0) out.append(separator);
        out.append(items[i]);
    }
    return out;
}

}  // namespace

ParseResult parse_draft_text(std::string_view text) {
    constexpr string_view kBom = "\xEF\xBB\xBF";
    if (text.starts_with(kBom)) text.remove_prefix(kBom.size());

    ParseResult result;
    auto& document = result.document;
    bool saw_kind = false;
    bool in_body = false;
    std::string body;

    for (auto raw : split_lines(text)) {
        if (!raw.empty() && raw.back() == '\r') raw.remove_suffix(1);
        const auto line = trim(raw);

        if (in_body) {
            if (line == "[/正文]") {
                in_body = false;
                document.body.text = body;
                if (!document.body.text.empty() && document.body.text.back() == '\n') {
                    document.body.text.pop_back();
                }
                continue;
            }
            body.append(raw.data(), raw.size());
            body.push_back('\n');
            continue;
        }

        if (line.empty() || line.starts_with("#")) continue;
        if (line == "[正文]") {
            in_body = true;
            continue;
        }

        std::size_t value_start = 0;
        auto colon = line.find(':');
        if (colon != string_view::npos) {
            value_start = colon + 1;
        } else {
            colon = line.find("：");
            if (colon == string_view::npos) {
                result.problems.add(Severity::Warning, "草稿",
                                    "这一行没有冒号，已跳过：" + std::string(line));
                continue;
            }
            value_start = colon + 3;  // "：" 是 3 字节
        }

        const auto key = trim(line.substr(0, colon));
        const auto value = trim(line.substr(value_start));
        const auto canonical = canonical_key(key);

        if (canonical.empty()) {
            result.problems.add(Severity::Warning, "草稿",
                                "未知字段「" + std::string(key) + "」，已忽略");
            continue;
        }

        if (canonical == "kind") {
            const auto kind = parse_kind(value);
            if (!kind.has_value()) {
                result.problems.add(Severity::Error, "文种", "不认识的文种：" + std::string(value));
            } else {
                document.kind = *kind;
                saw_kind = true;
            }
        } else if (canonical == "flow") {
            if (value.empty()) {
                document.flow_override.reset();
            } else if (const auto flow = parse_flow_dir(value); flow.has_value()) {
                document.flow_override = *flow;
            } else {
                result.problems.add(Severity::Error, "行文方向",
                                    "行文方向只能是「上行」「下行」「平行」");
            }
        } else if (canonical == "copy_number") {
            document.header.copy_number = as_optional(value);
        } else if (canonical == "secrecy") {
            document.header.secrecy = as_optional(value);
        } else if (canonical == "secrecy_period") {
            document.header.secrecy_period = as_optional(value);
        } else if (canonical == "urgency") {
            document.header.urgency = as_optional(value);
        } else if (canonical == "issuer_mark") {
            document.header.issuer_mark = std::string(value);
        } else if (canonical == "doc_number") {
            document.header.doc_number = std::string(value);
        } else if (canonical == "signer") {
            document.header.signer = as_optional(value);
        } else if (canonical == "title") {
            document.body.title = std::string(value);
        } else if (canonical == "recipient") {
            document.body.recipient = std::string(value);
        } else if (canonical == "attachment") {
            if (!value.empty()) document.body.attachments.push_back(Attachment{std::string(value)});
        } else if (canonical == "issuer") {
            document.body.issuer = std::string(value);
        } else if (canonical == "issued_date") {
            if (value.empty()) {
                document.body.issued_date.reset();
            } else if (auto date = CivilDate::parse(value); date.has_value()) {
                document.body.issued_date = *date;
            } else {
                result.problems.add(Severity::Error, "成文日期",
                                    "日期看不懂：" + std::string(value) + "（可写成 2026-11-06）");
            }
        } else if (canonical == "note") {
            document.body.note = as_optional(value);
        } else if (canonical == "sealed") {
            if (value == "是" || value == "true" || value == "1" || value == "yes") {
                document.sealed = true;
            } else if (value == "否" || value == "false" || value == "0" || value == "no") {
                document.sealed = false;
            } else if (!value.empty()) {
                result.problems.add(Severity::Warning, "是否盖章",
                                    "只认「是」或「否」，已按「是」处理");
            }
        } else if (canonical == "cc") {
            for (const auto& item : split_list(value)) document.footer.cc.push_back(item);
        } else if (canonical == "printing_office") {
            document.footer.printing_office = std::string(value);
        } else if (canonical == "printing_date") {
            if (value.empty()) {
                document.footer.printing_date.reset();
            } else if (auto date = CivilDate::parse(value); date.has_value()) {
                document.footer.printing_date = *date;
            } else {
                result.problems.add(Severity::Error, "印发日期",
                                    "日期看不懂：" + std::string(value));
            }
        } else if (canonical == "source") {
            document.source = std::string(value);
        }
    }

    if (in_body) {
        result.problems.add(Severity::Error, "正文", "「[正文]」没有用「[/正文]」闭合");
    }
    if (!saw_kind) {
        result.problems.add(Severity::Error, "文种", "草稿里缺少「文种」一行");
    }

    return result;
}

std::string write_draft_text(const GongwenDocument& document) {
    std::ostringstream out;
    const auto put = [&out](string_view key, string_view value) {
        out << key << ": " << value << '\n';
    };

    out << "# 公文草稿（.gwd）\n";
    put("文种", kind_info(document.kind).name);
    put("行文方向", document.flow_override.has_value() ? flow_dir_label(document.flow()) : string_view{});
    put("份号", document.header.copy_number.value_or(std::string{}));
    put("密级", document.header.secrecy.value_or(std::string{}));
    put("保密期限", document.header.secrecy_period.value_or(std::string{}));
    put("紧急程度", document.header.urgency.value_or(std::string{}));
    put("发文机关标志", document.header.issuer_mark);
    put("发文字号", document.header.doc_number);
    put("签发人", document.header.signer.value_or(std::string{}));
    put("标题", document.body.title);
    put("主送机关", document.body.recipient);
    for (const auto& attachment : document.body.attachments) {
        put("附件", attachment.name);
    }
    put("发文机关署名", document.body.issuer);
    put("成文日期", document.body.issued_date.has_value() ? document.body.issued_date->to_string()
                                                          : std::string{});
    put("附注", document.body.note.value_or(std::string{}));
    put("是否盖章", document.sealed ? "是" : "否");
    put("抄送", join_list(document.footer.cc, "、"));
    put("印发机关", document.footer.printing_office);
    put("印发日期", document.footer.printing_date.has_value()
                        ? document.footer.printing_date->to_string()
                        : std::string{});

    out << "[正文]\n";
    out << document.body.text;
    if (!document.body.text.empty() && !document.body.text.ends_with('\n')) out << '\n';
    out << "[/正文]\n";

    return out.str();
}

std::string draft_scaffold(DocumentKind kind, CivilDate today) {
    const auto& info = kind_info(kind);
    const auto defaults = scaffold(kind);
    std::ostringstream out;
    out << "# 公文草稿（.gwd）\n";
    out << "# 文种：" << info.name << "\n";
    out << "# 适用范围：" << info.usage << "\n";
    out << "# 用法：一行一个「键: 值」，冒号半角全角都行；正文夹在 [正文] 与 [/正文] 之间；"
           "# 开头是注释。\n";
    out << "# 写完用 aiw check 这个文件 自检，用 aiw preview 看版面。\n";
    out << "\n";
    out << "文种: " << info.name << "\n";
    out << "行文方向: " << (info.dirs == kFlowUp || info.dirs == kFlowDown || info.dirs == kFlowParallel
                                ? flow_dir_label(info.dirs)
                                : std::string_view(""))
        << "\n";
    out << "# 份号：涉密公文用 6 位数字，如 000001\n";
    out << "份号: \n";
    out << "# 密级：绝密 / 机密 / 秘密\n";
    out << "密级: \n";
    out << "# 保密期限：如 1年\n";
    out << "保密期限: \n";
    out << "# 紧急程度：特急 / 加急\n";
    out << "紧急程度: \n";
    out << "发文机关标志: " << defaults.header.issuer_mark << "\n";
    out << "# 发文字号：机关代字 + 六角括号年份 + 顺序号，如 XX府发〔2026〕1号\n";
    out << "发文字号: \n";
    out << "# 签发人：上行文必填，写签发人姓名\n";
    out << "签发人: \n";
    out << "# 标题：发文机关 + 关于××的 + 文种\n";
    out << "标题: ";
    if (kind == DocumentKind::Mingling) {
        out << "XX市人民政府令";
    } else if (kind == DocumentKind::Jiyao) {
        out << "XX市人民政府第 1 次常务会议纪要";
    } else {
        out << "关于××××的" << info.name;
    }
    out << "\n";
    out << "主送机关: \n";
    out << "# 附件：有几个写几行，不带「附件：」前缀\n";
    out << "附件: \n";
    out << "发文机关署名: " << defaults.body.issuer << "\n";
    out << "成文日期: " << today.to_string() << "\n";
    out << "# 附注：用圆括号括入，如 （此件公开发布）\n";
    out << "附注: \n";
    out << "是否盖章: " << (info.sealable ? "是" : "否") << "\n";
    out << "# 抄送：多个用顿号隔开\n";
    out << "抄送: \n";
    out << "印发机关: " << defaults.footer.printing_office << "\n";
    out << "印发日期: " << today.to_string() << "\n";
    out << "[正文]\n";
    out << "\n";
    out << "[/正文]\n";
    return out.str();
}

}  // namespace aiw
