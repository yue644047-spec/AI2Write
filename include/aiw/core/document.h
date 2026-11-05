#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "aiw/core/document_kind.h"

namespace aiw {

// 成文日期。公文里一律写成 "2026年11月6日"：年份用阿拉伯数字，
// 月、日不补零（"11月6日"，不是"11月06日"）。
struct CivilDate {
    int year = 0;
    int month = 0;
    int day = 0;

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] std::string to_string() const;
    // 接受 2026-11-06 / 2026/11/6 / 2026.11.6 / 2026年11月6日。
    static std::optional<CivilDate> parse(std::string_view text);
};

struct Attachment {
    std::string name;  // 附件名称，不含"附件："前缀
};

// 版头：红色分隔线以上的部分。
struct Header {
    std::optional<std::string> copy_number;     // 份号，6 位阿拉伯数字
    std::optional<std::string> secrecy;         // 密级：绝密 / 机密 / 秘密
    std::optional<std::string> secrecy_period;  // 保密期限，如 "1年"
    std::optional<std::string> urgency;         // 紧急程度：特急 / 加急
    std::string issuer_mark;                    // 发文机关标志，如 "XX市人民政府文件"
    std::string doc_number;                     // 发文字号，如 "XX府发〔2026〕1号"
    std::optional<std::string> signer;          // 签发人姓名
};

// 主体：红色分隔线以下、版记以上。
struct Body {
    std::string title;                     // 标题
    std::string recipient;                 // 主送机关
    std::string text;                      // 正文（纯文本，保留换行）
    std::vector<Attachment> attachments;   // 附件说明
    std::string issuer;                    // 发文机关署名
    std::optional<CivilDate> issued_date;  // 成文日期
    std::optional<std::string> note;       // 附注，如 "（此件公开发布）"
};

// 版记：正文之后的抄送和印发信息，排在末页。
struct Footer {
    std::vector<std::string> cc;             // 抄送机关
    std::string printing_office;             // 印发机关
    std::optional<CivilDate> printing_date;  // 印发日期
};

struct GongwenDocument {
    DocumentKind kind = DocumentKind::Tongzhi;
    std::optional<std::uint8_t> flow_override;  // 多方向文种（意见）需指定
    Header header;
    Body body;
    Footer footer;
    bool sealed = true;   // 是否加盖印章
    std::string source;   // 来源备注，不参与排版

    // 实际行文方向：有覆盖用覆盖，否则取文种唯一方向；多方向文种默认下行。
    [[nodiscard]] std::uint8_t flow() const noexcept;
};

// 按文种生成一份空白草稿，字段名和顺序与公文写作顺序一致。
[[nodiscard]] GongwenDocument scaffold(DocumentKind kind);

}  // namespace aiw
