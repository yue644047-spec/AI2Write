#include <vector>

#include "aiw/plugin/document_plugin.h"

namespace aiw::plugin {
namespace {

// 公报：公布重要决定或者重大事项。
class GongbaoPlugin final : public DocumentPlugin {
public:
    GongbaoPlugin()
        : DocumentPlugin(Manifest{
              .id = "gongbao",
              .name = "公报",
              .dirs = kFlowDown,
              .style = DocStyle::File,
              .sealable = true,
              .single_topic = false,
              .mark_suffix = "",
              .usage = "公布重要决定或者重大事项",
              .title_hint = "××××公报",
          }) {}

    [[nodiscard]] std::vector<ElementRule> elements() const override {
        auto rules = default_element_rules();
        forbid(rules, Field::Recipient, "公报一般不标主送机关");
        return rules;
    }
};

}  // namespace
}  // namespace aiw::plugin

AIW_REGISTER_DOCUMENT_PLUGIN(aiw::plugin::GongbaoPlugin);
