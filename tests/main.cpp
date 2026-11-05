#include <exception>
#include <iostream>

#include "test_harness.h"

int main() {
    int failed = 0;
    for (const auto& test : aiw::test::cases()) {
        try {
            test.fn();
            std::cout << "[通过] " << test.name << '\n';
        } catch (const std::exception& error) {
            ++failed;
            std::cout << "[失败] " << test.name << "\n       " << error.what() << '\n';
        }
    }
    std::cout << "\n共 " << aiw::test::cases().size() << " 个用例，失败 " << failed << " 个。\n";
    return failed == 0 ? 0 : 1;
}
