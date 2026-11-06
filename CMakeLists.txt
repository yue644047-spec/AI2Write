cmake_minimum_required(VERSION 3.24)

project(AI2Write
        VERSION 0.2.0
        DESCRIPTION "公文系统模块开发骨架：一个文种一个插件"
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
# 共享核心：公文数据模型、国标版式常数、通用校验、草稿格式、插件注册表。
# 核心不认识任何具体文种——文种由 plugins/ 下的插件自报家门。
# ---------------------------------------------------------------------------
add_library(aiw_core STATIC
    src/core/text.cpp
    src/core/units.cpp
    src/core/flow.cpp
    src/core/document.cpp
    src/core/format_spec.cpp
    src/core/validate.cpp
    src/core/draft_text.cpp
    src/plugin/registry.cpp
)
target_include_directories(aiw_core PUBLIC include)
target_compile_features(aiw_core PUBLIC cxx_std_20)

# ---------------------------------------------------------------------------
# 版面计算与文本预览
# ---------------------------------------------------------------------------
add_library(aiw_render STATIC
    src/render/layout.cpp
    src/render/preview.cpp
)
target_link_libraries(aiw_render PUBLIC aiw_core)

# ---------------------------------------------------------------------------
# 跨文种的业务模块（行文口吻、付印自检），与文种无关
# ---------------------------------------------------------------------------
add_library(aiw_module_api STATIC
    src/module/registry.cpp
)
target_link_libraries(aiw_module_api PUBLIC aiw_core)

add_library(aiw_module_formal_rules STATIC modules/formal_rules/formal_rules.cpp)
target_link_libraries(aiw_module_formal_rules PUBLIC aiw_module_api)

add_library(aiw_module_print_check STATIC modules/print_check/print_check.cpp)
target_link_libraries(aiw_module_print_check PUBLIC aiw_module_api aiw_render)

set(AIW_MODULES
    aiw_module_formal_rules
    aiw_module_print_check
)

# ---------------------------------------------------------------------------
# 文种插件：一个文种一个静态库，加一种公文就在这张表里加一个名字。
# 静态库靠注册宏自报家门，所以主程序要用 WHOLE_ARCHIVE 整包链进来。
# ---------------------------------------------------------------------------
set(AIW_DOCUMENT_PLUGIN_NAMES
    jueyi      # 决议
    jueding    # 决定
    mingling   # 命令（令）
    gongbao    # 公报
    gonggao    # 公告
    tonggao    # 通告
    yijian     # 意见
    tongzhi    # 通知
    tongbao    # 通报
    baogao     # 报告
    qingshi    # 请示
    pifu       # 批复
    yian       # 议案
    han        # 函
    jiyao      # 纪要
)

set(AIW_DOCUMENT_PLUGINS)
foreach(plugin IN LISTS AIW_DOCUMENT_PLUGIN_NAMES)
    add_library(aiw_doc_${plugin} STATIC plugins/${plugin}/plugin.cpp)
    target_link_libraries(aiw_doc_${plugin} PUBLIC aiw_core)
    list(APPEND AIW_DOCUMENT_PLUGINS aiw_doc_${plugin})
endforeach()

# ---------------------------------------------------------------------------
# 命令行壳。界面没定之前用它验证核心；以后换 Qt / Web 只换这一层。
# ---------------------------------------------------------------------------
add_executable(aiw apps/cli/main.cpp)
target_link_libraries(aiw PRIVATE
    aiw_core
    aiw_render
    aiw_module_api
    $<LINK_LIBRARY:WHOLE_ARCHIVE,${AIW_DOCUMENT_PLUGINS},${AIW_MODULES}>
)

# ---------------------------------------------------------------------------
# 测试
# ---------------------------------------------------------------------------
add_executable(aiw_tests
    tests/main.cpp
    tests/core_tests.cpp
    tests/module_tests.cpp
)
target_include_directories(aiw_tests PRIVATE tests)
target_link_libraries(aiw_tests PRIVATE
    aiw_core
    aiw_render
    aiw_module_api
    $<LINK_LIBRARY:WHOLE_ARCHIVE,${AIW_DOCUMENT_PLUGINS},${AIW_MODULES}>
)

enable_testing()
add_test(NAME core_tests COMMAND aiw_tests)
set_tests_properties(core_tests PROPERTIES TIMEOUT 60)
