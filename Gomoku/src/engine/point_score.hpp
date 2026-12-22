#pragma once

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "engine/ai_def.hpp"
#include "engine/ai_global.hpp"

#include <algorithm>


namespace _ai_
{

// 6 格窗口判型 (编译期版)
constexpr Level enlevel_calc(const ui8* w)
{
    for (i16 i = 1; i <= 4; ++i) { if (w[i] == 2) { return LV_NONE; } } // 中间四格有敌
    i16 cnt = 0;
    for (i16 i = 0; i < 6; ++i) { if (w[i] == 1) { ++cnt; } }

    if (cnt < 2) { return LV_NONE; }
    if (cnt > 5) { return LV_5; }
    if (cnt == 5 && (w[0] == 1) ^ (w[5] == 1)) { return LV_5; }
    if (cnt == 5) { return LV_S4; }

    if (w[0] || w[5])
    {
        if (w[0] == w[5]) { return LV_NONE; }
        else if (cnt == 4) { return LV_S4; }
        else if (cnt == 3) { return LV_S3; }
    }
    else
    {
        if (cnt == 4) { return LV_O4; }
        else if (cnt == 3) { return (w[1] == 1) && (w[4] == 1) ? LV_JO3 : LV_CO3; }
        else if (cnt == 2)
        {
                 if (w[1] == 1 && w[4] == 1) { return LV_JJO2; }
            else if (w[1] == 1 && w[2] == 1) { return LV_CO2; }
            else if (w[3] == 1 && w[4] == 1) { return LV_CO2; }
            else { return LV_JO2; }
        }
    }
    return LV_NONE;
}

//  9 格窗口到线型的表
struct EnlevelTable
{
    Level v[1 << 16] = {};

    EnlevelTable()
    {
        for (ui32 idx = 0; idx < (1 << 16); ++idx)
        {
            ui8 w[9] = {};
            bool ok = true;

            for (i16 i = 0; i < 4 && ok; ++i)
            {
                w[i] = cast_<ui8>((idx >> (i << 1)) & 3);
                if (w[i] == 3) { ok = false;}
            }
            for (i16 i = 4; i < 8 && ok; ++i)
            {
                w[i + 1] = cast_<ui8>((idx >> (i << 1)) & 3);
                if (w[i + 1] == 3) { ok = false;}
            }
            if (!ok) { continue; }
            w[4] = 1;

            Level best = LV_NONE;
            for (i16 i = 0; i < 4; ++i)
            {
                best = std::max(best, enlevel_calc(w + i));
            }

            v[idx] = best;
        }
    }
};
inline EnlevelTable g_enlevel;  // 天哪, 编译步数太多, 只能运行时初始化了 (虽然不掉速)

// 移位算下标 (刚好 16 位)
constexpr ui16 enlevel_index(const ui8* w)
{
    return w[0] | (w[1] << 2) | (w[2] << 4) | (w[3] << 6) |
        (w[5] << 8) | (w[6] << 10) | (w[7] << 12) | (w[8] << 14);
}

//  9 格窗口判型, 返回中心点的 (中心为 1)
inline Level enlevel(const ui8* window)
{
    return g_enlevel.v[enlevel_index(window)];
}


// 四个方向最大等级
inline constexpr Level max_level(const Level(&L)[4])
{
    return std::max(std::max(L[0], L[1]), std::max(L[2], L[3]));
}


// 四个方向组合分 (编译期版)
inline constexpr i64 combo_score_calc(const Level (&L)[4])
{
    i16 n4s = 0, n4o = 0, n3o = 0, n3c = 0, n3s = 0, n2o = 0, n2c = 0, n2j = 0;

    for (i16 d = 0; d < 4; ++d)
    {
        switch (L[d])
        {
        case LV_5:    return S_5;   // 注意看
        case LV_O4:   ++n4s; ++n4o; break;
        case LV_S4:   ++n4s; break;
        case LV_CO3:  ++n3o; ++n3c; break;
        case LV_JO3:  ++n3o; break;
        case LV_S3:   ++n3s; break;
        case LV_CO2:  ++n2o; ++n2c; break;
        case LV_JO2:  ++n2o; ++n2j; break;
        case LV_JJO2: ++n2o; break;
        default:     break;
        }
    }

    if (n4o >= 1)             { return S_O4  ; }    // 活四
    if (n4s >= 2)             { return S_S4S4; }    // 双眠四
    if (n4s >= 1 && n3o >= 1) { return S_S4O3; }    // 眠四活三
    if (n3o >= 2)             { return S_O3O3; }    // 双活三
    if (n4s >= 1 && n3s >= 1) { return S_S4S3; }    // 眠四眠三
    if (n4s >= 1 && n2o >= 1) { return S_S4O2; }    // 眠四活二
    if (n4s >= 1)             { return S_S4  ; }    // 冲 (眠)四
    if (n3o >= 1 && n3s >= 1) { return S_O3S3; }    // 活三眠三
    if (n3o >= 1 && n2o >= 1) { return S_O3O2; }    // 活三活二
    if (n3c >= 1)             { return S_CO3 ; }    // 连活三
    if (n3o >= 1)             { return S_JO3 ; }    // 跳活三
    if (n3s >= 2)             { return S_S3S3; }    // 双眠三
    if (n3s >= 1 && n2o >= 1) { return S_S3O2; }    // 眠三活二
    if (n3s >= 1)             { return S_S3  ; }    // 眠三
    if (n2o >= 2)             { return S_O2O2; }    // 双活二
    if (n2c >= 1)             { return S_CO2 ; }    // 连活二
    if (n2j >= 1)             { return S_JO2 ; }    // 跳一格的活二
    if (n2o >= 1)             { return S_JJO2; }    // 跳两格的活二

    return 0;
}

// 四个方向等级到组合分的表
struct ComboTable
{
    i64 v[10000] = {};

