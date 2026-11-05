#include "aiw/module/module.h"

#include <utility>

namespace aiw {

ModuleRegistry& ModuleRegistry::instance() {
    static ModuleRegistry registry;
    return registry;
}

void ModuleRegistry::add(std::unique_ptr<IModule> module) {
    if (module) modules_.push_back(std::move(module));
}

ValidationReport ModuleRegistry::run_checks(const GongwenDocument& document,
                                           const FormatSpec& spec) const {
    auto report = validate(document, spec);
    for (const auto& module : modules_) {
        module->check(document, spec, report);
    }
    return report;
}

namespace detail {

ModuleRegistrar::ModuleRegistrar(std::unique_ptr<IModule> module) {
    ModuleRegistry::instance().add(std::move(module));
}

}  // namespace detail

}  // namespace aiw
