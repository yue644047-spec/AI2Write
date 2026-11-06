#include <vector>

#include "aiw/plugin/document_plugin.h"

namespace aiw::plugin {
namespace {

// 决定：对重要事项作出决策和部署、奖惩有关单位和人员。
class JuedingPlugin final : public DocumentPlugin {
public:
    JuedingPlugin()
        : DocumentPlugin(Manifest{
              .id = "jueding",
              .name = "决定",
              .dirs = kFlowDown,
              .style = DocStyle::File,
              .sealable = true,
              .single_topic = false,
              .mark_suffix = "文件",
              .usage = "对重要事项作出决策和部署、奖惩有关单位和人员、变更或撤销下级机关不适当的决定事项",
              .title_hint = "关于××的决定",
          }) {}

    [[nodiscard]] std::vector<ElementRule> elements() const override {
        auto rules = default_element_rules();
        recommend(rules, Field::Recipient, "未标主送机关，请确认受文单位");
        return rules;
    }
};

}  // namespace
}  // namespace aiw::plugin

AIW_REGISTER_DOCUMENT_PLUGIN(aiw::plugin::JuedingPlugin);
