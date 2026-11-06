#include <vector>

#include "aiw/plugin/document_plugin.h"

namespace aiw::plugin {
namespace {

// 议案：各级人民政府按法律程序向同级人大或其常委会提请审议事项。
class YianPlugin final : public DocumentPlugin {
public:
    YianPlugin()
        : DocumentPlugin(Manifest{
              .id = "yian",
              .name = "议案",
              .dirs = kFlowUp,
              .style = DocStyle::File,
              .sealable = true,
              .single_topic = true,
              .mark_suffix = "文件",
              .usage = "各级人民政府按照法律程序向同级人民代表大会或者其常务委员会提请审议事项",
              .title_hint = "关于××的议案",
          }) {}

    [[nodiscard]] std::vector<ElementRule> elements() const override {
        auto rules = default_element_rules();
        require(rules, Field::Signer, "议案由本级政府首长签署，必须标注签发人");
        require(rules, Field::Recipient, "议案必须写明主送机关（本级人大或其常委会）");
        return rules;
    }
};

}  // namespace
}  // namespace aiw::plugin

AIW_REGISTER_DOCUMENT_PLUGIN(aiw::plugin::YianPlugin);
