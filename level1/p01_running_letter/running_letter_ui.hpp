#pragma once

#include "../common/type.hpp"
#include "../common/console.hpp"
#include "../common/tools.hpp"

#include <iostream>
#include <string>

#include <conio.h>


namespace _running_letter_
{

namespace _ui_
{

inline std::wstring s;

// 初始化
inline void init()
{
    _con_::init_cp();
    _con_::set_console_font();
    _con_::clear_screen();
    _con_::hide_cursor();
}


// 设置窗口大小
inline void set_window(i32 &W, i32 &H)
{
    // 自由拖
    _con_::get_size(_con_::C_col, _con_::C_row);
    _con_::put_line(0, 0, 7, L"  现在你可以随便改控制台大小");
    _con_::then(0, 1, 7);

    // 确定
    _con_::lock_window();
    _con_::get_size(_con_::C_col, _con_::C_row);
    _con_::set_size(_con_::C_col, _con_::C_row);
    W = _con_::C_col - 1;
    H = _con_::C_row - 1;   // 最大坐标
    // H = 0;   // H = 0 即可左右动
}


// 设字符串
inline bool set_string(i32 &w, i32 max)
{
    _con_::clear_screen();
    _con_::put_line(0, 0, 7, L"  请输入要跑的字符串(不要太长)");

    // 先正常输入转换得字符数, 再存入 s, 同时防止空串下标越界
    std::string u;  // 按字节读入的 UTF-8
    _con_::gotoxy(0, 1);
    _con_::show_cursor();
    std::getline(std::cin, u);
    _con_::hide_cursor();
    s = to_wide(u);

    // 别输太长
    w = _con_::disp_width(s);
    if (max <= w)
    {
        _con_::put_line(0, 2, 7, L"你输的比你窗口还大, 还想不想活了?");
        _con_::then(0, 3, 7);
        _con_::unlock_window();
        _con_::show_cursor();
        return false;
    }
    if (w <= 0)
    {
        _con_::put_line(0, 2, 7, L"奇了怪了, 字符宽度怎么不大于 0?");
        _con_::then(0, 3, 7);
        _con_::unlock_window();
        _con_::show_cursor();
        return false;
    }

    return true;
}


// 开始前
inline void note()
{
    _con_::clear_screen();
    _con_::put_line(0, 0, 7, L"  当程序运行时, 你可以按'ESC'退出");
    _con_::then(0, 1, 7);
    _con_::clear_screen();
}


// 绕控制台跑的字符串
inline void put_string(i32 x, i32 y)
{
    // 前置空格 + 字符串 + 清除末尾与上下
    _con_::put_line(0, y - 1, 7, std::wstring(_con_::C_col, L' ')           );
    _con_::put_line(0, y    , 7, std::wstring(         x, L' ') + s + L"   ");
    _con_::put_line(0, y + 1, 7, std::wstring(_con_::C_col, L' ')           );
}


// 退出否
inline bool is_esc()
{
    if (_kbhit())
    {
        i32 key = _getch();
        if (key == 27) { _con_::show_cursor(); _con_::unlock_window(); return true; }
    }
    return false;
}

}   // namespace _ui_

}   // namespace _running_letter_
