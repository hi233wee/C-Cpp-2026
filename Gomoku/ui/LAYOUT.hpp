#pragma once

#include "core/DEF.hpp"


// 三端共用的几何：棋盘格子、边距、右侧面板宽度
inline constexpr cui16 CELL   = 44;
inline constexpr cui16 OFFSET = 40;
inline constexpr cui16 SIDE   = OFFSET * 2 + CELL * (SIZE - 1);   // 棋盘像素边长
inline constexpr cui16 PANEL_W = 250;                             // 右侧面板宽度
