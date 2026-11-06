#include <vector>

#include "aiw/plugin/document_plugin.h"

namespace aiw::plugin {
namespace {

// 意见：对重要问题提出见解和处理办法。可上行、下行、平行，所以要指定方向。
class YijianPlugin final : public DocumentPlugin {
public:
    YijianPlugin()
        : DocumentPlugin(Manifest{
              .id = "yijian",
              .name = "意见",
              .dirs = static_cast<std::uint8_t>(kFlowUp | kFlowDown | kFlowParallel),
              .style = DocStyle::File,
              .sealable = true,
              .single_topic = false,
              .mark_suffix = "文件",
              .usage = "对重要问题提出见解和处理办法",
              .title_hint = "关于××的意见",
          }) {}

    [[nodiscard]] std::vector<ElementRule> elements() const override {
        auto rules = default_element_rules();
        recommend(rules, Field::Recipient, "未标主送机关，请确认受文单位");
        return rules;
    }

    void check(const GongwenDocument& document, const FormatSpec&, ValidationReport& report) const override {
        if (!document.flow_override.has_value()) {
            report.add(Severity::Info, "文种", "「意见」可上行、下行、平行，建议在草稿里写明行文方向",
                       "《党政机关公文处理工作条例》第八条");
        }
    }
};

}  // namespace
}  // namespace aiw::plugin

AIW_REGISTER_DOCUMENT_PLUGIN(aiw::plugin::YijianPlugin);
