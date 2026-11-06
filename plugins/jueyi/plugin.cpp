#include <vector>

#include "aiw/plugin/document_plugin.h"

namespace aiw::plugin {
namespace {

// 决议：会议讨论通过的重大决策事项。
class JueyiPlugin final : public DocumentPlugin {
public:
    JueyiPlugin()
        : DocumentPlugin(Manifest{
              .id = "jueyi",
              .name = "决议",
              .dirs = kFlowDown,
              .style = DocStyle::File,
              .sealable = true,
              .single_topic = false,
              .mark_suffix = "文件",
              .usage = "会议讨论通过的重大决策事项",
              .title_hint = "关于××的决议",
          }) {}

    [[nodiscard]] std::vector<ElementRule> elements() const override {
        auto rules = default_element_rules();
        forbid(rules, Field::Recipient, "决议一般不标主送机关");
        return rules;
    }
};

}  // namespace
}  // namespace aiw::plugin

AIW_REGISTER_DOCUMENT_PLUGIN(aiw::plugin::JueyiPlugin);
