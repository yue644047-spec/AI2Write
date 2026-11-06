#pragma once

// 公文插件接口。一个文种 = 一个插件：文种名、行文方向、版头样式、
// 要素要求、专属校验、草稿模板全在插件里，核心不认识任何具体文种。
//
// 加一种公文：
//   1. 建 plugins/<id>/plugin.cpp；
//   2. 写一个类继承 DocumentPlugin，构造时填 Manifest，按需覆盖 elements() 和 check()；
//   3. 文件末尾 AIW_REGISTER_DOCUMENT_PLUGIN(类名)；
//   4. CMakeLists.txt 的 AIW_DOCUMENT_PLUGIN_NAMES 里加一个名字。

#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "aiw/core/document.h"
#include "aiw/core/flow.h"
#include "aiw/core/format_spec.h"
#include "aiw/core/validate.h"

namespace aiw::plugin {

// 版头样式。
enum class DocStyle : std::uint8_t {
    File,     // 文件式：红头 + "文件"二字 + 红色分隔线
    Letter,   // 信函式：函件用，一般不标"文件"
    Minutes,  // 纪要式
};

[[nodiscard]] std::string_view style_label(DocStyle style) noexcept;

// 公文要素。插件用这组枚举声明"我这个文种必须有什么、不该有什么"。
enum class Field : std::uint8_t {
    CopyNumber,      // 份号
    Secrecy,         // 密级
    SecrecyPeriod,   // 保密期限
    Urgency,         // 紧急程度
    IssuerMark,      // 发文机关标志
    DocNumber,       // 发文字号
    Signer,          // 签发人
    Title,           // 标题
    Recipient,       // 主送机关
    Text,            // 正文
    Attachments,     // 附件说明
    Issuer,          // 发文机关署名
    IssuedDate,      // 成文日期
    Note,            // 附注
    Seal,            // 印章
    Cc,              // 抄送机关
    PrintingOffice,  // 印发机关
    PrintingDate,    // 印发日期
};

[[nodiscard]] std::string_view field_label(Field field) noexcept;
[[nodiscard]] bool element_present(const GongwenDocument& document, Field field) noexcept;

// 要素要求：必须有 / 最好有 / 不该有。
enum class Requirement : std::uint8_t {
    Required,
    Recommended,
    Forbidden,
};

[[nodiscard]] std::string_view requirement_label(Requirement requirement) noexcept;

struct ElementRule {
    Field field = Field::Title;
    Requirement requirement = Requirement::Required;
    std::string_view note;  // 缺了或多了，给人看的一句话
};

// 插件清单。相当于插件自报家门的那份说明。
struct Manifest {
    std::string_view id;                            // 稳定标识，如 "tongzhi"
    std::string_view name;                          // 文种名，如 "通知"
    std::vector<std::string_view> aliases;          // 别名，如 {"命令", "令"}
    std::uint8_t dirs = kFlowDown;                  // 允许的行文方向，kFlow* 位或
    DocStyle style = DocStyle::File;
    bool sealable = true;                           // 是否加盖印章
    bool single_topic = false;                      // 是否必须一文一事
    std::string_view mark_suffix = "文件";           // 发文机关标志后缀
    std::string_view usage;                         // 适用范围
    std::string_view title_hint;                    // 草稿骨架里的标题示例
};

class IDocumentPlugin {
public:
    virtual ~IDocumentPlugin() = default;

    [[nodiscard]] virtual const Manifest& manifest() const = 0;

    // 本文种的要素要求。核心按它判断"缺不缺、该不该有"。
    [[nodiscard]] virtual std::vector<ElementRule> elements() const { return {}; }

    // 本文种特有的规则。跨文种的规则放在 modules/ 里，别写这儿。
    virtual void check(const GongwenDocument& document, const FormatSpec& spec,
                       ValidationReport& report) const {
        (void)document;
        (void)spec;
        (void)report;
    }
};

// 写插件时的基类：把清单存下来，其余按需覆盖。
class DocumentPlugin : public IDocumentPlugin {
public:
    explicit DocumentPlugin(Manifest manifest) : manifest_(std::move(manifest)) {}

