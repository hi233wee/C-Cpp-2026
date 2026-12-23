#pragma once

#include "../../common/type.hpp"
#include "../../common/console.hpp"
#include "../../common/tools.hpp"
#include "../warehouse_common.hpp"
#include "ui_data.hpp"
#include "../data/save.hpp"

#include <cstdio>
#include <iostream>
#include <string>

#include <conio.h>


namespace _warehouse_
{

namespace _ui_
{

// 搜索 (不区分大小写)
inline void search_screen(std::string &name)
{
    _con_::clear_screen();
    _con_::put_line( 8, 8, 7, L"┌──────────────┬──────────────┐");
    _con_::put_line( 8, 9, 7, L"│  enter 确认  │ 输入空白返回 │");
    _con_::put_line( 8,10, 7, L"└──────────────┴──────────────┘");
    _con_::put_line(15,11, 7,        L"┌────────────────┐");
    _con_::put_line(15,12, 7,        L"│ 你的名字是啥呢 │");
    _con_::put_line(15,13, 7,        L"└────────────────┘");
    _con_::put_line(11, 9,10,    L"enter 确认");
    _con_::put_line(25, 9,10,                  L"输入空白返回"); // 懒得写清除搜索了
    _con_::put_line(17,12,11,          L"你的名字是啥呢");

    // 输入 //
    _con_::show_cursor();
    _con_::gotoxy( 3,14); _con_::set_color( 0, 7); // 改输入时的位置颜色
    std::getline(std::cin, name);
    _con_::hide_cursor();
}


// 查看 // 输入显示的搜索名 // 返回是否进入搜索
inline bool check_screen(std::string &name)
{
    size_t page = 1, id, i; // 页码, 本页最大下标+1, 循环下标

    _con_::clear_screen();
    _con_::put_line( 7, 1, 7, L"╔══════════════════════════════════╗");
    _con_::put_line( 7, 2, 7, L"║           ┌──────────┐           ║");
    _con_::put_line( 7, 3, 7, L"║           │ 你的仓库 │           ║");
    _con_::put_line( 7, 4, 7, L"║           └──────────┘           ║");
    _con_::put_line( 7, 5, 7, L"║  7                               ║");
    _con_::put_line( 7, 6, 7, L"║  数量 7                          ║");
    _con_::put_line( 7, 7, 7, L"║  77                              ║");
    _con_::put_line( 7, 8, 7, L"║  数量 77                         ║");
    _con_::put_line( 7, 9, 7, L"║  777                             ║");
    _con_::put_line( 7,10, 7, L"║  数量 777                        ║");
    _con_::put_line( 7,11, 7, L"║  7777                            ║");
    _con_::put_line( 7,12, 7, L"║  数量 7777                       ║");
    _con_::put_line( 7,13, 7, L"║  77777                           ║");
    _con_::put_line( 7,14, 7, L"║  数量 77777                      ║");
    _con_::put_line( 7,15, 7, L"║  777777                          ║");
    _con_::put_line( 7,16, 7, L"║  数量 777777                     ║");
    _con_::put_line( 7,17, 7, L"║  7777777                         ║");
    _con_::put_line( 7,18, 7, L"║  数量 7777777                    ║");
    _con_::put_line( 7,19, 7, L"║                                  ║"); // 这一行可别加
    _con_::put_line( 7,20, 7, L"║ ←↑上一页   第 7777 页   下一页↓→ ║");
    _con_::put_line( 7,21, 7, L"╟──────────┬────────────┬──────────╢");
    _con_::put_line( 7,22, 7, L"║ 方向换页 │ s 进入搜索 │ esc 返回 ║");
    _con_::put_line( 7,23, 7, L"╚══════════╧════════════╧══════════╝");
    _con_::put_line(19, 2,10,            L"┌──────────┐");
    _con_::put_line(19, 3,10,            L"│ 你的仓库 │");
    _con_::put_line(19, 4,10,            L"└──────────┘");
    _con_::put_line( 9,22,10,  L"方向换页");
    _con_::put_line(20,22,10,             L"s 进入搜索");
    _con_::put_line(33,22,10,                          L"esc 返回");

    for (;;)
    {
        // 打印搜索 //
        if (!name.empty())
        {
            _con_::put_line( 9, 19, 8, to_wide("搜索 " + name));
        }

        // 页码 //
        if (page == 0) { page = (tmp.size() + 6) / 7; } // 越下界
        if (tmp.size() < page * 7 - 6) { page = 1; }    // 越上界
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%4zu", page);
        _con_::put_line(23, 20, 7, to_wide(buf));

        // 打印物品 //
        id = page * 7 > tmp.size() ? tmp.size() : page * 7; // 上界 + 1

        for (i = page * 7 - 7; i < id; ++i)
        {
            const i32 y = cast_<i32>(i % 7 * 2 + 5);
            _con_::erase_line(y); // 万一你输了很长的呢

            _con_::put_line( 7, y, 7, L"║                                  ║");
            _con_::put_line(10, y, 14, to_wide(tmp[i].name));

            _con_::put_line(10, y + 1, 8,    L"数量");
            std::snprintf(buf, sizeof(buf), "%-27lld", tmp[i].n);
            _con_::put_line(15, y + 1, 11, to_wide(buf));
        }

        for (i = id; i < page * 7; ++i) // 没满
        {
            const i32 y = cast_<i32>(i % 7 * 2 + 5);
            _con_::erase_line(y); // 万一你输了很长的呢

            _con_::put_line( 7, y, 7, L"║                                  ║");
            _con_::put_line( 7, y + 1, 7, L"║                                  ║"); // 把"数量"去掉
        }

        // 按键 //
        for (i32 key;;)
        {
            key = _getch();

            switch (key)
            {
            case 0: case 224: // 方向键
                key = _getch();
                switch (key)
                {
                case 72: case 75: page--; break;
                case 77: case 80: page++; break;
                }
                break;
            case 115: case 83: return true; // 's' 'S'
            case 27: return false;
            default: continue;
            }

            break;
        }
    }
}


// 重置
inline void reset_screen()
{
    _con_::clear_screen();
    _con_::put_line( 2, 1, 7, L"你按了4, 对吧? ");
    _con_::put_line( 8, 1,12,       L"4");
    _con_::put_line( 2, 2, 7, L"接下来会进行一个很危险的操作, ");
    _con_::put_line( 2, 3, 7, L"那就是会把你的仓库重置, ");
    _con_::put_line(22, 3,12,                   L"重置");
    _con_::put_line( 2, 4, 7, L"并且无法挽回. ");
    _con_::put_line( 8, 4,12,     L"无法挽回");
    _con_::put_line( 2, 5, 7, L"你考虑清楚. ");
    _con_::put_line( 2, 7,14, L"按 esc 返回, 按 enter 确认进行. ");
    _con_::put_line( 5, 7,12,    L"esc");
    _con_::put_line(18, 7,12,                 L"enter");

    for (i32 key;;)
    {
        key = _getch();
        if (key == 13) { break; } // enter
        if (key == 27) { return; } // esc
    }

    _con_::erase_line(7);

    reset_result(reset());

    _con_::then( 0, 8, 7);
}


// 主界面 // k 为按键 (0 退出)
inline void main_screen(i32 &k)
{
    _con_::clear_screen();
    _con_::put_line(11, 7, 7, L"╔════════════════════════╗");
    _con_::put_line(11, 8, 7, L"║     ┌────────────┐     ║");
    _con_::put_line(11, 9, 7, L"║     │ 进销存菜单 │     ║");
    _con_::put_line(11,10, 7, L"║     └────────────┘     ║");
    _con_::put_line(11,11, 7, L"║        1. 查看         ║");
    _con_::put_line(11,12, 7, L"║        2. 入库         ║");
    _con_::put_line(11,13, 7, L"║        3. 出库         ║");
    _con_::put_line(11,14, 7, L"║        4. 重置         ║");
    _con_::put_line(11,15, 7, L"╟──────────┬──┬──────────╢");
    _con_::put_line(11,16, 7, L"║ 123 选择 │77│ esc 退出 ║");
    _con_::put_line(11,17, 7, L"╚══════════╧══╧══════════╝");
    _con_::put_line(17, 8,10,       L"┌────────────┐");
    _con_::put_line(17, 9,10,       L"│ 进销存菜单 │");
    _con_::put_line(17,10,10,       L"└────────────┘");
    _con_::put_line(20,11,14,          L"1. ");
    _con_::put_line(20,12,14,          L"2. ");
    _con_::put_line(20,13,14,          L"3. ");
    _con_::put_line(23,11,11,             L"查看");
    _con_::put_line(23,12,11,             L"入库");
    _con_::put_line(23,13,11,             L"出库");
    _con_::put_line(20,14, 0,          L"4. 重置"); // 看不见我!
    _con_::put_line(13,16,10,   L"123 选择");
    _con_::put_line(27,16,10,                 L"esc 退出");

    for (i32 key;;)
    {
        key = _getch();

        switch (key)
        {
        case 49: k = 1; return; // '1'
        case 50: k = 2; return; // '2'
        case 51: k = 3; return; // '3'
        case 52: k = 4; return; // '4'
        case 27: k = 0; return;
        }
    }
}

}   // namespace _ui_

}   // namespace _warehouse_
