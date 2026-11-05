#pragma once

#include <string_view>

namespace aiw {

// 一张纸的规格。GB/T 9704-2012 5.1：A4，210mm × 297mm。
struct PageSpec {
    double paper_width_mm = 210.0;
    double paper_height_mm = 297.0;
    double margin_top_mm = 37.0;     // 天头
    double margin_right_mm = 26.0;
    double margin_bottom_mm = 35.0;
    double margin_left_mm = 28.0;    // 订口

    [[nodiscard]] double body_width_mm() const noexcept;   // 156
    [[nodiscard]] double body_height_mm() const noexcept;  // 225
};

// GB/T 9704-2012 5.2：版心 156mm × 225mm，每面 22 行、每行 28 字，正文 3 号仿宋。
struct TypeSpec {
    int chars_per_line = 28;
    int lines_per_page = 22;
    int paragraph_indent_chars = 2;  // 每自然段左空二字
    double body_font_pt = 16.0;      // 3 号

    [[nodiscard]] double line_pitch_mm(double body_height_mm) const noexcept;
    [[nodiscard]] double char_pitch_mm(double body_width_mm) const noexcept;
};

struct FontStyle {
    std::string_view family;
    double pt = 16.0;
    bool bold = false;
};

// 各要素的字体字号，见 GB/T 9704-2012 7.2、7.3。
// 每条取值的出处和存疑处记在 docs/国标摘录与待核对.md。
struct ElementStyles {
    FontStyle copy_number{"仿宋", 16.0, false};   // 份号 3 号
    FontStyle secrecy{"黑体", 16.0, false};       // 密级 3 号黑体
    FontStyle urgency{"黑体", 16.0, false};       // 紧急程度 3 号黑体
    FontStyle issuer_mark{"小标宋", 22.0, false}; // 发文机关标志
    FontStyle doc_number{"仿宋", 16.0, false};    // 发文字号 3 号仿宋
    FontStyle signer_name{"楷体", 16.0, false};   // 签发人姓名 3 号楷体
    FontStyle title{"小标宋", 22.0, false};       // 标题 2 号小标宋
    FontStyle recipient{"仿宋", 16.0, false};     // 主送机关 3 号仿宋
    FontStyle body{"仿宋", 16.0, false};          // 正文 3 号仿宋
    FontStyle heading1{"黑体", 16.0, false};      // 一级标题 "一、"
    FontStyle heading2{"楷体", 16.0, false};      // 二级标题 "（一）"
    FontStyle heading3{"仿宋", 16.0, true};       // 三级标题 "1."
    FontStyle footer{"仿宋", 14.0, false};        // 版记 4 号仿宋
    FontStyle page_number{"宋体", 14.0, false};   // 页码 4 号半角宋体
};

struct FormatSpec {
    PageSpec page;
    TypeSpec type;
    ElementStyles styles;
};

// GB/T 9704-2012 的默认取值。要换纸张或改版心，复制一份改字段即可。
[[nodiscard]] const FormatSpec& gb_standard_spec();

}  // namespace aiw
