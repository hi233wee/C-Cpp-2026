#pragma once

#include "core/DEF.hpp"
#include "core/TYPE.hpp"

#include <algorithm>


// ---------------------------------------------------------------- 共享状态
// 主程序和 AI 都要读写棋盘，UI 也要读，所以留在全局，不进 main / ai / ui。
inline ui64 board[2][SIZE] = { 0 };              // 位棋盘, 0 黑 , 1 白

inline ui16 g_step_count = 0;                    // 总手数（UI 显示）
inline ui8  g_turn_side  = 0;                    // 轮到谁（UI 显示）
inline i16  g_last_x = -1;                       // 最后一手（UI 标记）
inline i16  g_last_y = -1;
inline ui16 g_think_ms = THINK_DEFAULT;          // 滑条写 / AI 读

// AI 算完、UI 显示，两边都用，所以也放共享层
inline ui8  g_last_depth = 0;
inline i64  g_last_score = 0;
inline ui32 g_last_ms = 0;


// 取点状态, 0 黑 , 1 白 , 2 空
inline ui8 bit_at(i16 x, i16 y)
{
    if ((board[0][y] >> x) & 1ull) { return 0; }
    if ((board[1][y] >> x) & 1ull) { return 1; }
    return 2;
}
// 放置棋子
inline void bit_put(i16 x, i16 y, ui8 me) { board[me][y] |= (1ull << x); }
// 删除棋子
inline void bit_del(i16 x, i16 y) { board[0][y] &= ~(1ull << x); board[1][y] &= ~(1ull << x); }


// AI 评估和主程序胜负判断都要用，留共享层
inline constexpr i16 g_dirs[4][2] = { { 1,0 },{ 0,1 },{ 1,1 },{ 1,-1 } };

constexpr void line_span(i16& lo, i16& hi, i16 x, i16 y, i16 dx, i16 dy)   // 这条线在棋盘内的 p 范围
{
    if (dx > 0) { lo = std::max<i16>(lo, -x);             hi = std::min<i16>(hi, SIZE - 1 - x); }
    else if (dx < 0) { lo = std::max<i16>(lo, x - (SIZE - 1)); hi = std::min<i16>(hi, x); }
    if (dy > 0) { lo = std::max<i16>(lo, -y);             hi = std::min<i16>(hi, SIZE - 1 - y); }
    else if (dy < 0) { lo = std::max<i16>(lo, y - (SIZE - 1)); hi = std::min<i16>(hi, y); }
}


// 落子之后判断（主程序 / 网页入口都用，扫描版不依赖 AI 缓存）
inline bool check_win(i16 x, i16 y, ui8 side)
{
    for (i16 d = 0; d < 4; ++d)
    {
        i16 n = 1;

        i16 lo = -4, hi = 4;
        i16 dx = g_dirs[d][0], dy = g_dirs[d][1];
        line_span(lo, hi, x, y, dx, dy);

        for (i16 p = 1; p <= hi; ++p)
        {
            if (bit_at(x + p * dx, y + p * dy) != side) { break; }
            ++n;
        }
        for (i16 p = -1; p >= lo; --p)
        {
            if (bit_at(x + p * dx, y + p * dy) != side) { break; }
            ++n;
        }

        if (n >= 5) { return true; }
    }

    return false;
}


// ---------------------------------------------------------------- 只有主程序用
namespace app
{
    inline ui8 step_x[SIZE * SIZE] = { 0 };
    inline ui8 step_y[SIZE * SIZE] = { 0 };
    inline ui8 step_count = 0;
    inline ui8 me = 0;              // 0 黑 , 1 白 , 2 空
    inline ui8 winner = 0;          // 0 没结束, 1 黑, 2 白, 3 平
}
