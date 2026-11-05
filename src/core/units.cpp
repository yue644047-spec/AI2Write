#include "aiw/core/units.h"

namespace aiw {
namespace {

struct Entry {
    std::string_view name;
    double pt;
};

// 中文字号对照表。公文最常用：正文 3 号（16 磅），标题 2 号（22 磅），版记 4 号（14 磅）。
constexpr Entry kSizes[] = {
    {"初号", 42.0}, {"小初", 36.0}, {"一号", 26.0}, {"小一", 24.0},
    {"二号", 22.0}, {"小二", 18.0}, {"三号", 16.0}, {"小三", 15.0},
    {"四号", 14.0}, {"小四", 12.0}, {"五号", 10.5}, {"小五", 9.0},
    {"六号", 7.5},  {"小六", 6.5},  {"七号", 5.5},  {"八号", 5.0},
};

}  // namespace

double font_size_pt(std::string_view named) noexcept {
    for (const auto& entry : kSizes) {
        if (entry.name == named) return entry.pt;
    }
    return 0.0;
}

}  // namespace aiw
