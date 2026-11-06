#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>

#include "aiw/core/document.h"
#include "aiw/core/draft_text.h"
#include "aiw/core/flow.h"
#include "aiw/core/format_spec.h"
#include "aiw/core/text.h"
#include "aiw/core/units.h"
#include "aiw/core/validate.h"
#include "aiw/plugin/document_plugin.h"
#include "aiw/render/layout.h"
#include "fixtures.h"
#include "test_harness.h"

namespace aiw {
namespace test {
namespace {

// ---------------------------------------------------------------- 单位与版式

AIW_TEST(units_convert) {
    AIW_CHECK_EQ(mm_to_pt(25.4), 72.0);
    AIW_CHECK(std::abs(mm_to_pt(210.0) - 595.28) < 0.01);
    AIW_CHECK_EQ(pt_to_mm(72.0), 25.4);
    AIW_CHECK_EQ(font_size_pt("三号"), 16.0);
    AIW_CHECK_EQ(font_size_pt("二号"), 22.0);
    AIW_CHECK_EQ(font_size_pt("不存在的字号"), 0.0);
}

AIW_TEST(gb_page_geometry) {
    const auto& spec = gb_standard_spec();
    AIW_CHECK_EQ(spec.page.body_width_mm(), 156.0);
    AIW_CHECK_EQ(spec.page.body_height_mm(), 225.0);
    AIW_CHECK_EQ(spec.page.margin_top_mm, 37.0);   // 天头
    AIW_CHECK_EQ(spec.page.margin_left_mm, 28.0);  // 订口
    AIW_CHECK_EQ(spec.type.chars_per_line, 28);
    AIW_CHECK_EQ(spec.type.lines_per_page, 22);
    AIW_CHECK(std::abs(spec.type.line_pitch_mm(spec.page.body_height_mm()) - 225.0 / 22.0) < 1e-9);
}

AIW_TEST(display_width_counts_cjk_as_two) {
    AIW_CHECK_EQ(display_width("abc"), std::size_t{3});
    AIW_CHECK_EQ(display_width("公文"), std::size_t{4});
    AIW_CHECK_EQ(utf8_length("公文"), std::size_t{2});
    AIW_CHECK_EQ(pad_right("公文", 8), std::string("公文    "));
}

// ---------------------------------------------------------------- 文种插件

AIW_TEST(plugins_are_registered) {
    const auto& plugins = plugin::Registry::instance().plugins();
    AIW_CHECK_EQ(plugins.size(), std::size_t{15});
    for (const auto& document_plugin : plugins) {
        AIW_CHECK(!document_plugin->manifest().id.empty());
        AIW_CHECK(!document_plugin->manifest().name.empty());
        AIW_CHECK(!document_plugin->manifest().usage.empty());
        AIW_CHECK(document_plugin->manifest().dirs != 0);
    }
}

AIW_TEST(plugin_lookup_by_name_and_alias) {
    const auto& registry = plugin::Registry::instance();
    const auto* qingshi = registry.find("请示");
    AIW_CHECK(qingshi != nullptr);
    AIW_CHECK_EQ(qingshi->manifest().id, std::string_view("qingshi"));
    AIW_CHECK(registry.find("qingshi") != nullptr);       // id 也能查
    AIW_CHECK(registry.find("会议纪要") != nullptr);       // 别名
    AIW_CHECK(registry.find("命令") != nullptr);           // 别名
    AIW_CHECK(registry.find("汇报") == nullptr);           // 没有这个文种
    const auto* han = registry.find_by_id("han");
    AIW_CHECK(han != nullptr);
    AIW_CHECK_EQ(han->manifest().mark_suffix, std::string_view{});  // 函不用"文件"
}

AIW_TEST(plugin_traits) {
    const auto& registry = plugin::Registry::instance();
    const auto* qingshi = registry.find_by_id("qingshi");
    const auto* pifu = registry.find_by_id("pifu");
    const auto* han = registry.find_by_id("han");
    const auto* jiyao = registry.find_by_id("jiyao");
    AIW_CHECK(qingshi != nullptr && pifu != nullptr && han != nullptr && jiyao != nullptr);

    AIW_CHECK((qingshi->manifest().dirs & kFlowUp) != 0);
    AIW_CHECK((pifu->manifest().dirs & kFlowDown) != 0);
    AIW_CHECK((han->manifest().dirs & kFlowParallel) != 0);
    AIW_CHECK(!jiyao->manifest().sealable);
    AIW_CHECK(qingshi->manifest().single_topic);
}

AIW_TEST(plugin_names_are_unique) {
    const auto& plugins = plugin::Registry::instance().plugins();
    for (std::size_t i = 0; i < plugins.size(); ++i) {
        for (std::size_t j = i + 1; j < plugins.size(); ++j) {
            AIW_CHECK(plugins[i]->manifest().id != plugins[j]->manifest().id);
            AIW_CHECK(plugins[i]->manifest().name != plugins[j]->manifest().name);
        }
    }
}

// ---------------------------------------------------------------- 日期

AIW_TEST(date_parse_and_format) {
    const auto dashed = CivilDate::parse("2026-11-06");
    AIW_CHECK(dashed.has_value());
    AIW_CHECK_EQ(dashed->to_string(), std::string("2026年11月6日"));  // 月日不补零

    const auto chinese = CivilDate::parse("2026年11月6日");
    AIW_CHECK(chinese.has_value());
    AIW_CHECK_EQ(chinese->year, 2026);
    AIW_CHECK_EQ(chinese->month, 11);
    AIW_CHECK_EQ(chinese->day, 6);

    AIW_CHECK(!CivilDate::parse("2026-02-30").has_value());
    AIW_CHECK(!CivilDate::parse("2026-13-01").has_value());
    AIW_CHECK(CivilDate::parse("2024-02-29").has_value());
    AIW_CHECK(!CivilDate::parse("2026-02-29").has_value());
    AIW_CHECK(!CivilDate::parse("").has_value());
}

// ---------------------------------------------------------------- 核心校验

AIW_TEST(valid_notice_has_no_errors) {
    const auto report = validate(make_valid_notice());
    AIW_CHECK(report.ok());
    AIW_CHECK_EQ(report.count(Severity::Error), std::size_t{0});
}

AIW_TEST(doc_number_rules) {
    auto document = make_valid_notice();
    document.header.doc_number = "XX府发[2026]1号";  // 方括号
    AIW_CHECK(has_issue(validate(document), Severity::Error, "发文字号"));

    document = make_valid_notice();
    document.header.doc_number = "XX府发〔2026〕第1号";  // 加"第"
    AIW_CHECK(has_issue(validate(document), Severity::Error, "发文字号"));

    document = make_valid_notice();
    document.header.doc_number = "XX府发〔2026〕01号";  // 编虚位
    AIW_CHECK(has_issue(validate(document), Severity::Error, "发文字号"));

    document = make_valid_notice();
    document.header.doc_number = "XX府发〔26〕1号";  // 年份不全称
    AIW_CHECK(has_issue(validate(document), Severity::Error, "发文字号"));

    document = make_valid_notice();
    document.header.doc_number = "";
    AIW_CHECK(has_issue(validate(document), Severity::Error, "发文字号"));

    document = make_valid_notice();
    document.header.doc_number = "XX府发〔2025〕1号";  // 年份与成文日期不一致
    AIW_CHECK(has_issue(validate(document), Severity::Warning, "发文字号"));
}

AIW_TEST(upward_document_needs_signer) {
    auto document = make_valid_notice();
    document.kind_id = "baogao";
    document.body.title = "关于冬季安全生产工作情况的报告";
    AIW_CHECK(has_issue(validate(document), Severity::Error, "签发人"));

    document.header.signer = "张三";
    AIW_CHECK(!has_issue(validate(document), Severity::Error, "签发人"));
}

AIW_TEST(qingshi_has_single_recipient) {
    auto document = make_valid_notice();
    document.kind_id = "qingshi";
    document.body.title = "关于申请冬季安全生产专项经费的请示";
    document.body.recipient = "市财政局、市发改委：";
    document.header.signer = "张三";
    AIW_CHECK(has_issue(validate(document), Severity::Error, "主送机关"));
}

AIW_TEST(report_must_not_carry_requests) {
    auto document = make_valid_notice();
    document.kind_id = "baogao";
    document.body.title = "关于冬季安全生产工作情况的报告";
    document.header.signer = "张三";
    document.body.text = "现将有关情况报告如下。妥否，请批示。";
    AIW_CHECK(has_issue(validate(document), Severity::Error, "正文"));
}

AIW_TEST(secrecy_and_copy_number) {
    auto document = make_valid_notice();
    document.header.copy_number = "000001";
    document.header.secrecy = "机密";
    const auto report = validate(document);
    AIW_CHECK(!has_issue(report, Severity::Error, "密级"));
    AIW_CHECK(!has_issue(report, Severity::Warning, "份号"));

    document.header.secrecy = "保密";
    AIW_CHECK(has_issue(validate(document), Severity::Error, "密级"));

    document = make_valid_notice();
    document.header.copy_number = "1";
    AIW_CHECK(has_issue(validate(document), Severity::Warning, "份号"));
}

AIW_TEST(title_must_match_kind) {
    auto document = make_valid_notice();
    document.body.title = "关于做好冬季安全生产工作的请示";  // 文种是通知
    AIW_CHECK(has_issue(validate(document), Severity::Warning, "标题"));
}

AIW_TEST(jiyao_forbids_seal_and_recipient) {
    auto document = make_valid_notice();
    document.kind_id = "jiyao";
    document.body.title = "XX市人民政府第 1 次常务会议纪要";
    const auto report = validate(document);
    AIW_CHECK(has_issue(report, Severity::Warning, "印章"));
    AIW_CHECK(has_issue(report, Severity::Warning, "主送机关"));
}

AIW_TEST(gonggao_forbids_recipient) {
    auto document = make_valid_notice();
    document.kind_id = "gonggao";
    document.body.title = "关于××的公告";
    AIW_CHECK(has_issue(validate(document), Severity::Warning, "主送机关"));
}

AIW_TEST(flow_override_must_fit_kind) {
    auto document = make_valid_notice();
    document.flow_override = static_cast<std::uint8_t>(kFlowUp);  // 通知不能上行
    AIW_CHECK(has_issue(validate(document), Severity::Error, "行文方向"));
}

AIW_TEST(unknown_kind_is_reported) {
    auto document = make_valid_notice();
    document.kind_id = "hanshu";
    AIW_CHECK(has_issue(validate(document), Severity::Error, "文种"));
}

// ---------------------------------------------------------------- 草稿格式

AIW_TEST(draft_text_round_trip) {
    auto document = make_valid_notice();
    document.header.copy_number = "000001";
    document.header.secrecy = "秘密";
    document.header.secrecy_period = "1年";
    document.body.attachments = {Attachment{"冬季安全生产检查表.xlsx"}};
    document.body.note = "（此件公开发布）";
    document.footer.cc = {"市委办公室", "市人大常委会办公室"};

    const auto text = write_draft_text(document);
    const auto parsed = parse_draft_text(text);
    AIW_CHECK(parsed.ok());

    const auto& back = parsed.document;
    AIW_CHECK_EQ(back.kind_id, std::string("tongzhi"));
    AIW_CHECK_EQ(back.header.copy_number.value_or(""), std::string("000001"));
    AIW_CHECK_EQ(back.header.secrecy.value_or(""), std::string("秘密"));
    AIW_CHECK_EQ(back.header.secrecy_period.value_or(""), std::string("1年"));
    AIW_CHECK_EQ(back.body.title, document.body.title);
    AIW_CHECK_EQ(back.body.text, document.body.text);
    AIW_CHECK_EQ(back.body.note.value_or(""), std::string("（此件公开发布）"));
    AIW_CHECK_EQ(back.body.attachments.size(), std::size_t{1});
    AIW_CHECK_EQ(back.body.attachments[0].name, std::string("冬季安全生产检查表.xlsx"));
    AIW_CHECK_EQ(back.footer.cc.size(), std::size_t{2});
    AIW_CHECK(back.body.issued_date.has_value());
    AIW_CHECK_EQ(back.body.issued_date->to_string(), std::string("2026年11月6日"));
    AIW_CHECK_EQ(write_draft_text(back), text);  // 写—读—写 稳定
}

AIW_TEST(draft_text_reports_bad_input) {
    const auto missing_kind = parse_draft_text("标题: 关于××的通知\n");
    AIW_CHECK(has_issue(missing_kind.problems, Severity::Error, "文种"));

    // 文种写错不算解析失败：原文照收，validate 时由插件注册表判定。
    const auto unknown_kind = parse_draft_text("文种: 汇报\n标题: 关于××的汇报\n");
    AIW_CHECK(unknown_kind.ok());
    AIW_CHECK_EQ(unknown_kind.document.kind_id, std::string("汇报"));
    AIW_CHECK(has_issue(validate(unknown_kind.document), Severity::Error, "文种"));

    const auto unclosed = parse_draft_text("文种: 通知\n[正文]\n你好\n");
    AIW_CHECK(has_issue(unclosed.problems, Severity::Error, "正文"));
}

AIW_TEST(scaffold_comes_from_plugin) {
    const auto* tongzhi = plugin::Registry::instance().find("通知");
    AIW_CHECK(tongzhi != nullptr);
    const auto text = draft_scaffold(*tongzhi, CivilDate{2026, 11, 6});
    AIW_CHECK(text.find("文种: 通知") != std::string::npos);
    AIW_CHECK(text.find("关于××的通知") != std::string::npos);
    AIW_CHECK(text.find("[正文]") != std::string::npos);

    const auto parsed = parse_draft_text(text);
    AIW_CHECK(parsed.ok());
    AIW_CHECK_EQ(parsed.document.kind_id, std::string("tongzhi"));
    AIW_CHECK(parsed.document.body.issued_date.has_value());

    // 纪要插件：后缀和印章跟通知不一样
    const auto* jiyao = plugin::Registry::instance().find("纪要");
    AIW_CHECK(jiyao != nullptr);
    const auto minutes = draft_scaffold(*jiyao, CivilDate{2026, 11, 6});
    AIW_CHECK(minutes.find("是否盖章: 否") != std::string::npos);
    AIW_CHECK(minutes.find("会议纪要") != std::string::npos);
}

// ---------------------------------------------------------------- 折行与分页

AIW_TEST(wrap_text_28_chars) {
    const auto lines = wrap_text(repeat_chars("字", 60), 28);
    AIW_CHECK_EQ(lines.size(), std::size_t{3});
    AIW_CHECK_EQ(utf8_length(lines[0]), std::size_t{28});
    AIW_CHECK_EQ(utf8_length(lines[1]), std::size_t{28});
    AIW_CHECK_EQ(utf8_length(lines[2]), std::size_t{4});
}

AIW_TEST(wrap_text_keeps_paragraphs_and_indent) {
    const auto lines = wrap_text("第一段。\n\n第二段。", 28, true);
    AIW_CHECK_EQ(lines.size(), std::size_t{3});
    AIW_CHECK_EQ(display_width(lines[0]), std::size_t{12});  // 二字缩进(4) + 4 个汉字(8)
    AIW_CHECK(lines[1].empty());
    AIW_CHECK_EQ(display_width(lines[2]), std::size_t{12});
}

AIW_TEST(wrap_text_keeps_ascii_word_together) {
    const auto lines = wrap_text("联系电话 13800000000 工作日接听", 10);
    const auto has_number = std::any_of(lines.begin(), lines.end(), [](const std::string& line) {
        return line.find("13800000000") != std::string::npos;
    });
    AIW_CHECK(has_number);  // 号码不能被拆到两行
}

AIW_TEST(layout_fills_22_lines_per_page) {
    // 每段首行左空二字，所以整页 22 行最多装 26 + 28×21 = 614 字。
    const auto layout = layout_body(repeat_chars("字", 614), gb_standard_spec());
    AIW_CHECK_EQ(layout.total_lines, std::size_t{22});
    AIW_CHECK_EQ(layout.pages.size(), std::size_t{1});
    AIW_CHECK_EQ(layout.pages[0].lines.size(), std::size_t{22});
    AIW_CHECK_EQ(layout.total_chars, std::size_t{614});
}

AIW_TEST(layout_spills_to_second_page) {
    const auto layout = layout_body(repeat_chars("字", 615), gb_standard_spec());
    AIW_CHECK_EQ(layout.pages.size(), std::size_t{2});
    AIW_CHECK_EQ(layout.pages[1].lines.size(), std::size_t{1});
    AIW_CHECK_EQ(layout.pages[1].number, 2);
}

}  // namespace
}  // namespace test
}  // namespace aiw