    [[nodiscard]] const Manifest& manifest() const override { return manifest_; }

protected:
    Manifest manifest_;
};

// ---------------------------------------------------------------- 要素规则工具

// 每个文种都要的那几条。插件在它的基础上加、改。
[[nodiscard]] inline std::vector<ElementRule> default_element_rules() {
    return {
        {Field::IssuerMark, Requirement::Required, "缺少发文机关标志"},
        {Field::DocNumber, Requirement::Required, "缺少发文字号"},
        {Field::Title, Requirement::Required, "缺少标题"},
        {Field::Text, Requirement::Required, "缺少正文"},
        {Field::IssuedDate, Requirement::Required, "缺少成文日期"},
        {Field::Issuer, Requirement::Recommended, "缺少发文机关署名"},
        {Field::Seal, Requirement::Recommended, "未加盖印章，请确认是否用于不盖章的场合"},
        {Field::PrintingOffice, Requirement::Recommended, "未标注印发机关，末页版记可能不完整"},
    };
}

inline void require(std::vector<ElementRule>& rules, Field field, std::string_view note) {
    rules.push_back(ElementRule{field, Requirement::Required, note});
}

inline void recommend(std::vector<ElementRule>& rules, Field field, std::string_view note) {
    rules.push_back(ElementRule{field, Requirement::Recommended, note});
}

inline void forbid(std::vector<ElementRule>& rules, Field field, std::string_view note) {
    rules.push_back(ElementRule{field, Requirement::Forbidden, note});
}

// 改已有规则（同名字段只留一条）。
inline void set_rule(std::vector<ElementRule>& rules, Field field, Requirement requirement,
                     std::string_view note) {
    for (auto& rule : rules) {
        if (rule.field == field) {
            rule.requirement = requirement;
            rule.note = note;
            return;
        }
    }
    rules.push_back(ElementRule{field, requirement, note});
}

// 删掉某条规则：这个要素本文种既不要求也不禁止，写了就照常查格式。
inline void drop_rule(std::vector<ElementRule>& rules, Field field) {
    rules.erase(std::remove_if(rules.begin(), rules.end(),
                               [field](const ElementRule& rule) { return rule.field == field; }),
                rules.end());
}

// ---------------------------------------------------------------- 注册表

class Registry {
public:
    static Registry& instance();

    void add(std::unique_ptr<IDocumentPlugin> plugin);

    [[nodiscard]] const std::vector<std::unique_ptr<IDocumentPlugin>>& plugins() const noexcept {
        return plugins_;
    }

    // 按 id、文种名、别名任一查找。
    [[nodiscard]] const IDocumentPlugin* find(std::string_view key) const noexcept;
    [[nodiscard]] const IDocumentPlugin* find_by_id(std::string_view id) const noexcept;

private:
    Registry() = default;
    std::vector<std::unique_ptr<IDocumentPlugin>> plugins_;
};

// 一份公文对应哪个插件（按 document.kind_id 找）。
[[nodiscard]] const IDocumentPlugin* plugin_for(const GongwenDocument& document) noexcept;

// 文种显示名；插件没装就退回 kind_id 本身。
[[nodiscard]] std::string_view plugin_name(const GongwenDocument& document) noexcept;

// 实际行文方向：有覆盖按覆盖，否则取文种唯一方向；多方向文种默认下行。
[[nodiscard]] std::uint8_t resolved_flow(const GongwenDocument& document) noexcept;

// 按插件生成一份空白公文（骨架的底子）。
[[nodiscard]] GongwenDocument make_scaffold(const IDocumentPlugin& plugin);

namespace detail {
struct Registrar {
    explicit Registrar(std::unique_ptr<IDocumentPlugin> plugin);
};
}  // namespace detail

}  // namespace aiw::plugin

#define AIW_DETAIL_CONCAT_(a, b) a##b
#define AIW_DETAIL_CONCAT(a, b) AIW_DETAIL_CONCAT_(a, b)

#define AIW_REGISTER_DOCUMENT_PLUGIN(Class)                                              \
    namespace {                                                                          \
    const ::aiw::plugin::detail::Registrar AIW_DETAIL_CONCAT(aiw_document_plugin_,       \
                                                             __LINE__)(                  \
        std::make_unique<Class>());                                                      \
    }  // namespace
