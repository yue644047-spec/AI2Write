#include <initializer_list>
#include <string>
#include <string_view>

#include "aiw/core/document_kind.h"
#include "aiw/core/text.h"
#include "aiw/module/module.h"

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

bool contains_any(string_view hay, std::initializer_list<string_view> needles) {
    for (const auto needle : needles) {
        if (hay.find(needle) != string_view::npos) return true;
    }
    return false;
}

// 行文规则模块：只管"这个文种能不能这么发"，格式细节交给核心校验。
class FormalRulesModule final : public IModule {
public:
    std::string_view id() const override { return "formal-rules"; }
    std::string_view name() const override { return "行文规则"; }
    std::string_view summary() const override {
        return "查文种与行文方向是否对得上、上行下行口吻是否混用、批复和纪要是否写错对象";
    }

    void check(const GongwenDocument& document, const FormatSpec&, ValidationReport& report) const override {
        const auto& info = kind_info(document.kind);
        const auto flow = document.flow();
        const auto text = trim(document.body.text);
        const auto recipient = trim(document.body.recipient);

        // 1. 明确指定的行文方向，该文种支不支持。
        if (document.flow_override.has_value() && (info.dirs & flow) == 0) {
            report.add(Severity::Error, "行文方向",
                       "「" + std::string(info.name) + "」不能用于" + std::string(flow_dir_label(flow)) +
                           "行文；该文种可用方向是「" + std::string(flow_dir_label(info.dirs)) + "」",
                       "《党政机关公文处理工作条例》第八条");
        }

        // 2. 上行文别用下行口吻。
        if ((flow & kFlowUp) != 0 &&
            contains_any(text, {"请遵照执行", "请认真贯彻执行", "请抓好落实", "特此通知"})) {
            report.add(Severity::Warning, "正文",
                       "上行文里出现「请遵照执行」这类下行口吻，请确认文种是否合适",
                       "《党政机关公文处理工作条例》第十四条");
        }

        // 3. 下行文别用请示口吻（批复本身是答复，不在此列）。
        if ((flow & kFlowDown) != 0 && document.kind != DocumentKind::Pifu &&
            contains_any(text, {"妥否，请批复", "请予审批"})) {
            report.add(Severity::Warning, "正文",
                       "下行文里出现请示口吻，需要上级答复时应改用「请示」",
                       "《党政机关公文处理工作条例》第十五条");
        }

        // 4. 批复只主送提出请示的机关。
        if (document.kind == DocumentKind::Pifu && contains_any(recipient, {"、", "，", ","})) {
            report.add(Severity::Warning, "主送机关", "批复一般只主送提出请示的那个机关",
                       "《党政机关公文处理工作条例》第八条");
        }

        // 5. 纪要不标主送机关。
        if (document.kind == DocumentKind::Jiyao && !recipient.empty()) {
            report.add(Severity::Warning, "主送机关", "会议纪要不标主送机关，用发送范围代替",
                       "GB/T 9704-2012 7.3.1");
        }

        // 6. 公告、公报、通告一般不写主送机关。
        if ((document.kind == DocumentKind::Gonggao || document.kind == DocumentKind::Gongbao ||
             document.kind == DocumentKind::Tonggao) &&
            !recipient.empty()) {
            report.add(Severity::Info, "主送机关", "公告、公报、通告一般不写主送机关",
                       "GB/T 9704-2012 7.3.1");
        }

        // 7. 上行文抄送范围要收着点，请示尤其不能抄送下级。
        if ((flow & kFlowUp) != 0 && !document.footer.cc.empty()) {
            report.add(Severity::Info, "抄送机关", "上行文抄送范围要慎重；请示不得抄送下级机关",
                       "《党政机关公文处理工作条例》第十五条");
        }
    }
};

}  // namespace

AIW_REGISTER_MODULE(FormalRulesModule);

}  // namespace aiw
