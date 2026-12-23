#pragma once

#include "../common/type.hpp"
#include "linked_list_ui.hpp"

#include "../common/console.hpp"

#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>


namespace _linked_list_
{

#define Rand() RAND(RNG)

struct linked_list
{
    i64 V;          // 值
    linked_list *N; // 下一项
};

inline i64 n;                   // 节点个数
inline i64 L, R;                // 值域
inline i8 s[7777777], tmp[77];  // 输出缓冲
inline i64 x;
inline ui32 t, tt;              // 辅助变量

// 链表 //

// 添加 (头插)
inline bool add(linked_list *&h, i64 v)
{
    linked_list *p = (linked_list*)std::malloc(sizeof(linked_list));
    if (!p) { return false; }
    p->N = h;
    p->V = v;
    h = p;
    return true;
}


// 反转
inline void reverse(linked_list *&h)
{
    linked_list *i = nullptr;   // 下一个
    linked_list *p = nullptr;   // 上一个
                           // h // 这一个
    i = h->N;

    while (i)
    {
        h->N = p;
        p = h;
        h = i;
        i = i->N;
    }

    h->N = p;
}


// 释放空间
inline void Free(linked_list *&h)
{
    if (h == nullptr) { return; }

    linked_list *p;

    while (h->N)
    {
        p = h->N;
        std::free(h);
        h = p;
    }

    std::free(h);
    h = nullptr;
}


// 输出整个链表
inline void putn(const linked_list *i)
{
    t = tt = 0;

    while (i)
    {
        x = i->V;
        ui64 u = (x < 0) ? (0ULL - cast_<ui64>(x)) : cast_<ui64>(x);

        if (x < 0) { s[t++] = '-'; }
        if (u == 0) { tmp[tt++] = '0'; }

        while (u)
        {
            tmp[tt++] = cast_<i8>(u % 10 + 48);
            u /= 10;
        }

        while (tt) { s[t++] = tmp[--tt]; }
        s[t++] = '\n';

        if (t > 7777700)
        {
            std::fwrite(s, 1, t, stdout);   // 分块
            t = 0;
        }

        i = i->N;
    }

    std::fwrite(s, 1, t, stdout);
}


// 找第一个值为 5 的节点
inline ui64 find_5(linked_list *&i, ui64 &id)
{
    while (i)
    {
        if (i->V == 5)
        {
            ui64 pos = id;
            i = i->N;
            id++;
            return pos;
        }

        i = i->N;
        id++;
    }

    return 0;
}


inline i32 run()
{
    _ui_::init();

    if(!_ui_::set(n, L, R)) { _con_::show_cursor(); return 0; }

    // 随机数
    std::random_device RD;
    std::mt19937 RNG(RD());
    std::uniform_int_distribution<i64> RAND(L, R);

    // 我的链表头存值
    linked_list *head = nullptr;

    // 创建, 输出, 翻转
    for (ui64 i = n + 1; --i;)
    {
        if(add(head, Rand())) { continue; }
        _ui_::bad_alloc(n - i + 1);
        break;
    }
    putn(head);

    // 翻转
    _ui_::note(0);

    reverse(head);
    putn(head);

    // 找 5
    _ui_::note(1);

    linked_list *it = head; // 记录找到哪了
    ui64 id = 1;

    do
    {
        ui64 pos = find_5(it, id);
        const i32 y = _con_::cursor_row();
        if (pos) { _con_::put_line(0, y, 7, std::to_wstring(pos)); }
        else     { _con_::put_line(0, y, 7, L"-1"); }
        _con_::gotoxy(0, y + 1);
    }
    while (_ui_::is_esc());

    Free(head); // 释放
    _con_::show_cursor();
    return 0;
}

#undef Rand

}   // namespace _linked_list_
