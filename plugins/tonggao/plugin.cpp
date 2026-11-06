#include <vector>

#include "aiw/plugin/document_plugin.h"

namespace aiw::plugin {
namespace {

// 通告：在一定范围内公布应当遵守或者周知的事项。
class TonggaoPlugin final : public DocumentPlugin {
public:
    TonggaoPlugin()
        : DocumentPlugin(Manifest{
              .id = "tonggao",
              .name = "通告",
              .dirs = kFlowDown,
              .style = DocStyle::File,
              .sealable = true,
              .single_topic = false,
              .mark_suffix = "",
              .usage = "在一定范围内公布应当遵守或者周知的事项",
              .title_hint = "关于××的通告",
          }) {}

    [[nodiscard]] std::vector<ElementRule> elements() const override {
        auto rules = default_element_rules();
        forbid(rules, Field::Recipient, "通告一般不标主送机关");
        return rules;
    }
};

}  // namespace
}  // namespace aiw::plugin

AIW_REGISTER_DOCUMENT_PLUGIN(aiw::plugin::TonggaoPlugin);
