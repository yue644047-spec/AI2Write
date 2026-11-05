#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string_view>

namespace aiw {

// 行文方向：上行（报给上级）、下行（发给下级）、平行（不相隶属机关之间）。
enum FlowDir : std::uint8_t {
    kFlowUp = 1u << 0,
    kFlowDown = 1u << 1,
    kFlowParallel = 1u << 2,
};

// 公文样式，决定版头长什么样。
enum class DocStyle : std::uint8_t {
    File,     // 文件式：红头 + "文件"二字 + 红色分隔线
    Letter,   // 信函式：函件用，一般不标"文件"
    Minutes,  // 纪要式：会议纪要专用
};

// 15 种法定公文，见《党政机关公文处理工作条例》第八条（2012）。
enum class DocumentKind : std::uint8_t {
    Jueyi,     // 决议
    Jueding,   // 决定
    Mingling,  // 命令（令）
    Gongbao,   // 公报
    Gonggao,   // 公告
    Tonggao,   // 通告
    Yijian,    // 意见
    Tongzhi,   // 通知
    Tongbao,   // 通报
    Baogao,    // 报告
    Qingshi,   // 请示
    Pifu,      // 批复
    Yian,      // 议案
    Han,       // 函
    Jiyao,     // 纪要
};

struct KindInfo {
    DocumentKind kind;
    std::string_view name;   // 文种名
    std::uint8_t dirs;       // 允许的行文方向，用 kFlow* 位或
    DocStyle style;          // 版头样式
    bool sealable;           // 是否加盖印章
    bool single_topic;       // 是否必须一文一事
    std::string_view mark_suffix;  // 发文机关标志后缀："文件" / "" / "会议纪要"
    std::string_view usage;  // 适用范围
};

[[nodiscard]] const std::array<KindInfo, 15>& all_kinds();
[[nodiscard]] const KindInfo& kind_info(DocumentKind kind) noexcept;
[[nodiscard]] std::optional<DocumentKind> parse_kind(std::string_view name);
[[nodiscard]] std::string_view flow_dir_label(std::uint8_t dir) noexcept;
[[nodiscard]] std::optional<std::uint8_t> parse_flow_dir(std::string_view name);

}  // namespace aiw
