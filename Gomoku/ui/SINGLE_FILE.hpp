#pragma once

// 单文件模式开关：在 main_game.cpp 里 include 本文件即开启，不 include 就是普通模式。
// 字体数据由 win/make_font_header.cpp 生成到 ui/font_data.hpp。

#if !__has_include("ui/font_data.hpp")
#error "single-file mode needs ui/font_data.hpp; run win/make_font_header.cpp first"
#endif

#define GOMOKU_SINGLE_FILE 1
#include "ui/font_data.hpp"
