#pragma once

#include "../common/type.hpp"
#include "../common/console.hpp"
#include "../common/tools.hpp"

#include <cstdio>


namespace _all_primes_
{

namespace _ui_
{

// 中文
inline void init_cp()
{
    _con_::init_cp();
}


// 暖机
inline void warmer()
{
    _con_::clear_screen();
    static constexpr ci8 warm1[] = "这一句是没有什么意义的只是为了预热stdout防止fwrite时首次调用导致N较小的时候输出多至少0.1ms然后导致最终时间不好看\n";
    static constexpr ci8 warm2[] = "顺带一提你的电脑被神秘程序占用内存和CPU时直接跑会慢建议丢给AI做预热加多次去极值取平均值\n";
    std::fwrite(warm1, 1, sizeof(warm1) - 1, stdout);
    std::fwrite(warm2, 1, sizeof(warm2) - 1, stdout);
}


// 时间
inline void report(f64 time)
{
    const i32 y = _con_::cursor_row();
    char buf[64];
    std::snprintf(buf, sizeof(buf), "花费时间:%.4lfms", time);
    _con_::put_line(_con_::Buf_info.dwCursorPosition.X, y, 7, to_wide(buf));
    _con_::then(0, y + 1, 7);
}

}   // namespace _ui_

}   // namespace _all_primes_
