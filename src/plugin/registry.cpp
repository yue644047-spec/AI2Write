#include "aiw/plugin/document_plugin.h"

#include <algorithm>
#include <cctype>
#include <string>
#include <utility>

namespace aiw::plugin {
namespace {

bool not_blank(const std::string& text) {
    return std::any_of(text.begin(), text.end(),
                       [](unsigned char c) { return std::isspace(c) == 0; });
}

bool optional_filled(const std::optional<std::string>& value) {
    return value.has_value() && not_blank(*value);
}

}  // namespace

std::string_view style_label(DocStyle style) noexcept {
    switch (style) {
        case DocStyle::File: return "文件式";
        case DocStyle::Letter: return "信函式";
        case DocStyle::Minutes: return "纪要式";
    }
    return "未知";
}

std::string_view requirement_label(Requirement requirement) noexcept {
    switch (requirement) {
        case Requirement::Required: return "必需";
        case Requirement::Recommended: return "建议";
        case Requirement::Forbidden: return "不宜有";
    }
    return "未知";
}

std::string_view field_label(Field field) noexcept {
    switch (field) {
        case Field::CopyNumber: return "份号";
        case Field::Secrecy: return "密级";
        case Field::SecrecyPeriod: return "保密期限";
        case Field::Urgency: return "紧急程度";
        case Field::IssuerMark: return "发文机关标志";
        case Field::DocNumber: return "发文字号";
        case Field::Signer: return "签发人";
        case Field::Title: return "标题";
        case Field::Recipient: return "主送机关";
        case Field::Text: return "正文";
        case Field::Attachments: return "附件说明";
        case Field::Issuer: return "发文机关署名";
        case Field::IssuedDate: return "成文日期";
        case Field::Note: return "附注";
        case Field::Seal: return "印章";
        case Field::Cc: return "抄送机关";
        case Field::PrintingOffice: return "印发机关";
        case Field::PrintingDate: return "印发日期";
    }
    return "未知要素";
}

bool element_present(const GongwenDocument& document, Field field) noexcept {
    const auto& header = document.header;
    const auto& body = document.body;
    const auto& footer = document.footer;
    switch (field) {
        case Field::CopyNumber: return optional_filled(header.copy_number);
        case Field::Secrecy: return optional_filled(header.secrecy);
        case Field::SecrecyPeriod: return optional_filled(header.secrecy_period);
        case Field::Urgency: return optional_filled(header.urgency);
        case Field::IssuerMark: return not_blank(header.issuer_mark);
        case Field::DocNumber: return not_blank(header.doc_number);
        case Field::Signer: return optional_filled(header.signer);
        case Field::Title: return not_blank(body.title);
        case Field::Recipient: return not_blank(body.recipient);
        case Field::Text: return not_blank(body.text);
        case Field::Attachments: return !body.attachments.empty();
        case Field::Issuer: return not_blank(body.issuer);
        case Field::IssuedDate: return body.issued_date.has_value();
        case Field::Note: return optional_filled(body.note);
        case Field::Seal: return document.sealed;
        case Field::Cc: return !footer.cc.empty();
        case Field::PrintingOffice: return not_blank(footer.printing_office);
        case Field::PrintingDate: return footer.printing_date.has_value();
    }
    return false;
}

Registry& Registry::instance() {
    static Registry registry;
    return registry;
}

void Registry::add(std::unique_ptr<IDocumentPlugin> plugin) {
    if (plugin) plugins_.push_back(std::move(plugin));
}

const IDocumentPlugin* Registry::find_by_id(std::string_view id) const noexcept {
    for (const auto& plugin : plugins_) {
        if (plugin->manifest().id == id) return plugin.get();
    }
    return nullptr;
}

const IDocumentPlugin* Registry::find(std::string_view key) const noexcept {
    if (const auto* by_id = find_by_id(key)) return by_id;
    for (const auto& plugin : plugins_) {
        const auto& manifest = plugin->manifest();
        if (manifest.name == key) return plugin.get();
        for (const auto alias : manifest.aliases) {
            if (alias == key) return plugin.get();
        }
    }
    return nullptr;
}

const IDocumentPlugin* plugin_for(const GongwenDocument& document) noexcept {
    if (document.kind_id.empty()) return nullptr;
    return Registry::instance().find_by_id(document.kind_id);
}

std::string_view plugin_name(const GongwenDocument& document) noexcept {
    if (const auto* plugin = plugin_for(document)) return plugin->manifest().name;
    return document.kind_id;
}

std::uint8_t resolved_flow(const GongwenDocument& document) noexcept {
    if (document.flow_override.has_value() && *document.flow_override != 0) {
        return static_cast<std::uint8_t>(*document.flow_override & 0x07u);
    }
    const auto* plugin = plugin_for(document);
    if (plugin == nullptr) return static_cast<std::uint8_t>(kFlowDown);
    const auto dirs = plugin->manifest().dirs;
    const bool unambiguous = dirs == kFlowUp || dirs == kFlowDown || dirs == kFlowParallel;
    return unambiguous ? dirs : static_cast<std::uint8_t>(kFlowDown);
}

GongwenDocument make_scaffold(const IDocumentPlugin& plugin) {
    const auto& manifest = plugin.manifest();
    GongwenDocument document;
    document.kind_id = std::string(manifest.id);
    document.header.issuer_mark = "XX市人民政府" + std::string(manifest.mark_suffix);
    document.body.issuer = "XX市人民政府";
    document.footer.printing_office = "XX市人民政府办公室";
    document.sealed = manifest.sealable;
    return document;
}

namespace detail {

Registrar::Registrar(std::unique_ptr<IDocumentPlugin> plugin) {
    Registry::instance().add(std::move(plugin));
}

}  // namespace detail

}  // namespace aiw::plugin
