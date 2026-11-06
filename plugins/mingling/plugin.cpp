#include <vector>

#include "aiw/plugin/document_plugin.h"

namespace aiw::plugin {
namespace {

// 命令（令）：公布行政法规和规章、宣布施行重大强制性措施等。
class MinglingPlugin final : public DocumentPlugin {
public:
    MinglingPlugin()
        : DocumentPlugin(Manifest{
              .id = "mingling",
              .name = "命令（令）",
              .aliases = {"命令", "令"},
              .dirs = kFlowDown,
              .style = DocStyle::File,
              .sealable = true,
              .single_topic = false,
              .mark_suffix = "文件",
              .usage = "公布行政法规和规章、宣布施行重大强制性措施、批准授予和晋升衔级、嘉奖有关单位和人员",
              .title_hint = "XX市人民政府令",
          }) {}

    [[nodiscard]] std::vector<ElementRule> elements() const override {
        auto rules = default_element_rules();
        forbid(rules, Field::Recipient, "命令（令）一般不标主送机关");
        recommend(rules, Field::Signer, "命令（令）一般由领导人签署，请补签发人");
        return rules;
    }
};

}  // namespace
}  // namespace aiw::plugin

AIW_REGISTER_DOCUMENT_PLUGIN(aiw::plugin::MinglingPlugin);
