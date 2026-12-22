#pragma once

// 字体内嵌开关
//   · 编进程序的是雅黑子集 (src/ui/font_data.hpp, 由 tools/asset/make_font_header.cpp 生成),
//     UI_OPEN.hpp 在 GOMOKU_FONT_EMBED 下把它交给 _ui_::g_font_mem, 运行时不再找 msyh.ttf.
//   · SFML 仍按工程配置链接: 动态 sfml-graphics.lib 还是要旁边的 DLL, 只有静态
//     sfml-graphics-s.lib 才是自包含.
// 真单文件 exe = 本文件 + SFML 静态链接 + /SUBSYSTEM:WINDOWS, 见
//   tools/build/build_single.ps1                    (命令行)
//   Gomoku.vcxproj 的 SingleFile|x64 / Win32  (VS)
//   docs/05-build-release.md 的 2.5

#if !__has_include("ui/font_data.hpp")
#error "font embed needs ui/font_data.hpp; run tools/asset/make_font_header.cpp first"
#endif

#define GOMOKU_FONT_EMBED 1
#include "ui/font_data.hpp"
