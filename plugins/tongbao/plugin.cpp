#include <vector>

#include "aiw/plugin/document_plugin.h"

namespace aiw::plugin {
namespace {

// 通报：表彰先进、批评错误、传达重要精神和告知重要情况。
class TongbaoPlugin final : public DocumentPlugin {
public:
    TongbaoPlugin()
        : DocumentPlugin(Manifest{
              .id = "tongbao",
              .name = "通报",
              .dirs = kFlowDown,
              .style = DocStyle::File,
              .sealable = true,
              .single_topic = false,
              .mark_suffix = "文件",
              .usage = "表彰先进、批评错误、传达重要精神和告知重要情况",
              .title_hint = "关于××的通报",
          }) {}

    [[nodiscard]] std::vector<ElementRule> elements() const override {
        auto rules = default_element_rules();
        recommend(rules, Field::Recipient, "未标主送机关，请确认受文单位");
        return rules;
    }
};

}  // namespace
}  // namespace aiw::plugin

AIW_REGISTER_DOCUMENT_PLUGIN(aiw::plugin::TongbaoPlugin);
