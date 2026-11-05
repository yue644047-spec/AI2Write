cmake_minimum_required(VERSION 3.24)

project(AI2Write
        VERSION 0.1.0
        DESCRIPTION "公文系统模块开发骨架"
        LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8 /W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# 共享核心：公文数据模型、国标版式常数、要素校验、草稿交换格式。
# 这一层不依赖任何界面库，模块和界面都可以直接用它。
# ---------------------------------------------------------------------------
add_library(aiw_core STATIC
    src/core/text.cpp
    src/core/units.cpp
    src/core/document_kind.cpp
    src/core/document.cpp
    src/core/format_spec.cpp
    src/core/validate.cpp
    src/core/draft_text.cpp
)
target_include_directories(aiw_core PUBLIC include)
target_compile_features(aiw_core PUBLIC cxx_std_20)

# ---------------------------------------------------------------------------
# 版面计算与文本预览：按版心每行多少字、每页多少行折行分页。
# 以后的 PDF / Word 导出也应从这里长出来，而不是另起一套。
# ---------------------------------------------------------------------------
add_library(aiw_render STATIC
    src/render/layout.cpp
    src/render/preview.cpp
)
target_link_libraries(aiw_render PUBLIC aiw_core)

# ---------------------------------------------------------------------------
# 模块接口与注册表。每个业务模块是一个静态库，靠注册宏挂进来。
# ---------------------------------------------------------------------------
add_library(aiw_module_api STATIC
    src/module/registry.cpp
)
target_link_libraries(aiw_module_api PUBLIC aiw_core)

# 已装上的模块。新增模块：写一个目录，注册宏挂上，再加两行到这里。
add_library(aiw_module_formal_rules STATIC modules/formal_rules/formal_rules.cpp)
target_link_libraries(aiw_module_formal_rules PUBLIC aiw_module_api)

add_library(aiw_module_print_check STATIC modules/print_check/print_check.cpp)
target_link_libraries(aiw_module_print_check PUBLIC aiw_module_api aiw_render)

set(AIW_MODULES
    aiw_module_formal_rules
    aiw_module_print_check
)

# ---------------------------------------------------------------------------
# 命令行壳。界面没定之前用它验证核心；以后换 Qt / Web 只需要换这一层。
# ---------------------------------------------------------------------------
add_executable(aiw apps/cli/main.cpp)
target_link_libraries(aiw PRIVATE
    aiw_core
    aiw_render
    aiw_module_api
    $<LINK_LIBRARY:WHOLE_ARCHIVE,${AIW_MODULES}>
)

# ---------------------------------------------------------------------------
# 测试
# ---------------------------------------------------------------------------
add_executable(aiw_tests
    tests/main.cpp
    tests/core_tests.cpp
    tests/module_tests.cpp
)
target_link_libraries(aiw_tests PRIVATE
    aiw_core
    aiw_render
    aiw_module_api
    $<LINK_LIBRARY:WHOLE_ARCHIVE,${AIW_MODULES}>
)
target_include_directories(aiw_tests PRIVATE tests)

enable_testing()
add_test(NAME core_tests COMMAND aiw_tests)
set_tests_properties(core_tests PROPERTIES TIMEOUT 60)
