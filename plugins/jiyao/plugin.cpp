#include <vector>

#include "aiw/plugin/document_plugin.h"

namespace aiw::plugin {
namespace {

// 纪要：记载会议主要情况和议定事项。不标主送机关，不加盖印章。
class JiyaoPlugin final : public DocumentPlugin {
public:
    JiyaoPlugin()
        : DocumentPlugin(Manifest{
              .id = "jiyao",
              .name = "纪要",
              .aliases = {"会议纪要"},
              .dirs = kFlowDown,
              .style = DocStyle::Minutes,
              .sealable = false,
              .single_topic = false,
              .mark_suffix = "会议纪要",
              .usage = "记载会议主要情况和议定事项",
              .title_hint = "XX市人民政府第 1 次常务会议纪要",
          }) {}

    [[nodiscard]] std::vector<ElementRule> elements() const override {
        auto rules = default_element_rules();
        forbid(rules, Field::Recipient, "会议纪要不标主送机关，用发送范围代替");
        set_rule(rules, Field::Seal, Requirement::Forbidden, "会议纪要一般不加盖印章");
        // 纪要一般不编发文字号：既不要求也不禁止，写了就照常查格式。
        drop_rule(rules, Field::DocNumber);
        return rules;
    }
};

}  // namespace
}  // namespace aiw::plugin

AIW_REGISTER_DOCUMENT_PLUGIN(aiw::plugin::JiyaoPlugin);
