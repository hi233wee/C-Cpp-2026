#pragma once

#include "core/GLOBAL.hpp"
#include "engine/ai_def.hpp"
#include "engine/ai_global.hpp"
#include "engine/point_score.hpp"

#include <algorithm>


namespace ai
{

// 线点值更新
inline void update_line(i16 x, i16 y, ui8 d)
{
    i16 dx = g_dirs[d][0], dy = g_dirs[d][1];
	i16 loe = -8, hie = 8;  // extend
	line_span(loe, hie, x, y, dx, dy);
	i16 loi = -4, hii = 4;  // inner
    line_span(loi, hii, x, y, dx, dy);

    static ui8 windows0[17], windows1[17];
    for (i16 k = 0; k < 17; ++k) { windows0[k] = windows1[k] = 2; }    // 界外当敌方

    for (i16 p = loe; p <= hie; ++p)
    {
        ui8 c = bit_at(x + dx * p, y + dy * p);
        windows0[p + 8] = (c == 2) ? 0 : (c == 0 ? 1 : 2);
        windows1[p + 8] = (c == 2) ? 0 : (c == 1 ? 1 : 2);
    }

    for (i16 p = loi; p <= hii; ++p)
    {
        switch (windows0[p + 8])
        {
        case 1: 
            point_levels[x + dx * p + (y + dy * p) * SIZE][d] = LV_NONE;
            break;
        case 0:
            empty_levels[0][x + dx * p + (y + dy * p) * SIZE][d] = LV_NONE;
            break;
        }

        switch (windows1[p + 8])
        {
        case 1:
            point_levels[x + dx * p + (y + dy * p) * SIZE][d] = LV_NONE;
            break;
        case 0:
            empty_levels[1][x + dx * p + (y + dy * p) * SIZE][d] = LV_NONE;
            break;
        }
    }

    for (i16 i = 0; i < 12; ++i)
    {
        Level level0 = enlevel(windows0 + i);
        Level level1 = enlevel(windows1 + i);

        for (i16 p = std::max(loi, cast_<i16>(i - 8)); p <= hii && p < i - 2; ++p)
        {
            ui16 place = x + dx * p + (y + dy * p) * SIZE;

            switch (windows0[p + 8])
            {
            case 1:
                point_levels[place][d] = std::max(point_levels[place][d], level0);
                break;
            case 0:
                empty_levels[0][place][d] = std::max(empty_levels[0][place][d], enlevel(windows0 + i, p + 8 - i));
                break;
            }

            switch (windows1[p + 8])
            {
            case 1:
                point_levels[place][d] = std::max(point_levels[place][d], level1);
                break;
            case 0:
                empty_levels[1][place][d] = std::max(empty_levels[1][place][d], enlevel(windows1 + i, p + 8 - i));
                break;
            }
        }   // 只更新受影响的

        if (i == 11) { break; }
    }

    for (i16 p = loi; p <= hii; ++p)
    {
        ui16 place = x + dx * p + (y + dy * p) * SIZE;

        switch (windows0[p + 8])
        {
        case 1:
            board_val[0] -= point_val[place];
            point_val[place] = combo_score(point_levels[place]);
            board_val[0] += point_val[place];
            break;
        case 0:
            empty_val[0][place] = combo_score(empty_levels[0][place]);
            break;
        }

        switch (windows1[p + 8])
        {
        case 1:
            board_val[1] -= point_val[place];
            point_val[place] = combo_score(point_levels[place]);
            board_val[1] += point_val[place];
            break;
        case 0:
            empty_val[1][place] = combo_score(empty_levels[1][place]);
            break;
        }
    }
}


// 更新点及其影响
inline void update_point(i16 x, i16 y)
{
    for (ui8 d = 0; d < 4; ++d) { update_line(x, y, d); }
    // 受影响的只有其中的对应方向
}


// 局面估值 (初始化用)
inline void eval_board()
{
    board_val[0] = board_val[1] = 0;

    for (i16 y = 0; y < SIZE; ++y)
        for (i16 x = 0; x < SIZE; ++x)
        {
            for (i16 d = 0; d < 4; ++d) // 撤销重置之后, 变成空点, 不会清
            {
                point_levels[x + y * SIZE][d] = LV_NONE;
                point_val[x + y * SIZE] = 0;
            }

            ui8 c = bit_at(x, y);
            if (c == 2)
            {
                eval_empty(x, y);
                continue;
            }

            board_val[c] += eval_point(x, y, c);
            // 因为我要判组合, 不用经典算法
        }
}

}   // namespace ai
