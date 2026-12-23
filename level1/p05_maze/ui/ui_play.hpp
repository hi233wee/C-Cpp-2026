#pragma once

#include "../../common/type.hpp"
#include "../../common/console.hpp"
#include "../maze_common.hpp"
#include "maze_ui.hpp"

#include <string>

#include <conio.h>


namespace _maze_
{

namespace _ui_
{

// 地图字符 // 返回字符并设置属性
inline wchar_t maze_cell(char c, ui16 &attr)
{
    switch (c)
    {
    case 35: attr = (BG_A << 4) | wall_A; return L'█'; // '#'
    case 55: attr = (BG_A << 4) | wall_A; return L'▒'; // '7'
    case 32: attr = (BG_A << 4) |   BG_A; return L' '; // ' '
    case 83: attr = (BG_A << 4) |     10; return L'S';
    case 69: attr = (BG_A << 4) |     12; return L'E';
    }
    attr = (BG_A << 4) | BG_A;
    return L' ';
}


// 绘制迷宫
inline void draw_maze()
{
    for (i32 y = 0; y < maze_H; y++)
    {
        std::wstring run;
        ui16 attr = 0;
        i32 start = 0;
        bool has = false; // 是否进入第一行

        for (i32 x = 0; x <= maze_W; x++)
        {
            if (x == maze_W)
            {
                if (has) { _con_::put_line(start + OX, y + OY, attr, run); }
                break;
            }

            ui16 a = 0;
            const wchar_t ch = maze_cell(maze[y][x], a);
            if (!has) { has = true; attr = a; start = x; run.clear(); }
            if (a != attr)
            {
                _con_::put_line(start + OX, y + OY, attr, run);
                attr = a;
                start = x;
                run.clear();
            }
            run += ch;
        }
    }
}


// 开始
inline void start_play()
{
    // 放大缓冲区 //
    _con_::set_size(maze_W, maze_H + 2, min_W, min_H);
    _con_::clear_screen(BG_A);
    _con_::get_size(_con_::C_col, _con_::C_row);

    // 计算偏移 //
    OX = (_con_::C_col - maze_W) / 2;
    OY = (_con_::C_row - maze_H) / 2 - 1;

    // 底部导航 //
    _con_::put_line((_con_::C_col - 45) / 2, _con_::C_row - 2,
        (BG_A << 4) | wall_A, L"↑↓←→ w/s/a/d 移动 | esc 退出 | S 入口  E 出口 "); // 45 格

    // 迷宫, 开! //
    draw_maze();
}


// 打印玩家
inline void put_player(i32 px, i32 py)
{
    _con_::put_line(px + OX, py + OY, (BG_A << 4) | player_A,
        std::wstring(1, cast_<wchar_t>(player)));
}


// 打印一格地图
inline void put_cell(i32 px, i32 py)
{
    ui16 attr;
    const wchar_t ch = maze_cell(maze[py][px], attr);
    _con_::put_line(px + OX, py + OY, attr, std::wstring(1, ch));
}


// 接收方向 // 返回是否退出
inline bool get_dir(i32 &dx, i32 &dy)
{
    i32 key = _getch();
    if (key == 27) { return false; }

    // 方向 //
    dx = 0, dy = 0;

    switch (key)
    {
    case 119: case 87: dy = -1; break; // 'w' 'W'
    case 115: case 83: dy =  1; break; // 's' 'S'
    case  97: case 65: dx = -1; break; // 'a' 'A'
    case 100: case 68: dx =  1; break; // 'd' 'D'
    case 0: case 224:
        key = _getch();
        switch (key)
        {
        case 72: dy = -1; break; // ↑
        case 80: dy =  1; break; // ↓
        case 75: dx = -1; break; // ←
        case 77: dx =  1; break; // →
        }
    }
    return true;
}

}   // namespace _ui_

}   // namespace _maze_
