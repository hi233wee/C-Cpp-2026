#pragma once

#include "../common/type.hpp"
#include "../common/console.hpp"
#include "../common/tools.hpp"

#include <conio.h>


namespace _is_prime_
{

namespace _ui_
{

// 初始化
inline void init()
{
    _con_::init_cp();
    _con_::get_size(_con_::C_col, _con_::C_row);
    _con_::clear_screen();
    _con_::hide_cursor();
}


// 输入数字
inline void input(i64 &n)
{
    // 输入 //
    const i32 y = _con_::cursor_row();
    _con_::put_line(0, y, 7, L"请输入一个数并让我判断它是不是质数");
    _con_::gotoxy(0, y + 1);
    _con_::show_cursor();
    n = readi64();
    _con_::hide_cursor();

    _con_::erase_line(y + 1);
    _con_::erase_line(y);
    _con_::gotoxy(0, y);
}


// 退出否
inline bool is_esc()
{
    const i32 y = _con_::cursor_row();
    // 请求 //
    _con_::put_line(0, y, 7, L"请按'ENTER'继续或'ESC'退出");

    for (i32 key;;)
    {
        key = _getch();
        if (key == 27) { _con_::erase_line(y); _con_::show_cursor(); return true; }
        if (key == 13) { break; }
    }

    _con_::erase_line(y);

    return false;
}

}   // namespace _ui_

}   // namespace _is_prime_
