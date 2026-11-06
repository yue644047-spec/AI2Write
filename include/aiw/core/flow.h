#pragma once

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

[[nodiscard]] std::string_view flow_dir_label(std::uint8_t dir) noexcept;
[[nodiscard]] std::optional<std::uint8_t> parse_flow_dir(std::string_view name);

}  // namespace aiw
