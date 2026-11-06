#include <initializer_list>
#include <string>
#include <string_view>

#include "aiw/core/flow.h"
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

// 行文规则模块：只管跨文种的口吻和抄送范围。
// 文种专属规则写在对应的文种插件里（plugins/<id>/plugin.cpp），这里不重复。
class FormalRulesModule final : public IModule {
public:
    std::string_view id() const override { return "formal-rules"; }
    std::string_view name() const override { return "行文规则"; }
    std::string_view summary() const override {
        return "查上行下行的口吻是否混用、上行文的抄送范围是否越界";
    }

    void check(const GongwenDocument& document, const FormatSpec&, ValidationReport& report) const override {
        const auto flow = document.flow();
        const auto text = trim(document.body.text);

        if ((flow & kFlowUp) != 0 &&
            contains_any(text, {"请遵照执行", "请认真贯彻执行", "请抓好落实", "特此通知"})) {
            report.add(Severity::Warning, "正文",
                       "上行文里出现「请遵照执行」这类下行口吻，请确认文种是否合适",
                       "《党政机关公文处理工作条例》第十四条");
        }

        if ((flow & kFlowDown) != 0 && contains_any(text, {"妥否，请批复", "请予审批"})) {
            report.add(Severity::Warning, "正文",
                       "下行文里出现请示口吻，需要上级答复时应改用「请示」",
                       "《党政机关公文处理工作条例》第十五条");
        }

        if ((flow & kFlowUp) != 0 && !document.footer.cc.empty()) {
            report.add(Severity::Info, "抄送机关", "上行文抄送范围要慎重，别把下级拉进来",
                       "《党政机关公文处理工作条例》第十五条");
        }
    }
};

}  // namespace

AIW_REGISTER_MODULE(FormalRulesModule);

}  // namespace aiw
