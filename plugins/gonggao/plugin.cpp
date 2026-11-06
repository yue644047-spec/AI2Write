#include <vector>

#include "aiw/plugin/document_plugin.h"

namespace aiw::plugin {
namespace {

// 公告：向国内外宣布重要事项或者法定事项。
class GonggaoPlugin final : public DocumentPlugin {
public:
    GonggaoPlugin()
        : DocumentPlugin(Manifest{
              .id = "gonggao",
              .name = "公告",
              .dirs = kFlowDown,
              .style = DocStyle::File,
              .sealable = true,
              .single_topic = false,
              .mark_suffix = "",
              .usage = "向国内外宣布重要事项或者法定事项",
              .title_hint = "关于××的公告",
          }) {}

    [[nodiscard]] std::vector<ElementRule> elements() const override {
        auto rules = default_element_rules();
        forbid(rules, Field::Recipient, "公告一般不标主送机关");
        return rules;
    }
};

}  // namespace
}  // namespace aiw::plugin

AIW_REGISTER_DOCUMENT_PLUGIN(aiw::plugin::GonggaoPlugin);