    constexpr ComboTable()
    {
        for (i16 a = 0; a < 10; ++a)
        for (i16 b = 0; b < 10; ++b)
        for (i16 c = 0; c < 10; ++c)
        for (i16 d = 0; d < 10; ++d)
        {
            Level L[4] = { cast_<Level>(a), cast_<Level>(b),
                           cast_<Level>(c), cast_<Level>(d) };
            v[a + b * 10 + c * 100 + d * 1000] = combo_score_calc(L);
        }
    }
};
inline constexpr ComboTable g_combo;

// 四个方向组合分
inline constexpr i64 combo_score(const Level (&L)[4])
{
    return g_combo.v[L[0] + L[1] * 10 + L[2] * 100 + L[3] * 1000];
}




// 判断这条线属于什么型
inline Level line_level(i16 x, i16 y, i16 dx, i16 dy, ui8 me)
{
    i16 lo = -4, hi = 4;
    line_span(lo, hi, x, y, dx, dy);

    static ui8 windows[9];
    for (i16 k = 0; k < 9; ++k) { windows[k] = 2; }

    for (i16 p = lo; p <= hi; ++p)
    {
        ui8 c = bit_at(x + dx * p, y + dy * p);
        windows[p + 4] = (c == 2) ? 0 : (c == me ? 1 : 2);
    }

    return enlevel(windows);
}


// 有子点打分 (初始化用)
inline i64 eval_point(i16 x, i16 y, ui8 me)
{
    if (bit_at(x, y) != me) { return 0; }

    for (i16 d = 0; d < 4; ++d)
    {
        point_levels[x + y * SIZE][d] = line_level(x, y, g_dirs[d][0], g_dirs[d][1], me);
    }

    return point_val[x + y * SIZE] = combo_score(point_levels[x + y * SIZE]);
}


// 空点打分 (初始化用)
inline void eval_empty(i16 x, i16 y)
{
    if (bit_at(x, y) != 2) { return; }

    bit_put(x, y, 0);
    for (i16 d = 0; d < 4; ++d)
    {
        empty_levels[0][x + y * SIZE][d] = line_level(x, y, g_dirs[d][0], g_dirs[d][1], 0);
    }
    bit_del(x, y);
    bit_put(x, y, 1);
    for (i16 d = 0; d < 4; ++d)
    {
        empty_levels[1][x + y * SIZE][d] = line_level(x, y, g_dirs[d][0], g_dirs[d][1], 1);
    }
    bit_del(x, y);

    empty_val[0][x + y * SIZE] = combo_score(empty_levels[0][x + y * SIZE]);
    empty_val[1][x + y * SIZE] = combo_score(empty_levels[1][x + y * SIZE]);
}

}   // namespace _ai_
