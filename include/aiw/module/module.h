#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "aiw/core/document.h"
#include "aiw/core/format_spec.h"
#include "aiw/core/validate.h"

namespace aiw {

// 一个公文业务模块。骨架只负责加载和调度，具体规则写在模块里。
//
// 新模块三步：
//   1. 在 modules/ 下建一个目录 modules/<模块名>/；
//   2. 写一个类继承 IModule，文件末尾用 AIW_REGISTER_MODULE(你的类) 挂上；
//   3. 在 CMakeLists.txt 里加一个静态库，并把名字加进 AIW_MODULES。
class IModule {
public:
    virtual ~IModule() = default;

    // 稳定标识，命令行和日志里用它，不要改。
    virtual std::string_view id() const = 0;
    // 给人看的名字。
    virtual std::string_view name() const = 0;
    // 一句话说明这个模块管什么。
    virtual std::string_view summary() const = 0;

    // 往共享检查结果里追加本模块的意见。
    virtual void check(const GongwenDocument& document,
                       const FormatSpec& spec,
                       ValidationReport& report) const {
        (void)document;
        (void)spec;
        (void)report;
    }

    // 可选：模块自己的文本输出，例如自查清单。
    [[nodiscard]] virtual std::string report(const GongwenDocument& document) const {
        (void)document;
        return {};
    }
};

class ModuleRegistry {
public:
    static ModuleRegistry& instance();

    void add(std::unique_ptr<IModule> module);

    [[nodiscard]] const std::vector<std::unique_ptr<IModule>>& modules() const noexcept {
        return modules_;
    }

    // 核心校验 + 所有模块的意见。
    [[nodiscard]] ValidationReport run_checks(const GongwenDocument& document,
                                             const FormatSpec& spec) const;

private:
    ModuleRegistry() = default;
    std::vector<std::unique_ptr<IModule>> modules_;
};

namespace detail {
struct ModuleRegistrar {
    explicit ModuleRegistrar(std::unique_ptr<IModule> module);
};
}  // namespace detail

}  // namespace aiw

// 放在模块的 .cpp 文件末尾，静态初始化时自动注册。
#define AIW_REGISTER_MODULE(Class)                                  \
    namespace {                                                     \
    const ::aiw::detail::ModuleRegistrar aiw_module_registrar_##Class( \
        std::make_unique<Class>());                                 \
    }  // namespace
