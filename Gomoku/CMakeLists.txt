cmake_minimum_required(VERSION 3.21)

project(Gomoku LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()


# ---------------------------------------------------------------- SFML
# 本机 SFML 3.1.0 是 MSVC 版（lib 下全是 .lib），MinGW 链接不了
if (MINGW)
    message(FATAL_ERROR
        "SFML 3.1.0 (D:/Program Files/SFML-3.1.0) 是 MSVC 版，MinGW 无法链接 .lib。\n"
        "请用 Visual Studio 生成器：\n"
        "  cmake -S . -B build -G \"Visual Studio 18 2026\" -A x64\n"
        "或直接改用 Gomoku.vcxproj。")
endif()

if (NOT DEFINED SFML_DIR)
    if (CMAKE_SIZEOF_VOID_P EQUAL 4)
        set(SFML_DIR "D:/Program Files/workbuddy/2026-10-28-22-21-47/.workbuddy/tools/sfml-3.1.0-x86/lib/cmake/SFML")
    else()
        set(SFML_DIR "D:/Program Files/SFML-3.1.0/lib/cmake/SFML")
    endif()
endif()

message(STATUS "Gomoku: ${CMAKE_SIZEOF_VOID_P} 字节指针 -> SFML at ${SFML_DIR}")

# 只链接用到的三个模块；audio 源码零引用，不链
find_package(SFML 3 COMPONENTS Graphics Window System REQUIRED)


# ---------------------------------------------------------------- 目标
# 引擎/UI 全部 header-only；main_game.cpp 是唯一编译单元。
# DPI 在 ui/UI_OPEN.hpp 内联，单文件字体由 tools/make_font_header.cpp 生成头文件。
add_executable(Gomoku src/main_game.cpp)

# 头文件分在 src/core src/engine src/ui 三个子目录，include 统一从 src 写起
target_include_directories(Gomoku PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_link_libraries(Gomoku PRIVATE
    SFML::Graphics
    SFML::Window
    SFML::System
)

if (MSVC)
    # 源码为 UTF-8 无 BOM，不加 /utf-8 会按本地代码页误读中文注释
    target_compile_options(Gomoku PRIVATE /utf-8 /permissive- /EHsc /Oi)
    # 对齐 vcxproj 的 WholeProgramOptimization
    set_property(TARGET Gomoku PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
else()
    target_compile_options(Gomoku PRIVATE -Wall -Wextra -O2)
endif()


# ---------------------------------------------------------------- 运行时资源
# SFML 的 DLL（含 -d 后缀，由配置决定），从 imported target 自动取
add_custom_command(TARGET Gomoku POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_RUNTIME_DLLS:Gomoku>"
            "$<TARGET_FILE_DIR:Gomoku>"
    COMMAND_EXPAND_LISTS
    COMMENT "复制 SFML 运行时 DLL"
)

# ui/font.hpp 用相对路径 "msyh.ttf" 打开，只查工作目录，必须和 exe 同目录
# 字体是 tools/asset/make_font_subset.py 从系统雅黑裁出的子集，跟着仓库走
add_custom_command(TARGET Gomoku POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/asset/msyh.ttf"
            "$<TARGET_FILE_DIR:Gomoku>/msyh.ttf"
    COMMENT "复制字体 msyh.ttf"
)
