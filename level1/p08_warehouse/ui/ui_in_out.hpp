#pragma once

#include "../../common/type.hpp"
#include "../../common/console.hpp"
#include "../../common/tools.hpp"

#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>

#include <conio.h>
#include <windows.h>


namespace _warehouse_
{

namespace _ui_
{

// 进出库输入
inline void input_screen(std::string &name, i64 &n)
{
    for (;;)
    {
        _con_::clear_screen();
        _con_::put_line( 8, 8, 7, L"┌──────────────┬──────────────┐");
        _con_::put_line( 8, 9, 7, L"│  enter 确认  │ 输入空白返回 │");
        _con_::put_line( 8,10, 7, L"└──────────────┴──────────────┘");
        _con_::put_line( 8,11, 7, L"┌──────┐");
        _con_::put_line( 8,12, 7, L"│ ———— │");
        _con_::put_line( 8,13, 7, L"└──────┘");
        _con_::put_line(11, 9,10,    L"enter 确认");
        _con_::put_line(25, 9,10,                  L"输入空白返回"); // 你知道写输入中返回有多难吗

        // 输入数量 //
        _con_::put_line(10,12,11,   L"数量");

        _con_::show_cursor();
        _con_::gotoxy( 3,14); _con_::set_color( 0, 7); // 改输入时的位置颜色
        std::getline(std::cin, name); // 不想再开一个
        _con_::hide_cursor();

        if (name.empty()) { return; }
        i8 *end = nullptr;
        errno = 0;
        n = strtoll(name.c_str(), &end, 10);

        if (n <= 0 || *end != '\0' || errno == ERANGE)  // 非正数 / 输入神秘
        {
            _con_::put_line( 8,15,12, L"不是, 你输的啥? 重来!");
            _con_::then( 0, 16, 7);
            continue;
        }

        _con_::erase_line(14);

        // 输入名字 //
        _con_::put_line(10,12,11,   L"名字");
        _con_::put_line( 6,15,14, L"注: 别输太长, 后果自负; 区分大小写;");
        _con_::put_line(10,16,14,     L"我会把你的空改为'_'");

        _con_::show_cursor();
        _con_::gotoxy( 3,14); _con_::set_color( 0, 7); // 同上
        std::getline(std::cin, name);
        _con_::hide_cursor();

        if (name.empty()) { continue; }
        for (ui64 i = name.size(); i--;) // 改成'_'
            if (isspace(cast_<ui8>(name[i]))) { name[i] = '_'; } // 所有 cin 会停的都改

        return;
    }
}


// 确认进出库
inline bool confirm_screen(const std::string &name, const i64 &n, const i64 &had)
{
    _con_::clear_screen();
    _con_::put_line(11, 7, 7, L"╔═════════════════════════╗");
    _con_::put_line(11, 8, 7, L"║ 你的名字:               ║");
    _con_::put_line(11, 9, 7, L"║ 77                      ║"); // 太长就冲出去了
    _con_::put_line(11,10, 7, L"║ 你的数量:               ║");
    _con_::put_line(11,11, 7, L"║ 77                      ║");
    _con_::put_line(11,12, 7, L"║ 已有数量:               ║");
    _con_::put_line(11,13, 7, L"║ 77                      ║");
    _con_::put_line(11,14, 7, L"╟────────────┬────────────╢");
    _con_::put_line(11,15, 7, L"║ enter 确认 │  esc 返回  ║");
    _con_::put_line(11,16, 7, L"╚════════════╧════════════╝");
    _con_::put_line(13, 8,11,   L"你的名字: ");
    _con_::put_line(13,10,11,   L"你的数量: ");
    _con_::put_line(13,12,11,   L"已有数量: ");
    _con_::put_line(13,15,10,   L"enter 确认");
    _con_::put_line(27,15,10,                 L"esc 返回");

    char buf[64];
    _con_::put_line(13,  9, 14, to_wide(name));
    std::snprintf(buf, sizeof(buf), "%-23lld", n);
    _con_::put_line(13, 11,  3, to_wide(buf));
    std::snprintf(buf, sizeof(buf), "%-23lld", had);
    _con_::put_line(13, 13,  3, to_wide(buf));

    FlushConsoleInputBuffer(GetStdHandle(STD_INPUT_HANDLE)); // 清空输入缓冲'\n'

    for (i32 key;;)
    {
        key = _getch();
        if (key == 27) { return false; }
        if (key == 13) { break; }
    }

    return true;
}


// 入库
inline void in_screen(bool first)
{
    if (first)
    {
        _con_::clear_screen();
        _con_::put_line( 6, 8,10, L"=====================================");
        _con_::put_line( 6, 9,10, L"                入 库                ");
        _con_::put_line( 6,10,10, L"=====================================");
        _con_::then( 6, 11, 7);
    }
    else
    {
        _con_::clear_screen();
        _con_::put_line( 6, 8,10, L"=====================================");
        _con_::put_line( 6, 9,10, L"             入 库 成 功             ");
        _con_::put_line( 6,10,10, L"=====================================");
        _con_::then( 6, 11, 7);
    }
}


// 出库
inline void out_screen(bool first)
{
    if (first)
    {
        _con_::clear_screen();
        _con_::put_line( 6, 8,10, L"=====================================");
        _con_::put_line( 6, 9,10, L"                出 库                ");
        _con_::put_line( 6,10,10, L"=====================================");
        _con_::put_line( 6,11,12, L"若你出库的数量大于库存, 将自动全部出库");
        _con_::then( 6, 12, 7);
    }
    else
    {
        _con_::clear_screen();
        _con_::put_line( 6, 8,10, L"=====================================");
        _con_::put_line( 6, 9,10, L"             出 库 成 功             ");
        _con_::put_line( 6,10,10, L"=====================================");
        _con_::then( 6, 11, 7);
    }
}

}   // namespace _ui_

}   // namespace _warehouse_
