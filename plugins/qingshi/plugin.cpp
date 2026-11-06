#include <string>
#include <vector>

#include "aiw/plugin/document_plugin.h"

namespace aiw::plugin {
namespace {

bool has_multiple_recipients(const std::string& recipient) {
    return recipient.find("、") != std::string::npos || recipient.find("，") != std::string::npos ||
           recipient.find(",") != std::string::npos || recipient.find("；") != std::string::npos ||
           recipient.find(";") != std::string::npos;
}

// 请示：向上级机关请求指示、批准。一文一事，只主送一个机关。
class QingshiPlugin final : public DocumentPlugin {
public:
    QingshiPlugin()
        : DocumentPlugin(Manifest{
              .id = "qingshi",
              .name = "请示",
              .dirs = kFlowUp,
              .style = DocStyle::File,
              .sealable = true,
              .single_topic = true,
              .mark_suffix = "文件",
              .usage = "向上级机关请求指示、批准",
              .title_hint = "关于××的请示",
          }) {}

    [[nodiscard]] std::vector<ElementRule> elements() const override {
        auto rules = default_element_rules();
        require(rules, Field::Signer, "上行文必须标注签发人：在发文字号右侧空一字标「签发人：姓名」");
        require(rules, Field::Recipient, "请示必须标注主送机关");
        return rules;
    }

    void check(const GongwenDocument& document, const FormatSpec&, ValidationReport& report) const override {
        if (has_multiple_recipients(document.body.recipient)) {
            report.add(Severity::Error, "主送机关", "请示应当一文一事、只主送一个机关，不要多头主送",
                       "《党政机关公文处理工作条例》第十五条");
        }
        if (!document.footer.cc.empty()) {
            report.add(Severity::Info, "抄送机关", "请示不得抄送下级机关，抄送范围请收窄",
                       "《党政机关公文处理工作条例》第十五条");
        }
    }
};

}  // namespace
}  // namespace aiw::plugin

AIW_REGISTER_DOCUMENT_PLUGIN(aiw::plugin::QingshiPlugin);
