#pragma once

#include "../../common/type.hpp"
#include "../../common/console.hpp"
#include "../../common/tools.hpp"
#include "../push_boxes_common.hpp"
#include "push_boxes_ui.hpp"

#include <cstdio>
#include <map>
#include <string>
#include <utility>

#include <conio.h>
#include <windows.h>


namespace _push_boxes_
{

namespace _ui_
{

// 1-15 随机颜色, 避开黑色
inline i32 Rand_color()
{
    return Rand<i32>(1, 15);
}


// 设置皮肤
inline void set_skins()
{
    for (ui64 i = 0; i < SKINS.size(); ++i)
    {
        DISP[cast_<ui8>(SKINS[i][0][0])] = SKINS[i][skin[i]]; // 非 ASCII 首位大于 127
    }
}


// 选关界面 // 返回是否进入
inline bool level_screen()
{
    // 没有关卡 //
    if (LEVELS.empty())
    {
        _con_::clear_screen();
        _con_::put_line( 3, 2,12,   L"我关卡文件呢?");
        _con_::put_line( 3, 3, 7,   L"levels/ 里怎么啥也没有?");
        _con_::then(0, 4, 7);
        return false;
    }

    size_t page = 1, id, i; // 页码, 本页最大下标 + 1 , 循环下标

    _con_::clear_screen();
    _con_::put_line( 2, 1, 7, L"╔════════════════════════════════════════════════╗");
    _con_::put_line( 2, 2, 7, L"║                   ┌────────┐                   ║");
    _con_::put_line( 2, 3, 7, L"║                   │ 选关卡 │                   ║");
    _con_::put_line( 2, 4, 7, L"║                   └────────┘                   ║");
    _con_::put_line( 2, 5, 7, L"║ 1. level_1   ————: 7777 ——  ———— 77777.777 ——  ║");
    _con_::put_line( 2, 6, 7, L"║ 2. level_2   ————: 7777 ——  ———— 77777.777 ——  ║");
    _con_::put_line( 2, 7, 7, L"║ 3. level_3   ————: 7777 ——  ———— 77777.777 ——  ║");
    _con_::put_line( 2, 8, 7, L"║ 4. level_4   ————: 7777 ——  ———— 77777.777 ——  ║");
    _con_::put_line( 2, 9, 7, L"║ 5. level_5   ————: 7777 ——  ———— 77777.777 ——  ║");
    _con_::put_line( 2,10, 7, L"║ 6. level_6   ————: 7777 ——  ———— 77777.777 ——  ║");
    _con_::put_line( 2,11, 7, L"║ 7. level_7                     ——————————————  ║");
    _con_::put_line( 2,12, 7, L"║   ←↑上一页        第 7777 页        下一页↓→   ║");
    _con_::put_line( 2,13, 7, L"╟──────────┬───────┬──────────┬───────┬──────────╢");
    _con_::put_line( 2,14, 7, L"║ 数字选关 │ 7 7 7 │ 方向换页 │ 7 7 7 │ esc 退出 ║");
    _con_::put_line( 2,15, 7, L"╚══════════╧═══════╧══════════╧═══════╧══════════╝");
    _con_::put_line(24, 3,10,                       L"选关卡");
    _con_::put_line( 4,14,10,   L"数字选关");
    _con_::put_line(23,14,10,                      L"方向换页");
    _con_::put_line(42,14,10,                                         L"esc 退出");

    for (;;)
    {
        // 页码 //
        if (page == 0) { page = (LEVELS.size() + 6) / 7; }  // 越下界
        if (LEVELS.size() < page * 7 - 6) { page = 1; }     // 越上界

        char buf[192];
        std::snprintf(buf, sizeof(buf), "%4zu", page);
        _con_::put_line(25, 12, 7, to_wide(buf));

        // 本页关卡 //
        id = page * 7 > LEVELS.size() ? LEVELS.size() : page * 7; // 上界 + 1

        for (i = page * 7 - 7; i < id; i++)
        {
            const i32 y = cast_<i32>(i % 7 + 5);

            // 编号与名字 //
            std::snprintf(buf, sizeof(buf), "%d. ", cast_<i32>(i % 7 + 1));
            _con_::put_line( 4, y, 14, to_wide(buf));

            std::wstring lv = to_wide(LEVELS[i]);
            if (lv.size() < 9) { lv.append(9 - lv.size(), L' '); }
            _con_::put_line( 7, y, 7, lv);

            // 历史最佳 //
            std::map<std::string, std::pair<i32, i32>>::iterator it = BESTS.find(LEVELS[i]);

            if (it != BESTS.end())
            {
                _con_::put_line(16, y, 3, L"  最佳: ");
                std::snprintf(buf, sizeof(buf), "%4d", it->second.first);
                _con_::put_line(24, y, 11, to_wide(buf));

                _con_::put_line(28, y, 3, L" 步  用时           秒");
                std::snprintf(buf, sizeof(buf), "%9.3lf", it->second.second / 1000.0);
                _con_::put_line(38, y, 11, to_wide(buf));
            }
            else
            {
                _con_::put_line(16, y, 8, L"                   还没有人征服过");
            }
        }

        for (i = id; i < page * 7; ++i) // 没满
        {
            _con_::put_line( 2, i % 7 + 5, 7, L"║                                                ║");
        }

        // 按键 //
        for (i32 key;;)
        {
            key = _getch();

            switch (key)
            {
            case 0: case 224: // 方向键
                key = _getch();
                switch (key)
                {
                case 72: case 75: page--; break;
                case 77: case 80: page++; break;
                }
                break;
            case 27: return false;
            default:
                if (49 <= key &&key <= 55) // '1'-'7'
                    if (page * 7 + key - 56 < id)   // 我已化简
                    {
                        CHOSEN = LEVELS[page * 7 + key - 56];
                        return true;
                    }
                continue;
            }

            break;
        }
    }
}


// 选皮肤界面
inline void skin_screen()
{
    // 没皮肤 //
    if (SKINS.empty())
    {
        _con_::put_line( 3, 0,12,   L"没皮肤?");
        _con_::put_line( 3, 1,14,   L"不管怎样, 我这没有, 你只能用原始的");
        _con_::then(0, 2, 7);
        return;
    }

    _con_::set_size(0, 10 + SKINS.size(), min_W, min_H);
    _con_::clear_screen();
    _con_::put_line(18, 1               , 7, L"╔════════════════╗");
    _con_::put_line(18, 2               , 7, L"║   ┌────────┐   ║");
    _con_::put_line(18, 3               , 7, L"║   │ 选皮肤 │   ║");
    _con_::put_line(18, 4               , 7, L"║   └────────┘   ║");

    for (ui64 i = 0; i < SKINS.size(); ++i)
    {
        _con_::put_line(18, 5 + i       , 7, L"║  [ 7 ]  - 7 -  ║");
    }

    _con_::put_line(18, 5 + SKINS.size(), 7, L"╟────────────────╢");
    _con_::put_line(18, 6 + SKINS.size(), 7, L"║    方向选择    ║");
    _con_::put_line(18, 7 + SKINS.size(), 7, L"║ esc 确认并退出 ║");
    _con_::put_line(18, 8 + SKINS.size(), 7, L"╚════════════════╝");
    _con_::put_line(24, 3               ,10,       L"选皮肤");
    _con_::put_line(23, 6 + SKINS.size(),10,      L"方向选择");
    _con_::put_line(20, 7 + SKINS.size(),10,   L"esc 确认并退出");

    for (ui64 i = 0; i < SKINS.size(); ++i)
    {
        _con_::put_line(21, cast_<i32>(5 + i), 8, L"  " + to_wide(SKINS[i][0]) + L"    - " + to_wide(SKINS[i][skin[i]]) + L" -");
    }

    ui64 i = 0;

    for (;;)
    {
        // 恢复上下 //
        if (i >= 1)
        {
            _con_::put_line(21, cast_<i32>(4 + i), 8, L"  " + to_wide(SKINS[i - 1][0]) + L"    - " + to_wide(SKINS[i - 1][skin[i - 1]]) + L" -");
        }
        else    // 选中第一个
        {
            const ui64 j = SKINS.size() - 1;
            _con_::put_line(21, cast_<i32>(4 + SKINS.size()), 8, L"  " + to_wide(SKINS[j][0]) + L"    - " + to_wide(SKINS[j][skin[j]]) + L" -");
        }

        if (i + 1 < SKINS.size())
        {
            _con_::put_line(21, cast_<i32>(6 + i), 8, L"  " + to_wide(SKINS[i + 1][0]) + L"    - " + to_wide(SKINS[i + 1][skin[i + 1]]) + L" -");
        }
        else    // 选中最后一个
        {
            _con_::put_line(21, 5, 8, L"  " + to_wide(SKINS[0][0]) + L"    - " + to_wide(SKINS[0][skin[0]]) + L" -");
        }

        // 选中 //
        _con_::put_line(21, cast_<i32>(5 + i), 7, L"[   ]  -   -");
        _con_::put_line(23, cast_<i32>(5 + i), 14, to_wide(SKINS[i][0]));
        _con_::put_line(30, cast_<i32>(5 + i), 11, to_wide(SKINS[i][skin[i]]));

        for (i32 key;;)
        {
            key = _getch();

            switch (key)
            {
            case 0: case 224:
                key = _getch();
                switch (key)    // 下标判断太恶心
                {
                case 72: i ? --i : i = SKINS.size() - 1;     break;
                case 80: i + 1 < SKINS.size() ? ++i : i = 0; break;
                case 75: skin[i] ? --skin[i] : skin[i] = SKINS[i].size() - 1;     break;
                case 77: skin[i] + 1 < SKINS[i].size() ? ++skin[i] : skin[i] = 0; break;
                }
                break;
            case 27: set_skins(); return;
            default: continue; // 跳过其他按键
            }

            break;
        }
    }
}


// 主界面 // k 为按键 (0 退出)
inline void main_screen(i32 &k)
{
    _con_::clear_screen();
    _con_::put_line(14, 4, 7, L"╔════════════════════════╗");
    _con_::put_line(14, 5, 7, L"║        ┌──────┐        ║");
    _con_::put_line(14, 6, 7, L"║        │ 菜单 │        ║");
    _con_::put_line(14, 7, 7, L"║        └──────┘        ║");
    _con_::put_line(14, 8, 7, L"║        1. 选关         ║");
    _con_::put_line(14, 9, 7, L"║        2. 皮肤         ║");
    _con_::put_line(14,10, 7, L"╟──────────┬──┬──────────╢");
    _con_::put_line(14,11, 7, L"║ 数字选择 │77│ esc 退出 ║");
    _con_::put_line(14,12, 7, L"╚══════════╧══╧══════════╝");
    _con_::put_line(23, 5,10,          L"┌──────┐");
    _con_::put_line(23, 6,10,          L"│ 菜单 │");
    _con_::put_line(23, 7,10,          L"└──────┘");
    _con_::put_line(23, 8,14,          L"1.");
    _con_::put_line(23, 9,14,          L"2.");
    _con_::put_line(26, 8,11,             L"选关");
    _con_::put_line(26, 9,11,             L"皮肤");
    _con_::put_line(16,11,10,   L"数字选择");
    _con_::put_line(30,11,10,                 L"esc 退出");

    for (i32 key;;)
    {
        key = _getch();

        switch (key)
        {
        case 27: k = 0; return;
        case 49: k = 1; return; // '1'
        case 50: k = 2; return; // '2'
        }
    }
}


// 通关画面 // 返回是否重开
inline bool end_screen(bool is_best)
{
    _con_::clear_screen();
    _con_::set_size(0, 0, min_W, min_H); // 复原
    _con_::put_line( 2, 1,10, L"================================================");
    _con_::put_line(14, 2,14,             L"* * *");
    _con_::put_line(21, 2,12,                    L"你 过 关 !");
    _con_::put_line(33, 2,14,                                L"* * *");
    _con_::put_line( 2, 3,10, L"================================================");
    _con_::put_line(12, 5,14,           L"*    *    *    *    *    *");
    _con_::put_line(10, 6,14,         L"*      Y O U   W I N ! !     *");
    _con_::put_line(12, 7,14,           L"*    *    *    *    *    *");
    _con_::put_line( 3, 9, 7,   L"通关总耗时: ");
    _con_::put_line( 5,10, 7,     L"消耗步数: ");
    _con_::put_line( 5,12, 7,     L"历史最佳: ");
    _con_::put_line( 1,14, 7, L"按'esc'返回选关 | 按'r'重开");

    // 耗时 //
    char buf[192];
    std::snprintf(buf, sizeof(buf), "        %9.3lf 秒", MS / 1000.0);
    _con_::put_line(14,  9, 11, to_wide(buf));

    // 步数 //
    std::snprintf(buf, sizeof(buf), "%4d 步", STEP);
    _con_::put_line(14, 10, 11, to_wide(buf));

    // 最佳 //
    if (is_best)
    {
        std::snprintf(buf, sizeof(buf), "%4d 步 %9.3lf 秒 新纪录! 裱起来!", STEP, MS / 1000.0);
        _con_::put_line(14, 12, 10, to_wide(buf));
    }
    else
    {
        std::snprintf(buf, sizeof(buf), "%4d 步 %9.3lf 秒", BESTS[CHOSEN].first, BESTS[CHOSEN].second / 1000.0);
        _con_::put_line(14, 12, 11, to_wide(buf));
    }

    // 闪烁 + 退出 //
    for (i32 key;;)
    {
        _con_::put_line(17, 6, Rand_color(), L"Y O U   W I N ! !");
        Sleep(100);

        if (_kbhit())
        {
            key = _getch();

            switch (key)
            {
            case 27:           return false;
            case 82: case 114: return true; // 'R' 'r'
            }
        }
    }
}

}   // namespace _ui_

}   // namespace _push_boxes_
