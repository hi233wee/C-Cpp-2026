#pragma once

#include "../common/type.hpp"
#include "../common/console.hpp"
#include "../common/tools.hpp"

#include <cstdio>

#include <conio.h>


namespace _linked_list_
{

namespace _ui_
{

// 初始化
inline void init()
{
    _con_::init_cp();
    _con_::clear_screen();
    _con_::put_line(0, 0, 7, L"先提醒一句, 你别乱输");
    _con_::put_line(0, 1, 7, L"我直接选最近的连续数字");
    _con_::put_line(0, 2, 7, L"并且不管大小放任它溢出");
    _con_::gotoxy(0, 4);
    _con_::hide_cursor();
}


// 设置参数
inline bool set(i64 &n, i64 &L, i64 &R)
{
    const i32 y = _con_::cursor_row();
    _con_::put_line(0, y, 7, L"请输入链表的长度");
    _con_::put_line(0, y + 1, 7, L"  ");
    _con_::gotoxy(2, y + 1);
    _con_::show_cursor();
    n = readi64();
    _con_::hide_cursor();
    if (n <= 0)
    {
        _con_::put_line(0, y + 2, 7, L"长度小于等于零?");
        _con_::gotoxy(0, y + 3);
        _con_::then();
        return false;
    }

    _con_::put_line(0, y + 2, 7, L"请输入链表中元素的取值范围");
    _con_::put_line(0, y + 3, 7, L"   下界: ");
    _con_::gotoxy(9, y + 3);
    _con_::show_cursor();
    L = readi64();
    _con_::hide_cursor();
    _con_::put_line(0, y + 4, 7, L"   上界: ");
    _con_::gotoxy(9, y + 4);
    _con_::show_cursor();
    R = readi64();
    _con_::hide_cursor();

    if (L > R)
    {
        _con_::put_line(0, y + 5, 7, L"我真服了, 你输的啥?");
        _con_::gotoxy(0, y + 6);
        _con_::then();
        return false;
    }

    _con_::put_line(0, y + 5, 7, L"你真棒! 我将会输出随机生成的链表");
    _con_::gotoxy(0, y + 6);
    return true;
}


// 开不了了
inline void bad_alloc(i64 n)
{
    const i32 y = _con_::cursor_row();
    _con_::put_line(0, y, 7, L"  天哪, 系统开不了更大的链表了");
    char buf[96];
    std::snprintf(buf, sizeof(buf), "  只能开 %lld 个节点", n);
    _con_::put_line(0, y + 1, 7, to_wide(buf));
    _con_::then(0, y + 2, 7);
}


// 注释
inline void note(ui8 i)
{
    const i32 y = _con_::cursor_row();
    switch (i)
    {
    case 0:
        _con_::put_line(0, y, 7, L"  然后把链表反转");
        _con_::gotoxy(0, y + 1);
        break;
    case 1:
        _con_::put_line(0, y, 7, L"然后我会尝试找第一个5");
        _con_::put_line(0, y + 1, 7, L"  并返回它的位置");
        _con_::gotoxy(0, y + 2);
        break;
    }
}


// 是否退出
inline bool is_esc()
{
    const i32 y = _con_::cursor_row();

    _con_::put_line(0, y, 7, L"请按'ENTER'继续找下一个5, 或按'ESC'退出");

    for (i32 key;;)
    {
        key = _getch();

        if (key == 27)
        {
            _con_::erase_line(y);
            return false;
        }
        else if (key == 13) { break; }
    }

    _con_::erase_line(y);

    return true;
}

}   // namespace _ui_

}   // namespace _linked_list_
