#pragma once

#include "../../common/type.hpp"
#include "../../common/console.hpp"
#include "../../common/tools.hpp"
#include "../maze_common.hpp"
#include "maze_ui.hpp"

#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>

#include <conio.h>
#include <windows.h>


namespace _maze_
{

namespace _ui_
{

// 选角
inline void pick_symbol()
{
    _con_::clear_screen();
    _con_::put_line( 2, 1, 7,  L"请输入一个常见字符作为玩家符号 (回车默认'7'):");
    std::string s;

    for (;;)
    {
        _con_::show_cursor();
        _con_::gotoxy( 0, 3); _con_::set_color( 0, 7); // 改输入时的位置颜色
        std::getline(std::cin, s);
        _con_::hide_cursor();

        // 判断 //
        if (s.empty()) { player = '7'; return; }
        if (s.size() == 1) { player = s[0]; return; }
        _con_::put_line( 2, 5, 7,  L"你...我...叫你输");
        _con_::put_line(19, 5,12,                   L"一个! 常见的! ");
        _con_::erase_line(3);
    }
}


// 展示颜色选择
inline void show_color_table()
{
    for (ui16 i = 0; i < 16; i++)
    {
        const i32 x = i % 4 * 14, y = 3 + i / 4;
        char buf[16];
        std::snprintf(buf, sizeof(buf), "  %2d:", i);
        _con_::put_line(x, y, 7, to_wide(buf));
        _con_::put_line(x + 5, y, i, to_wide(COLOR_NAMES[i]));
    }
}


// 选颜色
inline void pick_color(i32 which)
{
    i32 A;
    ci8 *T;
    ui16 Def;

    switch (which)
    {
    case COLOR_PLAYER: A = player_A; T = "角色的颜色"; Def = 10; break;
    case COLOR_WALL:   A = wall_A;   T = "墙壁的颜色"; Def =  7; break;
    case COLOR_BG:     A = BG_A;     T = "背景的颜色"; Def =  0; break;
    default:           return;
    }

    _con_::clear_screen();

    char buf[192];
    std::snprintf(buf, sizeof(buf), "-------请选择%s(0-15,回车默认%d:", T, Def);

    const std::wstring head = to_wide(buf);
    const i32 hw = _con_::disp_width(head);
    const std::wstring cname = to_wide(COLOR_NAMES[Def]);

    _con_::put_line(0, 1, 7, head);
    _con_::put_line(hw, 1, Def, cname);
    _con_::put_line(hw + _con_::disp_width(cname), 1, 7, L")-------");

    show_color_table();
    std::string s;

    for (;;)
    {
        _con_::put_line( 0, 8, 7, L"请输入编号: ");
        _con_::show_cursor();
        _con_::gotoxy(12, 8); _con_::set_color( 0, 7); // 改输入时的位置颜色
        std::getline(std::cin, s);
        _con_::hide_cursor();

        // 判断 //
        if (s.empty()) { A = Def; break; }
        i8 *end = nullptr;
        i64 n = std::strtoll(s.c_str(), &end, 10); // 转换成数字
        if (*end == '\0' && n >= 0 && n <= 15) { A = cast_<i32>(n); break; }
        _con_::put_line( 2,10, 7,  L"你瞎吗? ");
        _con_::put_line(10,10,12,          L"0-15");
        _con_::put_line(14,10, 7,              L"看不见?");
        _con_::erase_line(8);
    }

    switch (which)
    {
    case COLOR_PLAYER: player_A = A; break;
    case COLOR_WALL:   wall_A   = A; break;
    case COLOR_BG:     BG_A     = A; break;
    }
}


// 设置迷宫大小
inline void set_maze_size()
{
    for (;;)
    {
        _con_::clear_screen();
        _con_::unlock_window();
        _con_::put_line( 2, 1, 7,   L"请调整你的窗口大小以决定迷宫大小");
        _con_::put_line( 0, 2, 8, L"按'enter'结束调整");
        for (;;) if (_getch() == 13) { break; }

        // 读取调整 //
        _con_::lock_window();
        _con_::get_size(maze_W, maze_H);

        if (maze_W < 5 || maze_H < 5)
        {
            _con_::clear_screen();
            _con_::put_line( 2, 1,12,   L"这么小的迷宫你玩啥呢");
            _con_::then(0, 2, 7);
            continue;
        }

        COORD C_W_max = GetLargestConsoleWindowSize(_con_::H_out);

        if (maze_H + 2 > C_W_max.Y) { maze_H = C_W_max.Y - 2; } // 偷偷改小
        if (maze_W > C_W_max.X)     { maze_W = C_W_max.X; }     // 偷偷改小

        if (maze_W < 5 || maze_H < 5)
        {
            _con_::put_line( 2, 1,12,   L"你的控制台怎么这么小");
            _con_::then(0, 2, 7);
            continue;
        }

        // 复原 //
        _con_::set_size(0, 0, min_W, min_H);
        return;
    }
}

}   // namespace _ui_

}   // namespace _maze_
