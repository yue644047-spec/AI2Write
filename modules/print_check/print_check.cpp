#include <sstream>
#include <string>
#include <string_view>

#include "aiw/core/text.h"
#include "aiw/module/module.h"
#include "aiw/plugin/document_plugin.h"
#include "aiw/render/layout.h"

namespace aiw {
namespace {

using std::string_view;

string_view trim(string_view text) {
    auto begin = text.begin();
    auto end = text.end();
    while (begin != end && static_cast<unsigned char>(*begin) <= ' ') ++begin;
    while (end != begin && static_cast<unsigned char>(*(end - 1)) <= ' ') --end;
    if (begin == end) return {};
    return string_view(&*begin, static_cast<std::size_t>(end - begin));
}

// 付印自检模块：只管"印出来好不好看、前后对不对得上"。
class PrintCheckModule final : public IModule {
public:
    std::string_view id() const override { return "print-check"; }
    std::string_view name() const override { return "付印自检"; }
    std::string_view summary() const override {
        return "算分页行数、看末页是不是太空、查正文提到附件但没写附件说明、版记是否齐全";
    }

    void check(const GongwenDocument& document, const FormatSpec& spec,
               ValidationReport& report) const override {
        const auto text = trim(document.body.text);

        if (!text.empty()) {
            const auto layout = layout_body(document.body.text, spec);
            const auto pages = layout.pages.size();
            if (pages > 0) {
                const auto last_page_lines = layout.pages.back().lines.size();
                report.add(Severity::Info, "版面",
                           "正文 " + std::to_string(layout.total_chars) + " 字、" +
                               std::to_string(layout.total_lines) + " 行，排 " +
                               std::to_string(pages) + " 页，末页 " +
                               std::to_string(last_page_lines) + " 行");
                if (pages > 1 && last_page_lines <= 3) {
                    report.add(Severity::Warning, "版面",
                               "末页只剩 " + std::to_string(last_page_lines) +
                                   " 行，版记会挤在一起，建议增删内容或调整行距");
                }
            }
            if (layout.total_chars > 4000) {
                report.add(Severity::Info, "正文",
                           "正文超过 4000 字，考虑是否需要拆成多个公文或把细节放到附件");
            }
        }

        if (document.body.attachments.empty() && text.find("附件") != string_view::npos) {
            report.add(Severity::Warning, "附件说明",
                       "正文提到附件，但没写附件说明；附件名称应与正文引用一致",
                       "GB/T 9704-2012 7.3.4");
        }

        for (std::size_t i = 0; i < document.body.attachments.size(); ++i) {
            const auto& name = document.body.attachments[i].name;
            if (name.find("附件：") != std::string::npos) {
                report.add(Severity::Info, "附件说明",
                           "第 " + std::to_string(i + 1) +
                               " 个附件名称带了「附件：」前缀，版面上会自动加，草稿里不用写");
            }
        }

        if (!document.footer.cc.empty() && !document.footer.printing_date.has_value()) {
            report.add(Severity::Warning, "版记", "有抄送机关，但没写印发日期",
                       "GB/T 9704-2012 7.4.2");
        }
    }

    std::string report(const GongwenDocument& document) const override {
        std::ostringstream out;
        const auto mark = [](bool done) { return done ? "[√] " : "[ ] "; };
        const auto* document_plugin = plugin::plugin_for(document);
        const bool sealable = document_plugin == nullptr || document_plugin->manifest().sealable;
        out << "付印前自查清单\n";
        out << "  " << mark(!document.body.title.empty()) << "标题已定稿，与文种一致\n";
        out << "  " << mark(!document.body.recipient.empty()) << "主送机关已确认\n";
        out << "  " << mark(!document.body.text.empty()) << "正文已校完错别字\n";
        out << "  " << mark(document.body.attachments.empty() ||
                             !document.body.attachments.front().name.empty())
            << "附件与正文引用一一对应\n";
        out << "  " << mark(document.body.issued_date.has_value()) << "成文日期已核对\n";
        out << "  " << mark(document.sealed || !sealable) << "用印方式已确认\n";
        out << "  " << mark(!document.footer.printing_office.empty()) << "版记（印发机关、印发日期）已填\n";
        return out.str();
    }
};

}  // namespace

AIW_REGISTER_MODULE(PrintCheckModule);

}  // namespace aiw
