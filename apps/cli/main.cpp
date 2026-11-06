#include <algorithm>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "aiw/core/document.h"
#include "aiw/core/draft_text.h"
#include "aiw/core/format_spec.h"
#include "aiw/core/text.h"
#include "aiw/core/validate.h"
#include "aiw/module/module.h"
#include "aiw/plugin/document_plugin.h"
#include "aiw/render/preview.h"

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

using namespace aiw;
using std::string_view;

constexpr string_view kVersion = "0.2.0";

void enable_utf8_console() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

#ifdef _WIN32
// Windows 的命令行参数按系统代码页传进来，中文会变乱码；
// 用宽字符入口接到 UTF-16，再自己转成 UTF-8。
std::string to_utf8(const wchar_t* text) {
    if (text == nullptr) return {};
    const int size = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    if (size <= 0) return {};
    std::string out(static_cast<std::size_t>(size - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, -1, out.data(), size, nullptr, nullptr);
    return out;
}

// 文件名同理：先转 UTF-16，再交给文件系统。
std::filesystem::path to_path(string_view utf8) {
    const int size = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()),
                                         nullptr, 0);
    if (size <= 0) return {};
    std::wstring wide(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), wide.data(), size);
    return std::filesystem::path(wide);
}
#else
std::filesystem::path to_path(string_view utf8) {
    return std::filesystem::path(std::string(utf8));
}
#endif

CivilDate today() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    return CivilDate{local.tm_year + 1900, local.tm_mon + 1, local.tm_mday};
}

bool read_text_file(const std::string& path, std::string& out) {
    std::ifstream file(to_path(path), std::ios::binary);
    if (!file) return false;
    std::ostringstream buffer;
    buffer << file.rdbuf();
    out = buffer.str();
    return true;
}

bool write_text_file(const std::string& path, string_view text) {
    std::ofstream file(to_path(path), std::ios::binary);
    if (!file) return false;
    file.write(text.data(), static_cast<std::streamsize>(text.size()));
    return static_cast<bool>(file);
}

void print_issues(const ValidationReport& report) {
    if (report.issues.empty()) {
        std::cout << "没有发现问题。\n";
        return;
    }
    for (const auto& issue : report.issues) {
        std::cout << "[" << severity_label(issue.severity) << "] " << issue.field << "：" << issue.message;
        if (!issue.basis.empty()) std::cout << "（依据：" << issue.basis << "）";
        std::cout << '\n';
    }
}

int usage() {
    std::cout << "AI2Write · 公文系统模块开发骨架  v" << kVersion << "\n"
              << "\n"
              << "用法：\n"
              << "  aiw plugins                  列出已装的文种插件和它们的要素要求\n"
              << "  aiw kinds                    文种一览表：行文方向、版头、印章、适用范围\n"
              << "  aiw new <文种> [-o 文件]      按文种插件生成草稿骨架（.gwd）\n"
              << "  aiw check <文件>              按国标、文种插件和已装模块自检\n"
              << "  aiw checklist <文件>          打印付印前自查清单\n"
              << "  aiw preview <文件>            看要素清单和折行分页效果\n"
              << "  aiw modules                  列出已装的业务模块\n"
              << "  aiw help                     看这段说明\n"
              << "  aiw version                  版本号\n"
              << "\n"
              << "示例：\n"
              << "  aiw new 通知 -o 通知.gwd\n"
              << "  aiw check 通知.gwd\n"
              << "\n"
              << "退出码：0 通过；1 有错误；2 用法不对；3 读不到文件。\n";
    return 2;
}

int command_kinds() {
    const auto column = [](string_view text, std::size_t width) {
        std::cout << pad_right(text, width);
    };
    column("文种", 12);
    column("行文方向", 16);
    column("版头后缀", 14);
    column("印章", 8);
    std::cout << "适用范围\n";
    for (const auto& document_plugin : plugin::Registry::instance().plugins()) {
        const auto& manifest = document_plugin->manifest();
        column(manifest.name, 12);
        column(flow_dir_label(manifest.dirs), 16);
        column(manifest.mark_suffix.empty() ? "（无）" : manifest.mark_suffix, 14);
        column(manifest.sealable ? "加盖" : "不加盖", 8);
        std::cout << manifest.usage << '\n';
    }
    return 0;
}

int command_plugins() {
    const auto& plugins = plugin::Registry::instance().plugins();
    for (const auto& document_plugin : plugins) {
        const auto& manifest = document_plugin->manifest();
        std::cout << "■ " << manifest.name << "（id：" << manifest.id << "）\n";
        std::cout << "   行文：" << flow_dir_label(manifest.dirs)
                  << "　版头：" << plugin::style_label(manifest.style) << "　后缀："
                  << (manifest.mark_suffix.empty() ? std::string("（无）") : std::string(manifest.mark_suffix))
                  << "　印章：" << (manifest.sealable ? "加盖" : "不加盖")
                  << "　一文一事：" << (manifest.single_topic ? "是" : "否") << '\n';
        if (!manifest.aliases.empty()) {
            std::cout << "   别名：";
            for (std::size_t i = 0; i < manifest.aliases.size(); ++i) {
                if (i != 0) std::cout << "、";
                std::cout << manifest.aliases[i];
            }
            std::cout << '\n';
        }
        std::cout << "   适用：" << manifest.usage << '\n';
        for (const auto& rule : document_plugin->elements()) {
            std::cout << "   - " << plugin::requirement_label(rule.requirement) << " "
                      << plugin::field_label(rule.field);
            if (!rule.note.empty()) std::cout << "：" << rule.note;
            std::cout << '\n';
        }
        std::cout << '\n';
    }
    std::cout << "共 " << plugins.size() << " 个文种插件。\n";
    return 0;
}

