#pragma once

#include "core/TYPE.hpp"


constexpr i16 SIZE = 15;            // 棋盘大小


inline constexpr ui16 THINK_MIN     = 100;
inline constexpr ui32 THINK_MAX     = 77000;
inline constexpr ui16 THINK_STEP    = 100;
inline constexpr ui16 THINK_DEFAULT = 700;


struct Move                         // 候选点
{
    i16 x = 0;
    i16 y = 0;
};


enum class EventType : ui8
{
    None,   // 没有事件
    Close,  // 关窗
    Place,  // 落子
    Reset,  // 重置
    Undo,   // 撤销
    AI,     // 让 AI 走
    Hover   // 鼠标悬停
};

struct Event
{
    EventType type = EventType::None;
    i16 x = 0;
    i16 y = 0;  // 棋盘格坐标
};
