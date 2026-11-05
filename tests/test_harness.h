#pragma once

// 极简测试框架：注册用例、断言失败即抛异常、main 汇总结果。
// 不引第三方库，是为了这个项目里任何机器都能直接编译。

#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace aiw::test {

using CaseFn = void (*)();

struct Case {
    std::string name;
    CaseFn fn;
};

inline std::vector<Case>& cases() {
    static std::vector<Case> registry;
    return registry;
}

struct Registrar {
    Registrar(const char* name, CaseFn fn) { cases().push_back(Case{name, fn}); }
};

// 断言失败时把两边的值写进报错信息。
inline std::string show(const std::string& value) { return value; }
inline std::string show(std::string_view value) { return std::string(value); }
inline std::string show(const char* value) { return std::string(value); }
inline std::string show(bool value) { return value ? "true" : "false"; }

template <typename T>
    requires std::is_integral_v<T> && (!std::is_same_v<T, bool>)
std::string show(T value) {
    return std::to_string(value);
}

template <typename T>
    requires std::is_floating_point_v<T>
std::string show(T value) {
    return std::to_string(value);
}

template <typename T>
    requires(!std::is_integral_v<T> && !std::is_floating_point_v<T> &&
             !std::is_same_v<T, std::string> && !std::is_same_v<T, std::string_view>)
std::string show(const T& value) {
    if constexpr (requires { value.to_string(); }) {
        return value.to_string();
    } else if constexpr (requires(std::ostream& out) { out << value; }) {
        std::ostringstream out;
        out << value;
        return out.str();
    } else {
        return "<不可打印>";
    }
}

}  // namespace aiw::test

#define AIW_TEST(test_name)                                                          \
    static void aiw_test_##test_name();                                              \
    static const ::aiw::test::Registrar aiw_registrar_##test_name(#test_name,         \
                                                                 &aiw_test_##test_name); \
    static void aiw_test_##test_name()

#define AIW_CHECK(condition)                                                                  \
    do {                                                                                      \
        if (!(condition)) {                                                                   \
            throw std::runtime_error(std::string(__FILE__) + ":" + std::to_string(__LINE__) + \
                                     " 断言不成立：" #condition);                              \
        }                                                                                     \
    } while (false)

#define AIW_CHECK_EQ(left, right)                                                              \
    do {                                                                                       \
        const auto& aiw_left = (left);                                                         \
        const auto& aiw_right = (right);                                                      \
        if (!(aiw_left == aiw_right)) {                                                        \
            throw std::runtime_error(std::string(__FILE__) + ":" + std::to_string(__LINE__) +  \
                                     " 期望相等：" #left " == " #right "，实际左边为 " +       \
                                     ::aiw::test::show(aiw_left) + "，右边为 " +               \
                                     ::aiw::test::show(aiw_right));                            \
        }                                                                                      \
    } while (false)
