#pragma once

#include "core/TYPE.hpp"


constexpr i16 SIZE = 15;            // 棋盘大小


struct Move                         // 候选点
{
    i16 x = 0;
    i16 y = 0;
};
