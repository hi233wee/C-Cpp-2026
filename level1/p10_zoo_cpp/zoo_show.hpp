#pragma once

#include "../common/type.hpp"
#include "../common/console.hpp"
#include "zoo.hpp"


namespace _zoo_
{

namespace _show_
{

// 初始化
inline void init()
{
    _con_::init_cp();
    _con_::clear_screen();
    _con_::hide_cursor();
}


// 展示
inline void show()
{
    zoo Z_7;
    animal cat("cat", "neow 喵");
    animal dog("dog", "bark 汪");
    Z_7.add(cat);
    Z_7.add(dog);

    Z_7.call();

    animal bird("bird", "chirp 啾啾啾");
    Z_7.add(bird);
    Z_7.call(2);    // 从零开始的下标

    animal wolfdog("wolfdog", "howl 嗷呜");
    Z_7.add(wolfdog);
    Z_7.remove(1);  // 狼狗把狗赶出去了
    Z_7.call();

    _con_::then();
}


inline i32 run()
{
    init();

    show();

    _con_::show_cursor();
    return 0;
}

}   // namespace _ui_

}   // namespace _zoo_
