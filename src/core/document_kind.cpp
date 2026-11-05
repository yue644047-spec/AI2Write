#include "aiw/core/document_kind.h"

namespace aiw {
namespace {

// 15 种法定公文的属性表。
// 依据：《党政机关公文处理工作条例》第八条；版头后缀见 GB/T 9704-2012 7.2.4。
constexpr std::array<KindInfo, 15> kKinds{{
    {DocumentKind::Jueyi, "决议", kFlowDown, DocStyle::File, true, false, "文件",
     "会议讨论通过的重大决策事项"},
    {DocumentKind::Jueding, "决定", kFlowDown, DocStyle::File, true, false, "文件",
     "对重要事项作出决策和部署、奖惩有关单位和人员、变更或撤销下级机关不适当的决定事项"},
    {DocumentKind::Mingling, "命令（令）", kFlowDown, DocStyle::File, true, false, "文件",
     "公布行政法规和规章、宣布施行重大强制性措施、批准授予和晋升衔级、嘉奖有关单位和人员"},
    {DocumentKind::Gongbao, "公报", kFlowDown, DocStyle::File, true, false, "",
     "公布重要决定或者重大事项"},
    {DocumentKind::Gonggao, "公告", kFlowDown, DocStyle::File, true, false, "",
     "向国内外宣布重要事项或者法定事项"},
    {DocumentKind::Tonggao, "通告", kFlowDown, DocStyle::File, true, false, "",
     "在一定范围内公布应当遵守或者周知的事项"},
    {DocumentKind::Yijian, "意见", kFlowUp | kFlowDown | kFlowParallel, DocStyle::File, true, false,
     "文件", "对重要问题提出见解和处理办法"},
    {DocumentKind::Tongzhi, "通知", kFlowDown, DocStyle::File, true, false, "文件",
     "发布、传达要求下级机关执行和有关单位周知或者执行的事项，批转、转发公文"},
    {DocumentKind::Tongbao, "通报", kFlowDown, DocStyle::File, true, false, "文件",
     "表彰先进、批评错误、传达重要精神和告知重要情况"},
    {DocumentKind::Baogao, "报告", kFlowUp, DocStyle::File, true, false, "文件",
     "向上级机关汇报工作、反映情况、回复上级机关的询问"},
    {DocumentKind::Qingshi, "请示", kFlowUp, DocStyle::File, true, true, "文件",
     "向上级机关请求指示、批准"},
    {DocumentKind::Pifu, "批复", kFlowDown, DocStyle::File, true, false, "文件",
     "答复下级机关请示事项"},
    {DocumentKind::Yian, "议案", kFlowUp, DocStyle::File, true, true, "文件",
     "各级人民政府按照法律程序向同级人民代表大会或者其常务委员会提请审议事项"},
    {DocumentKind::Han, "函", kFlowParallel, DocStyle::Letter, true, false, "",
     "不相隶属机关之间商洽工作、询问和答复问题、请求批准和答复审批事项"},
    {DocumentKind::Jiyao, "纪要", kFlowDown, DocStyle::Minutes, false, false, "会议纪要",
     "记载会议主要情况和议定事项"},
}};

}  // namespace

const std::array<KindInfo, 15>& all_kinds() { return kKinds; }

const KindInfo& kind_info(DocumentKind kind) noexcept {
    for (const auto& info : kKinds) {
        if (info.kind == kind) return info;
    }
    return kKinds.front();
}

std::optional<DocumentKind> parse_kind(std::string_view name) {
    for (const auto& info : kKinds) {
        if (info.name == name) return info.kind;
    }
    // 常见的别写和简称。
    if (name == "命令" || name == "令") return DocumentKind::Mingling;
    if (name == "会议纪要") return DocumentKind::Jiyao;
    if (name == "函件") return DocumentKind::Han;
    if (name == "公告令") return DocumentKind::Gonggao;
    return std::nullopt;
}

std::string_view flow_dir_label(std::uint8_t dir) noexcept {
    switch (dir) {
        case kFlowUp: return "上行";
        case kFlowDown: return "下行";
        case kFlowParallel: return "平行";
        case static_cast<std::uint8_t>(kFlowUp | kFlowDown | kFlowParallel): return "上行/下行/平行";
        default: return "未定";
    }
}

std::optional<std::uint8_t> parse_flow_dir(std::string_view name) {
    if (name == "上行" || name == "上" || name == "up") return static_cast<std::uint8_t>(kFlowUp);
    if (name == "下行" || name == "下" || name == "down") return static_cast<std::uint8_t>(kFlowDown);
    if (name == "平行" || name == "平" || name == "parallel") {
        return static_cast<std::uint8_t>(kFlowParallel);
    }
    return std::nullopt;
}

}  // namespace aiw
