#include <string>
#include <vector>

#include "aiw/plugin/document_plugin.h"

namespace aiw::plugin {
namespace {

bool has_multiple_recipients(const std::string& recipient) {
    return recipient.find("、") != std::string::npos || recipient.find("，") != std::string::npos ||
           recipient.find(",") != std::string::npos;
}

// 批复：答复下级机关请示事项。主送就是提出请示的那个机关。
class PifuPlugin final : public DocumentPlugin {
public:
    PifuPlugin()
        : DocumentPlugin(Manifest{
              .id = "pifu",
              .name = "批复",
              .dirs = kFlowDown,
              .style = DocStyle::File,
              .sealable = true,
              .single_topic = false,
              .mark_suffix = "文件",
              .usage = "答复下级机关请示事项",
              .title_hint = "关于××的批复",
          }) {}

    [[nodiscard]] std::vector<ElementRule> elements() const override {
        auto rules = default_element_rules();
        require(rules, Field::Recipient, "批复必须写明主送机关，即提出请示的机关");
        return rules;
    }

    void check(const GongwenDocument& document, const FormatSpec&, ValidationReport& report) const override {
        if (has_multiple_recipients(document.body.recipient)) {
            report.add(Severity::Warning, "主送机关", "批复一般只主送提出请示的那个机关",
                       "《党政机关公文处理工作条例》第八条");
        }
    }
};

}  // namespace
}  // namespace aiw::plugin

AIW_REGISTER_DOCUMENT_PLUGIN(aiw::plugin::PifuPlugin);
