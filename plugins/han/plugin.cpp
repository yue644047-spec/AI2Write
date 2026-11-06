#include <string>
#include <vector>

#include "aiw/plugin/document_plugin.h"

namespace aiw::plugin {
namespace {

// 函：不相隶属机关之间商洽工作、询问和答复问题、请求批准和答复审批事项。
// 用信函式版头，一般不标"文件"二字。
class HanPlugin final : public DocumentPlugin {
public:
    HanPlugin()
        : DocumentPlugin(Manifest{
              .id = "han",
              .name = "函",
              .aliases = {"函件"},
              .dirs = kFlowParallel,
              .style = DocStyle::Letter,
              .sealable = true,
              .single_topic = false,
              .mark_suffix = "",
              .usage = "不相隶属机关之间商洽工作、询问和答复问题、请求批准和答复审批事项",
              .title_hint = "关于××的函",
          }) {}

    [[nodiscard]] std::vector<ElementRule> elements() const override {
        auto rules = default_element_rules();
        require(rules, Field::Recipient, "函必须写明主送机关");
        return rules;
    }

    void check(const GongwenDocument& document, const FormatSpec&, ValidationReport& report) const override {
        if (document.header.issuer_mark.ends_with("文件")) {
            report.add(Severity::Warning, "发文机关标志", "函一般用信函式版头，不标「文件」二字",
                       "GB/T 9704-2012 7.2.4");
        }
    }
};

}  // namespace
}  // namespace aiw::plugin

AIW_REGISTER_DOCUMENT_PLUGIN(aiw::plugin::HanPlugin);
