#pragma once

#include "../../common/type.hpp"
#include "../../common/console.hpp"
#include "../../common/tools.hpp"
#include "../maze_common.hpp"
#include "maze_ui.hpp"

#include <cstdio>

#include <conio.h>
#include <windows.h>


namespace _maze_
{

namespace _ui_
{

// 1-15 随机颜色, 避开黑色
inline i32 Rand_color()
{
    return Rand<i32>(1, 15);
}


// 设置界面 // k 为按键 (0 退出)
inline void set_screen(i32 &k)
{
    _con_::clear_screen();
    _con_::put_line(13, 1, 7, L"╔════════════════════════╗");
    _con_::put_line(13, 2, 7, L"║        ┌──────┐        ║");
    _con_::put_line(13, 3, 7, L"║        │ 设置 │        ║");
    _con_::put_line(13, 4, 7, L"║        └──────┘        ║");
    _con_::put_line(13, 5, 7, L"║      1. 角色符号       ║");
    _con_::put_line(13, 6, 7, L"║      2. 角色颜色       ║");
    _con_::put_line(13, 7, 7, L"║      3. 墙壁颜色       ║");
    _con_::put_line(13, 8, 7, L"║      4. 背景颜色       ║");
    _con_::put_line(13, 9, 7, L"║      5. 地图大小       ║");
    _con_::put_line(13,10, 7, L"╟──────────┬──┬──────────╢");
    _con_::put_line(13,11, 7, L"║ 数字选择 │77│ esc 退出 ║");
    _con_::put_line(13,12, 7, L"╚══════════╧══╧══════════╝");
    _con_::put_line(22, 2,10,          L"┌──────┐");
    _con_::put_line(22, 3,10,          L"│ 设置 │");
    _con_::put_line(22, 4,10,          L"└──────┘");
    _con_::put_line(20, 5,14,        L"1.");
    _con_::put_line(20, 6,14,        L"2.");
    _con_::put_line(20, 7,14,        L"3.");
    _con_::put_line(20, 8,14,        L"4.");
    _con_::put_line(20, 9,14,        L"5.");
    _con_::put_line(23, 5,11,           L"角色符号");
    _con_::put_line(23, 6,11,           L"角色颜色");
    _con_::put_line(23, 7,11,           L"墙壁颜色");
    _con_::put_line(23, 8,11,           L"背景颜色");
    _con_::put_line(23, 9,11,           L"地图大小");
    _con_::put_line(15,11,10,   L"数字选择");
    _con_::put_line(29,11,10,                 L"esc 退出");
    for (i32 key;;)
    {
        key = _getch();

        switch (key)
        {
        case 27: k = 0; return;
        case 49: k = 1; return; // '1'
        case 50: k = 2; return; // '2'
        case 51: k = 3; return; // '3'
        case 52: k = 4; return; // '4'
        case 53: k = 5; return; // '5'
        }
    }
}


// 主界面 // k 为按键 (0 退出)
inline void main_screen(i32 &k)
{
    _con_::clear_screen();
    _con_::put_line(13, 2, 7, L"╔════════════════════════╗");
    _con_::put_line(13, 3, 7, L"║        ┌──────┐        ║");
    _con_::put_line(13, 4, 7, L"║        │ 菜单 │        ║");
    _con_::put_line(13, 5, 7, L"║        └──────┘        ║");
    _con_::put_line(13, 6, 7, L"║        1. 开始         ║");
    _con_::put_line(13, 7, 7, L"║        2. 设置         ║");
    _con_::put_line(13, 8, 7, L"╟──────────┬──┬──────────╢");
    _con_::put_line(13, 9, 7, L"║ 数字选择 │77│ esc 退出 ║");
    _con_::put_line(13,10, 7, L"╚══════════╧══╧══════════╝");
    _con_::put_line(22, 3,10,          L"┌──────┐");
    _con_::put_line(22, 4,10,          L"│ 菜单 │");
    _con_::put_line(22, 5,10,          L"└──────┘");
    _con_::put_line(22, 6,14,          L"1.");
    _con_::put_line(22, 7,14,          L"2.");
    _con_::put_line(25, 6,11,             L"开始");
    _con_::put_line(25, 7,11,             L"设置");
    _con_::put_line(15, 9,10,   L"数字选择");
    _con_::put_line(29, 9,10,                 L"esc 退出");
    for (i32 key;;)
    {
        key = _getch();

        switch (key)
        {
        case 27: k = 0; return;
        case 49: k = 1; return; // '1'
        case 50: k = 2; return; // '2'
        }
    }
}


// 通关画面
inline void end_screen()
{
    _con_::set_size(0, 0, min_W, min_H); // 复原
    _con_::clear_screen();

    // 计算时间 //
    i32 m = MS / 60000;
    f64 s = (MS - m * 60000) / 1000.0;

    _con_::put_line( 2, 2,10, L"================================================");
    _con_::put_line( 5, 3,14,    L"* * *                                * * *");
    _con_::put_line(12, 3,12,           L"恭 喜 你 成 功 走 出 迷 宫 !");
    _con_::put_line( 2, 4,10, L"================================================");
    _con_::put_line(13, 5,14,            L"*    *    *    *    *    *");
    _con_::put_line(11, 6,14,          L"*     Y O U    W I N ! !     *");
    _con_::put_line(13, 7,14,            L"*    *    *    *    *    *");
    _con_::put_line(13, 8,14,            L"通关总耗时: ");
    char buf[64];
    if (m > 0) { std::snprintf(buf, sizeof(buf), "%d 分 %.3lf 秒", m, s); }
    else       { std::snprintf(buf, sizeof(buf), "%.3lf 秒",    s); }
    _con_::put_line(25, 8, 11, to_wide(buf));
    _con_::put_line( 1, 9, 7, L"按'esc'退出");

    // 闪烁 + 退出 //
    for (;;)
    {
        _con_::put_line(17, 6, Rand_color(), L"Y O U   W I N ! !");
        Sleep(100);
        if (_kbhit() && _getch() == 27) { return; }
    }
}

}   // namespace _ui_

}   // namespace _maze_