int command_modules() {
    const auto& modules = ModuleRegistry::instance().modules();
    if (modules.empty()) {
        std::cout << "没有装任何模块。\n";
        return 0;
    }
    for (const auto& module : modules) {
        std::cout << pad_right(module->id(), 16) << module->name() << "：" << module->summary() << '\n';
    }
    return 0;
}

int command_new(const std::string& kind_name, const std::optional<std::string>& output) {
    const auto* document_plugin = plugin::Registry::instance().find(kind_name);
    if (document_plugin == nullptr) {
        std::cerr << "不认识的文种：" << kind_name << "（用 aiw plugins 看已装了哪些）\n";
        return 2;
    }
    const auto text = draft_scaffold(*document_plugin, today());
    if (output.has_value()) {
        if (!write_text_file(*output, text)) {
            std::cerr << "写不了文件：" << *output << '\n';
            return 3;
        }
        std::cout << "已生成草稿：" << *output << "（文种：" << document_plugin->manifest().name << "）\n";
        return 0;
    }
    std::cout << text;
    return 0;
}

// 读文件并解析。读不到文件返回 false；解析有问题不算失败，留给调用方决定怎么报。
bool read_and_parse(const std::string& path, ParseResult& out) {
    std::string text;
    if (!read_text_file(path, text)) return false;
    out = parse_draft_text(text);
    return true;
}

int command_check(const std::string& path) {
    ParseResult parsed;
    if (!read_and_parse(path, parsed)) {
        std::cerr << "读不到文件：" << path << '\n';
        return 3;
    }

    const auto& document = parsed.document;
    const auto report = ModuleRegistry::instance().run_checks(document, gb_standard_spec());

    std::cout << "文种：" << plugin::plugin_name(document) << "  行文："
              << flow_dir_label(document.flow()) << "  标题：" << document.body.title << "\n\n";

    // 草稿格式的毛病先报，内容照样查，一次看完。
    if (!parsed.problems.issues.empty()) {
        std::cout << "草稿格式：\n";
        print_issues(parsed.problems);
        std::cout << '\n';
    }
    std::cout << "内容与格式：\n";
    print_issues(report);
    std::cout << '\n' << report.summary() << '\n';

    return (report.ok() && parsed.ok()) ? 0 : 1;
}

int command_checklist(const std::string& path) {
    ParseResult parsed;
    if (!read_and_parse(path, parsed)) {
        std::cerr << "读不到文件：" << path << '\n';
        return 3;
    }
    if (!parsed.ok()) {
        std::cout << "草稿本身有问题，先修这些：\n";
        print_issues(parsed.problems);
        return 1;
    }

    bool printed = false;
    for (const auto& module : ModuleRegistry::instance().modules()) {
        const auto text = module->report(parsed.document);
        if (text.empty()) continue;
        printed = true;
        std::cout << "【" << module->name() << "】\n" << text << '\n';
    }
    if (!printed) std::cout << "已装模块都没有提供自查清单。\n";
    return 0;
}

int command_preview(const std::string& path) {
    ParseResult parsed;
    if (!read_and_parse(path, parsed)) {
        std::cerr << "读不到文件：" << path << '\n';
        return 3;
    }
    if (!parsed.ok()) {
        std::cout << "草稿本身有问题，先修这些：\n";
        print_issues(parsed.problems);
        return 1;
    }
    std::cout << render_element_list(parsed.document) << '\n';
    std::cout << render_text_preview(parsed.document, gb_standard_spec()) << '\n';
    return 0;
}

std::optional<std::string> find_flag_value(const std::vector<std::string>& args, string_view flag) {
    for (std::size_t i = 1; i + 1 < args.size(); ++i) {
        if (args[i] == flag) return args[i + 1];
    }
    return std::nullopt;
}

int run(const std::vector<std::string>& args) {
    if (args.size() < 2) return usage();
    const std::string& command = args[1];

    if (command == "help" || command == "-h" || command == "--help") {
        usage();
        return 0;
    }
    if (command == "version" || command == "-v" || command == "--version") {
        std::cout << "aiw " << kVersion << '\n';
        return 0;
    }
    if (command == "kinds") return command_kinds();
    if (command == "plugins") return command_plugins();
    if (command == "modules") return command_modules();

    if (command == "new") {
        if (args.size() < 3) {
            std::cerr << "用法：aiw new <文种> [-o 文件]\n";
            return 2;
        }
        return command_new(args[2], find_flag_value(args, "-o"));
    }

    if (command == "check" || command == "checklist" || command == "preview") {
        if (args.size() < 3) {
            std::cerr << "用法：aiw " << command << " <文件>\n";
            return 2;
        }
        const auto& path = args[2];
        if (command == "check") return command_check(path);
        if (command == "checklist") return command_checklist(path);
        return command_preview(path);
    }

    std::cerr << "不认识的命令：" << command << "\n\n";
    usage();
    return 2;
}

}  // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
    enable_utf8_console();
    std::vector<std::string> args;
    args.reserve(static_cast<std::size_t>(argc));
    for (int i = 0; i < argc; ++i) args.push_back(to_utf8(argv[i]));
    return run(args);
}
#else
int main(int argc, char** argv) {
    std::vector<std::string> args;
    args.reserve(static_cast<std::size_t>(argc));
    for (int i = 0; i < argc; ++i) args.emplace_back(argv[i]);
    return run(args);
}
#endif
