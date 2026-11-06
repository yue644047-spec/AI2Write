#include "aiw/core/flow.h"

namespace aiw {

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
