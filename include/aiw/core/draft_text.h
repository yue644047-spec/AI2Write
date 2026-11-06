#pragma once

#include <string>
#include <string_view>

#include "aiw/core/document.h"
#include "aiw/core/validate.h"

namespace aiw::plugin {
class IDocumentPlugin;
}

namespace aiw {

// 公文草稿交换格式（.gwd）。
//
// 一行一个「键: 值」，键和值之间用半角或全角冒号都行；# 开头是注释；
// 正文多行，夹在 [正文] 和 [/正文] 之间。示例见 docs/草稿格式说明.md。
struct ParseResult {
    GongwenDocument document;
    ValidationReport problems;  // 只装解析阶段发现的问题

    [[nodiscard]] bool ok() const { return problems.ok(); }
};

[[nodiscard]] ParseResult parse_draft_text(std::string_view text);

// 写成规范顺序的草稿文本，parse 能原样读回来。
[[nodiscard]] std::string write_draft_text(const GongwenDocument& document);

// 按文种插件生成空白草稿，带注释提示。
[[nodiscard]] std::string draft_scaffold(const plugin::IDocumentPlugin& document_plugin, CivilDate today);

}  // namespace aiw
