#pragma once

#include "../common/type.hpp"
#include "push_boxes_common.hpp"
#include "ui/push_boxes_ui.hpp"
#include "ui/ui_screen.hpp"
#include "ui/ui_play.hpp"
#include "data/load.hpp"
#include "data/save.hpp"

#include <windows.h>


namespace _push_boxes_
{

// 修改地图
inline void map_change(i32 x, i32 y, i32 nx, i32 ny)
{
    switch (MAP[y][x])
    {
    case 36: // '$'
        MAP[y][x] = 32; // ' '
        switch (MAP[ny][nx])
        {
        case 46: MAP[ny][nx] = 42; ON++; break; // '.' '*'
        case 32: MAP[ny][nx] = 36; break; // ' ' '$'
        } break;

    case 64: // '@'
        MAP[y][x] = 32; // ' '
        switch (MAP[ny][nx])
        {
        case 46: MAP[ny][nx] = 43; break; // '.' '+'
        case 32: MAP[ny][nx] = 64; break; // ' ' '@'
        } break;

    case 42: // '*'
        MAP[y][x] = 46; ON--; // '.'
        switch (MAP[ny][nx])
        {
        case 46: MAP[ny][nx] = 42; ON++; break; // '.' '*'
        case 32: MAP[ny][nx] = 36; break; // ' ' '$'
        } break;

    case 43: // '+'
        MAP[y][x] = 46; // '.'
        switch (MAP[ny][nx])
        {
        case 46: MAP[ny][nx] = 43; break; // '.' '+'
        case 32: MAP[ny][nx] = 64; break; // ' ' '@'
        } break;
    }
}


// 进行游戏 // 返回是否重置
inline bool run_game()
{
    STEP = 0; // MS 不用清

    // 开始计时 //
    LARGE_INTEGER frequency, start, end;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&start);

    // 主循环 //
    i32 dx, dy, nx, ny, bx, by; // 方向 前面 前前面
    bool PUSHED;

    for (;;)
    {
        dx = dy = 0;
        if (!_ui_::get_dir(dx, dy)) { return false; }
        if (dx == 0 && dy == 0) { return true; }    // 重置

        // 前面 //
        nx = px + dx;
        ny = py + dy;
        if (ny < 0 || ny >= (i32)MAP.size() || nx < 0 || nx >= (i32)MAP[ny].size()) { continue; } // 防止越界
        if (MAP[ny][nx] == 35 || MAP[ny][nx] == 55) { continue; } // 撞墙 / 边界 // '#' '7'

        // 前面箱子 //
        PUSHED = false;

        if (MAP[ny][nx] == 36 || MAP[ny][nx] == 42) // 前面是箱子 // '$' '*'
        {
            bx = nx + dx;
            by = ny + dy;
            if (by < 0 || by >= (i32)MAP.size() || bx < 0 || bx >= (i32)MAP[by].size()) { continue; } // 防止越界
            if (MAP[by][bx] == 35 || MAP[by][bx] == 55) { continue; }  // 箱子撞墙 / 边界 // '#' '7'
            if (MAP[by][bx] == 36 || MAP[by][bx] == 42) { continue; }  // 箱子顶箱子 // '$' '*'
            PUSHED = true;
        }

        if (PUSHED)
        {
            map_change(nx, ny, bx, by); // 推!
            _ui_::draw_cell(bx, by);
        }

        // 玩家移动 //
        map_change(px, py, nx, ny); // 走!
        _ui_::draw_cell(nx, ny);
        _ui_::draw_cell(px, py);
        px = nx;
        py = ny;
        STEP++;

        // 判断箱子归位 //
        if (ON == TARGET)
        {
            QueryPerformanceCounter(&end); // 结束计时
            const f64 dt = end.QuadPart - start.QuadPart;
            MS = dt / frequency.QuadPart * 1000;
            return false;
        }
    }
}


// 推箱子
inline i32 run()
{
    _ui_::init();
    for (i32 i = 0; i < 256; ++i) { DISP[i] = i; }

    load_scores();
    load_skins();
    _ui_::set_skins();
    find_levels();

    for (i32 k = 0;;)
    {
        _ui_::main_screen(k);
        if (k == 0) { break; }
        if (k == 2) { _ui_::skin_screen(); continue; }

        while (_ui_::level_screen())
        {
            for (;;)    // 需要重读关卡
            {
                if (!load_level()) { break; }
                _ui_::start_play();

                if (run_game()) { continue; }
                if (ON == TARGET)
                {
                    if (_ui_::end_screen(save_score())) { continue; }
                }

                break;
            }
        }
    }

    _ui_::end();
    return 0;
}

}   // namespace _push_boxes_
