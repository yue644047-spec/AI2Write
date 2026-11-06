#include <initializer_list>
#include <string>
#include <string_view>
#include <vector>

#include "aiw/plugin/document_plugin.h"

namespace aiw::plugin {
namespace {

bool contains_any(const std::string& text, std::initializer_list<std::string_view> needles) {
    for (const auto needle : needles) {
        if (text.find(needle) != std::string::npos) return true;
    }
    return false;
}

// 报告：向上级机关汇报工作、反映情况、回复询问。不得夹带请示事项。
class BaogaoPlugin final : public DocumentPlugin {
public:
    BaogaoPlugin()
        : DocumentPlugin(Manifest{
              .id = "baogao",
              .name = "报告",
              .dirs = kFlowUp,
              .style = DocStyle::File,
              .sealable = true,
              .single_topic = false,
              .mark_suffix = "文件",
              .usage = "向上级机关汇报工作、反映情况、回复上级机关的询问",
              .title_hint = "关于××的报告",
          }) {}

    [[nodiscard]] std::vector<ElementRule> elements() const override {
        auto rules = default_element_rules();
        require(rules, Field::Signer, "上行文必须标注签发人：在发文字号右侧空一字标「签发人：姓名」");
        require(rules, Field::Recipient, "报告必须标注主送机关");
        return rules;
    }

    void check(const GongwenDocument& document, const FormatSpec&, ValidationReport& report) const override {
        if (contains_any(document.body.text, {"请批复", "请批示", "请批准", "请予审批", "妥否，请"})) {
            report.add(Severity::Error, "正文", "报告不得夹带请示事项，需要上级答复的应改用「请示」",
                       "《党政机关公文处理工作条例》第十五条");
        }
    }
};

}  // namespace
}  // namespace aiw::plugin

AIW_REGISTER_DOCUMENT_PLUGIN(aiw::plugin::BaogaoPlugin);
