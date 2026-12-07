#pragma once

#include "core/DEF.hpp"

#include <algorithm>


// 位棋盘, 0 黑 , 1 白
inline ui64 board[2][SIZE] = { 0 };

// 当前思考预算 (ms), 由界面滑条实时修改
inline ui16 g_think_ms = AI_TIME;

// 上一步搜索的统计：完成深度、根分值、累计思考时间
inline ui8  g_last_depth = 0;
inline i64  g_last_score = 0;
inline ui32 g_total_ms   = 0;
inline ui32 g_last_ms    = 0;   // 上一步实际用时
inline ui16 g_step_count = 0;
inline ui8  g_turn_side  = 0;   // 当前该谁走：0 黑, 1 白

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


// 四个方向
inline constexpr i16 g_dirs[4][2] = { { 1,0 },{ 0,1 },{ 1,1 },{ 1,-1 } };

// 计算边界
constexpr void line_span(i16& lo, i16& hi, i16 x, i16 y, i16 dx, i16 dy)   // 这条线在棋盘内的 p 范围
{
    if (dx > 0)      { lo = std::max<i16>(lo, -x);             hi = std::min<i16>(hi, SIZE - 1 - x); }
    else if (dx < 0) { lo = std::max<i16>(lo, x - (SIZE - 1)); hi = std::min<i16>(hi, x); }
    if (dy > 0)      { lo = std::max<i16>(lo, -y);             hi = std::min<i16>(hi, SIZE - 1 - y); }
    else if (dy < 0) { lo = std::max<i16>(lo, y - (SIZE - 1)); hi = std::min<i16>(hi, y); }
}

// 有子点
inline Level point_levels[SIZE * SIZE][4];  // 每点每方向的型
inline i64   point_val[SIZE * SIZE];        // 每点的组合分
inline i64   board_val[3] = { 0 };          // 双方局面分

// 空点试下
inline Level empty_levels[2][SIZE * SIZE][4];
inline i64   empty_val[2][SIZE * SIZE];


// 落子之前判断 (用 empty_val)
inline bool AI_check_win(i16 x, i16 y, ui8 me)
{
    return empty_val[me][static_cast<ui16>(y * SIZE + x)] >= S_5;
}


// 落子之后判断 (无依赖)
inline bool check_win(i16 x, i16 y, ui8 me)
{
    for (i16 d = 0; d < 4; ++d)
    {
        i16 n = 1;

		i16 lo = -4, hi = 4;
        i16 dx = g_dirs[d][0], dy = g_dirs[d][1];
		line_span(lo, hi, x, y, dx, dy);

        for (i16 p = 1; p <= hi; ++p)
        {
            if (bit_at(x + p * dx, y + p * dy) != me) { break; }
            ++n;
        }
        for (i16 p = -1; p >= lo; --p)
        {
            if (bit_at(x + p * dx, y + p * dy) != me) { break; }
            ++n;
        }

        if (n >= 5) { return true; }
    }

    return false;
}
