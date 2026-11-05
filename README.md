# AI2Write · 公文系统模块开发骨架

给各种形式的公文系统做模块的底座。共享核心只做三件事：**公文数据模型、国标版式常数、要素校验**；业务规则按模块往里加，界面层最后换。

当前状态：核心 + 命令行壳 + 2 个示例模块可跑，28 个测试全通过。

## 构建

需要 Visual Studio（自带 MSVC）和 CMake 3.24 以上，本机是 Visual Studio 18 + CMake 4.4。

```powershell
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

产物：`build\Release\aiw.exe`（命令行）、`build\Release\aiw_tests.exe`（测试）。
界面还没定，命令行这一层就是"临时脸"，以后换成 Qt 或 Web 只动 `apps/`，核心不动。

## 命令行

```powershell
aiw kinds                               # 15 种法定公文、行文方向、版头样式、适用范围
aiw new 通知 -o 通知.gwd                 # 按文种生成草稿骨架
aiw check 通知.gwd                       # 要素齐全性 + 格式合规 + 业务规则一起查
aiw checklist 通知.gwd                   # 付印前自查清单
aiw preview 通知.gwd                     # 要素清单 + 按版心折行分页的文本预览
aiw modules                             # 已装模块
```

退出码：0 通过、1 有错误、2 用法不对、3 读不到文件。
中文文件名和中文参数都支持（Windows 下用宽字符入口，路径按 UTF-8 转 UTF-16 处理）。

## 目录

```
include/aiw/core/      共享核心的头：文种表、数据模型、版式常数、校验、草稿格式
include/aiw/render/    版面计算与文本预览
include/aiw/module/    模块接口与注册表
src/core/              共享核心实现
src/render/            折行、分页、预览
src/module/            注册表实现
modules/               业务模块，一个目录一个
apps/cli/              命令行壳
tests/                 测试（自带极简框架，不引第三方库）
examples/              示例草稿
docs/                  国标取值、要素对照、草稿格式
notes/                 开发笔记
```

## 共享核心能干什么

| 能力 | 入口 | 说明 |
| --- | --- | --- |
| 15 种法定公文 | `all_kinds()` `kind_info()` `parse_kind()` | 文种、行文方向、版头后缀、是否盖章、是否一文一事、适用范围 |
| 版式常数 | `gb_standard_spec()` | A4、版心 156×225mm、天头 37mm、订口 28mm、每面 22 行 × 每行 28 字、各要素字体字号 |
| 单位换算 | `mm_to_pt()` `font_size_pt()` | 毫米/磅互换，"三号"→16 磅 |
| 数据模型 | `GongwenDocument` | 版头、主体、版记三段，字段与公文写作顺序一致 |
| 要素校验 | `validate()` | 发文字号格式、密级、份号、签发人、标题、主送、成文日期、附件、印章、版记、页数估算 |
| 草稿交换 | `parse_draft_text()` `write_draft_text()` | 纯文本 `.gwd`，一行一个「键: 值」，写读稳定 |
| 折行分页 | `wrap_text()` `layout_body()` | 按每行 28 字折行，西文词组整体不拆行；每页 22 行分页 |

校验结果分三级：**错误**（不合规，必须改）、**警告**（有风险或不合惯例）、**提示**（自检参考）。每条都带依据，例如 `GB/T 9704-2012 7.2.4`。

## 加一个模块

1. 建 `modules/<模块名>/<模块名>.cpp`，写一个类继承 `aiw::IModule`，实现 `id()` `name()` `summary()`，按需覆盖 `check()`（往检查结果里加自己的意见）和 `report()`（输出自己的清单）。
2. 文件末尾 `AIW_REGISTER_MODULE(你的类);`
3. `CMakeLists.txt` 里加一个静态库，把名字加进 `AIW_MODULES`。

模块靠静态注册挂进来，`aiw modules` 能立刻看到，`aiw check` 会自动跑它的规则。已有例子：

- `formal-rules` 行文规则：文种与行文方向是否对得上、上行下行口吻是否混用、批复和纪要是否写错对象。
- `print-check` 付印自检：分页行数、末页是不是太空、正文提到附件但没写附件说明、版记是否齐全。

## 待定的事

- 界面层（Qt 还是 Web）没定，现在只有命令行。
- 导出 Word / PDF 还没做，版面计算已经留好了位置（`src/render/`）。
- 国标里几处没把握的取值单独记在 `docs/国标摘录与待核对.md`，需要拿正式文件核对。
