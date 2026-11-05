#include "aiw/render/preview.h"

#include <algorithm>
#include <sstream>
#include <string>
#include <vector>

#include "aiw/core/document_kind.h"
#include "aiw/core/text.h"
#include "aiw/render/layout.h"

namespace aiw {
namespace {

using std::string_view;

std::string repeat(string_view unit, std::size_t times) {
    std::string out;
    out.reserve(unit.size() * times);
    for (std::size_t i = 0; i < times; ++i) out.append(unit);
    return out;
}

std::string missing_if_empty(const std::string& value) {
    return value.empty() ? "（缺）" : value;
}

std::string optional_text(const std::optional<std::string>& value) {
    if (!value.has_value() || value->empty()) return "（缺）";
    return *value;
}

// 右对齐，右侧再留 trailing 格空白（发文机关署名、成文日期用）。
std::string right_align(string_view text, std::size_t width, std::size_t trailing = 0) {
    const auto occupied = display_width(text) + trailing;
    std::string out;
    if (occupied < width) out.append(width - occupied, ' ');
    out.append(text);
    out.append(trailing, ' ');
    return out;
}

std::string first_line_preview(const std::string& text, std::size_t limit) {
    std::size_t used = 0;
    std::size_t index = 0;
    while (index < text.size() && used < limit) {
        index += utf8_char_size(text, index);
        ++used;
    }
    std::string out = text.substr(0, index);
    if (index < text.size()) out += "…";
    return out;
}

}  // namespace

std::string render_element_list(const GongwenDocument& document) {
    std::ostringstream out;
    const auto& info = kind_info(document.kind);
    const auto row = [&out](string_view label, const std::string& value) {
        out << pad_right(label, 12) << "  " << value << '\n';
    };

    out << pad_right("文种", 12) << "  " << info.name << "（" << flow_dir_label(document.flow())
        << "行文）\n";

    out << "\n【版头】\n";
    row("份号", optional_text(document.header.copy_number));
    std::string secrecy = optional_text(document.header.secrecy);
    if (document.header.secrecy.has_value() && document.header.secrecy_period.has_value()) {
        secrecy += "★" + *document.header.secrecy_period;
    }
    row("密级", secrecy);
    row("紧急程度", optional_text(document.header.urgency));
    row("发文机关标志", missing_if_empty(document.header.issuer_mark));
    row("发文字号", missing_if_empty(document.header.doc_number));
    row("签发人", optional_text(document.header.signer));

    out << "\n【主体】\n";
    row("标题", missing_if_empty(document.body.title));
    row("主送机关", missing_if_empty(document.body.recipient));
    if (document.body.text.empty()) {
        row("正文", "（缺）");
    } else {
        row("正文", "共 " + std::to_string(utf8_length(document.body.text)) + " 字；" +
                        first_line_preview(document.body.text, 30));
    }
    if (document.body.attachments.empty()) {
        row("附件", "（无）");
    } else {
        std::string attachments;
        for (std::size_t i = 0; i < document.body.attachments.size(); ++i) {
            if (i != 0) attachments += "；";
            attachments += std::to_string(i + 1) + ". " + document.body.attachments[i].name;
        }
        row("附件", attachments);
    }
    row("发文机关署名", missing_if_empty(document.body.issuer));
    row("成文日期",
        document.body.issued_date.has_value() ? document.body.issued_date->to_string() : "（缺）");
    row("附注", optional_text(document.body.note));
    row("印章", document.sealed ? "加盖" : "不加盖");

    out << "\n【版记】\n";
    if (document.footer.cc.empty()) {
        row("抄送", "（无）");
    } else {
        std::string cc;
        for (std::size_t i = 0; i < document.footer.cc.size(); ++i) {
            if (i != 0) cc += "、";
            cc += document.footer.cc[i];
        }
        row("抄送", cc);
    }
    row("印发机关", missing_if_empty(document.footer.printing_office));
    row("印发日期", document.footer.printing_date.has_value()
                        ? document.footer.printing_date->to_string()
                        : std::string("（缺）"));

    return out.str();
}

std::string render_text_preview(const GongwenDocument& document, const FormatSpec& spec) {
    const auto per_line = static_cast<std::size_t>(std::max(spec.type.chars_per_line, 1));
    const auto per_page = static_cast<std::size_t>(std::max(spec.type.lines_per_page, 1));
    const auto width = per_line * 2;  // 一行 28 字，终端上是 56 格

    std::vector<std::string> flow;
    const auto& header = document.header;

    if (header.copy_number) flow.push_back(*header.copy_number);
    if (header.secrecy) {
        std::string line = *header.secrecy;
        if (header.secrecy_period) line += "★" + *header.secrecy_period;
        flow.push_back(line);
    }
    if (header.urgency) flow.push_back(*header.urgency);

    flow.emplace_back();
    flow.push_back(center_in(header.issuer_mark, width));
    flow.emplace_back();
    flow.emplace_back();

    {
        std::string line = header.doc_number;
        if (header.signer) {
            const auto signer_text = "签发人：" + *header.signer;
            const auto used = display_width(line);
            const auto signer_width = display_width(signer_text);
            if (used + signer_width + 2 < width) line.append(width - used - signer_width, ' ');
            line += signer_text;
        }
        flow.push_back(line);
    }
    flow.push_back(repeat("─", width));

    for (const auto& line : wrap_text(document.body.title, per_line)) {
        flow.push_back(center_in(line, width));
    }
    if (!document.body.recipient.empty()) flow.push_back(document.body.recipient);
    for (const auto& line :
         wrap_text(document.body.text, per_line, spec.type.paragraph_indent_chars > 0)) {
        flow.push_back(line);
    }

    flow.emplace_back();
    if (!document.body.issuer.empty()) flow.push_back(right_align(document.body.issuer, width, 4));
    if (document.body.issued_date.has_value()) {
        flow.push_back(right_align(document.body.issued_date->to_string(), width, 4));
    }
    if (document.body.note.has_value() && !document.body.note->empty()) {
        flow.push_back("　　" + *document.body.note);
    }

    if (!document.footer.cc.empty() || !document.footer.printing_office.empty()) {
        flow.emplace_back();
        flow.push_back(repeat("─", width));
        if (!document.footer.cc.empty()) {
            std::string line = "　抄送：";
            for (std::size_t i = 0; i < document.footer.cc.size(); ++i) {
                if (i != 0) line += "、";
                line += document.footer.cc[i];
            }
            flow.push_back(line);
        }
        if (!document.footer.printing_office.empty()) {
            std::string line = "　" + document.footer.printing_office + "　　　　　　";
            const auto printing = document.footer.printing_date.has_value()
                                      ? document.footer.printing_date->to_string()
                                      : std::string();
            const auto used = display_width(line) + display_width(printing);
            if (used < width) line.append(width - used, ' ');
            line += printing;
            flow.push_back(line);
        }
    }

    std::ostringstream out;
    out << "======== 文本预览（每行 " << per_line << " 字、每页 " << per_page
        << " 行；这是折行和分页的大致效果，不是最终版面）========\n";

    const auto pages = (flow.size() + per_page - 1) / per_page;
    for (std::size_t page = 0; page < pages; ++page) {
        out << "\n──────── 第 " << (page + 1) << " 页 ────────\n";
        const auto stop = std::min(flow.size(), (page + 1) * per_page);
        for (std::size_t i = page * per_page; i < stop; ++i) out << flow[i] << '\n';
        out << center_in("— " + std::to_string(page + 1) + " —", width) << '\n';
    }

    const auto layout = layout_body(document.body.text, spec);
    out << "\n整篇 " << pages << " 页（每页 " << per_page << " 行）；正文 " << layout.total_chars << " 字、"
        << layout.total_lines << " 行。版心 " << spec.page.body_width_mm() << "mm × "
        << spec.page.body_height_mm() << "mm，行距 "
        << spec.type.line_pitch_mm(spec.page.body_height_mm()) << "mm。\n";

    return out.str();
}

}  // namespace aiw
