#pragma once

#include "../../common/type.hpp"
#include "../../common/console.hpp"


namespace _warehouse_
{

namespace _ui_
{

inline constexpr ci8 *COLOR_NAMES[16] = // 颜色模版
{"黑色","深蓝","深绿","青色","深红","紫色","暗黄","浅灰","深灰","亮蓝","亮绿","亮青","亮红","亮紫","黄色","白色"};
// 0      1      2      3     4      5      6      7     8      9     10     11     12     13    14     15  //

inline constexpr i32 min_W = 49;    // 最小宽度 (给人留点发挥空间)
inline constexpr i32 min_H = 25;    // 最小高度 (check 界面 23)


// 初始化
inline void init()
{
    _con_::init_cp();
    _con_::set_console_font();
    _con_::lock_window();
    _con_::set_size(0, 0, min_W, min_H);
    _con_::get_size(_con_::C_col, _con_::C_row);
    _con_::hide_cursor();
    _con_::clear_screen();
}


// 结束恢复
inline void end()
{
    _con_::show_cursor();
    _con_::unlock_window();
    _con_::set_color( 0, 7);
}

}   // namespace _ui_

}   // namespace _warehouse_
