#include <cstdint>
#include <string>

#include "aiw/core/format_spec.h"
#include "aiw/core/document.h"
#include "aiw/core/document_kind.h"
#include "aiw/module/module.h"
#include "fixtures.h"
#include "test_harness.h"

namespace aiw {
namespace test {
namespace {

AIW_TEST(modules_are_registered) {
    const auto& modules = ModuleRegistry::instance().modules();
    AIW_CHECK_EQ(modules.size(), std::size_t{2});

    bool has_formal = false;
    bool has_print = false;
    for (const auto& module : modules) {
        if (module->id() == "formal-rules") has_formal = true;
        if (module->id() == "print-check") has_print = true;
    }
    AIW_CHECK(has_formal);
    AIW_CHECK(has_print);
}

AIW_TEST(formal_rules_blocks_wrong_direction) {
    auto document = make_valid_notice();
    document.flow_override = static_cast<std::uint8_t>(kFlowUp);  // 通知不能上行
    const auto report = ModuleRegistry::instance().run_checks(document, gb_standard_spec());
    AIW_CHECK(has_issue(report, Severity::Error, "行文方向"));
}

AIW_TEST(formal_rules_warns_on_downward_tone) {
    auto document = make_valid_notice();
    document.kind = DocumentKind::Baogao;
    document.body.title = "关于冬季安全生产工作情况的报告";
    document.header.signer = "张三";
    document.body.text = "现将有关情况报告如下。请遵照执行。";
    const auto report = ModuleRegistry::instance().run_checks(document, gb_standard_spec());
    AIW_CHECK(has_issue(report, Severity::Warning, "正文"));
}

AIW_TEST(print_check_flags_short_last_page) {
    auto document = make_valid_notice();
    document.body.text = repeat_chars("字", 28 * 23);
    const auto report = ModuleRegistry::instance().run_checks(document, gb_standard_spec());
    AIW_CHECK(has_issue(report, Severity::Warning, "版面"));
}

AIW_TEST(print_check_flags_missing_attachment_list) {
    auto document = make_valid_notice();
    document.body.text = "具体检查内容详见附件。";
    const auto report = ModuleRegistry::instance().run_checks(document, gb_standard_spec());
    AIW_CHECK(has_issue(report, Severity::Warning, "附件说明"));
}

AIW_TEST(checklist_reports_are_available) {
    std::string text;
    for (const auto& module : ModuleRegistry::instance().modules()) {
        text += module->report(make_valid_notice());
    }
    AIW_CHECK(text.find("付印前自查清单") != std::string::npos);
}

}  // namespace
}  // namespace test
}  // namespace aiw
