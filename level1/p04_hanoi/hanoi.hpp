#pragma once

#include "../common/type.hpp"
#include "../common/console.hpp"
#include "hanoi_ui.hpp"

#include <cstdio>


namespace _hanoi_
{

inline i32 N;           // 盘子数
inline i32 t = -1;      // 辅助下标
inline i8 s[7777777];   // 输出缓冲


// 加入缓冲
inline void add(ci8 from, ci8 to)
{
    s[++t] = from;
    s[++t] = ' ';
    s[++t] = '-';
    s[++t] = '>';
    s[++t] = to;
    s[++t] = '\n';

    if (t > 7777700)
    {
        std::fwrite(s, 1, t + 1, stdout);
        t = -1;
    }
}

// 汉诺塔 //

// 把 n 个盘子从塔 a 挪到塔 b
inline void move(i32 n, i8 from, i8 to, i8 aux)
{
    // 把 n 个从 from 移到 to, aux 作辅助 //
    if (n == 0) { return; }
    if (n == 1) { add(from, to); return; }
    move(n - 1, from, aux, to); // 把上面 n-1 个挪走
    add(from, to);              // 最下面的挪过去
    move(n - 1, aux, to, from); // n-1 个挪过去
}


// O(2^n)这一块
inline i32 run()
{
    _ui_::init();

    N = _ui_::set_num();

    move(N, 'A', 'C', 'B');
    std::fwrite(s, 1, t + 1, stdout);

    _con_::then();
    _con_::show_cursor();
    return 0;
}

}   // namespace _hanoi_
