#include <vector>

#include "aiw/plugin/document_plugin.h"

namespace aiw::plugin {
namespace {

// 通知：发布、传达要求下级机关执行和有关单位周知或者执行的事项。
class TongzhiPlugin final : public DocumentPlugin {
public:
    TongzhiPlugin()
        : DocumentPlugin(Manifest{
              .id = "tongzhi",
              .name = "通知",
              .dirs = kFlowDown,
              .style = DocStyle::File,
              .sealable = true,
              .single_topic = false,
              .mark_suffix = "文件",
              .usage = "发布、传达要求下级机关执行和有关单位周知或者执行的事项，批转、转发公文",
              .title_hint = "关于××的通知",
          }) {}

    [[nodiscard]] std::vector<ElementRule> elements() const override {
        auto rules = default_element_rules();
        recommend(rules, Field::Recipient, "未标主送机关，请确认受文单位");
        return rules;
    }
};

}  // namespace
}  // namespace aiw::plugin

AIW_REGISTER_DOCUMENT_PLUGIN(aiw::plugin::TongzhiPlugin);
