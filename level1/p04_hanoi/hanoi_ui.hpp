#pragma once

#include "../common/type.hpp"
#include "../common/console.hpp"
#include "../common/tools.hpp"

#include <string>


namespace _hanoi_
{

namespace _ui_
{

// 初始化
inline void init()
{
    _con_::init_cp();
    _con_::clear_screen();
    _con_::hide_cursor();
}


// 数量
inline i64 set_num()
{
    const std::wstring prompt = L"请输入盘子的数量: ";
    _con_::put_line(0, 0, 7, prompt);
    _con_::gotoxy(_con_::disp_width(prompt), 0);
    _con_::show_cursor();
    i64 n = readi64();
    _con_::hide_cursor();
    if (n < 1) { return 0; }
    if (n > 27)
    {
        _con_::put_line(0, 2, 7, L"这么多你就等着吧");
        _con_::gotoxy(0, 3);
        _con_::then();
    }

    return n;
}

}   // namespace _ui_

}   // namespace _hanoi_
