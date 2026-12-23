#pragma once

#include "../../common/type.hpp"
#include "../../common/console.hpp"
#include "../../common/tools.hpp"
#include "../push_boxes_common.hpp"
#include "push_boxes_ui.hpp"

#include <conio.h>


namespace _push_boxes_
{

namespace _ui_
{

// 画一格
inline void draw_cell(i32 x, i32 y)
{
    switch (MAP[y][x])
    {
        case 36: _con_::put_line(x + OX, y + OY,  6, to_wide(DISP[36])); break; // '$' // 没归位: 暗黄
        case 64: _con_::put_line(x + OX, y + OY, 11, to_wide(DISP[64])); break; // '@' // 玩家: 青
        case 46: _con_::put_line(x + OX, y + OY, 12, to_wide(DISP[46])); break; // '.' // 目标: 红
        case 42: _con_::put_line(x + OX, y + OY, 10, to_wide(DISP[42])); break; // '*' // 归位: 绿
        case 43: _con_::put_line(x + OX, y + OY,  3, to_wide(DISP[43])); break; // '+' // 玩家在目标: 暗青
        case 35: _con_::put_line(x + OX, y + OY, 15, to_wide(DISP[35])); break; // '#' // 墙
        case 55: _con_::put_line(x + OX, y + OY,  8, to_wide(DISP[55])); break; // '7' // 边界
        case 32: _con_::put_line(x + OX, y + OY,  8, to_wide(DISP[32])); break; // ' ' // 空
    }
}


// 获取方向 // 返回是否继续 // 没方向为重置
inline i32 get_dir(i32 &dx, i32 &dy)
{
    for (i32 key;;)
    {
        key = _getch();

        switch (key)
        {
        case 0: case 224: // 功能键 / 方向键
            key = _getch();
            switch (key)
            {
            case 72:  dy = -1; return true; // ↑
            case 80:  dy =  1; return true; // ↓
            case 75:  dx = -1; return true; // ←
            case 77:  dx =  1; return true; // →
            } break;
        case 119: case 87: dy = -1; return true; // 'w' 'W'
        case 115: case 83: dy =  1; return true; // 's' 'S'
        case  97: case 65: dx = -1; return true; // 'a' 'A'
        case 100: case 68: dx =  1; return true; // 'd' 'D'
        case 114: case 82: return true; // 'r' 'R'
        case 27:           return false;
        }
    }
}


// 绘制整个地图
inline void draw_map()
{
    for (ui64 y = 0; y < MAP.size(); y++)
        for (ui64 x = 0; x < MAP[y].size(); x++)
        {
            draw_cell(x, y);
        }
}


// 开始的准备
inline void start_play()
{
    _con_::clear_screen();

    // 窗口 //
    if (_con_::set_size(map_W, MAP.size() + 4, min_W, min_H))   // 上下留两行
    {
        _con_::put_line( 3, 1,12,   L"你的控制台太小了");
        _con_::put_line( 3, 2,14,   L"装不下这关地图");
        _con_::then(0, 3, 7);
    }
    _con_::get_size(_con_::C_col, _con_::C_row);

    // 导航 //
    _con_::put_line((_con_::C_col - cast_<i32>(CHOSEN.size())) / 2, 0, 7, to_wide(CHOSEN));
    _con_::put_line((_con_::C_col - 36) / 2, _con_::C_row - 2, 7, L"↑↓←→ w/s/a/d 移动 | esc 退出 | r 重开");

    // 绘图 //
    OX = (_con_::C_col - map_W     ) / 2;
    OY = (_con_::C_row - MAP.size()) / 2;
    draw_map();
}

}   // namespace _ui_

}   // namespace _push_boxes_
