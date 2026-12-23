#pragma once

#include "../common/type.hpp"
#include "running_letter_ui.hpp"

#include <windows.h>

namespace _running_letter_
{

#define sleeptime 50

// 前进转向
inline void step(i32 &x, i32 &y, i32 &o, i32 w, i32 W, i32 H)
{
    // 右 //
      if (x + w > W &&o == 0) { o = 1; }
    else if (o == 0) { ++x; }

    // 下 //
    else if (y >= H &&o == 1) { o = 2; }
    else if (o == 1) { ++y; }

    // 左 //
    else if (x <= 0 && o == 2) { o = 3; }
    else if (o == 2) { --x; }

    // 上 //
    else if (y <= 0 && o == 3) { o = 0; }
    else if (o == 3) { --y; }
}


inline i32 run()
{
    _ui_::init();

    i32 W = 0;
    i32 H = 0;  // 控制台
    _ui_::set_window(W, H);

    i32 w = 0;
    if (!_ui_::set_string(w, W)) { return 0; }

    _ui_::note();

    i32 o = 0, x = 0, y = 0;    // 状态, 开头位置, 按键

    for (;;)
    {
        step(x, y, o, w, W, H);
        _ui_::put_string(x, y);

        if (_ui_::is_esc()) { return 0; }
        Sleep(sleeptime);
    }

    return 0;
}

#undef sleeptime

}   // namespace _running_letter_
