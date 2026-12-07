#pragma once

#include "core/TYPE.hpp"

#include <climits>


constexpr i16 SIZE = 15;            // 棋盘大小
constexpr ui8  AI_DEPTH = 77;
constexpr ui16 AI_LIMIT = 17;
constexpr ui16 AI_TIME = 700;          // 默认思考预算 (网页/APK 滑条同默认)
constexpr double Mine_W = 1.0;
constexpr double  Opp_W = 0.9;      // 暂时先这样


constexpr i64 INF = LLONG_MAX >> 2;

enum Level : ui8  // 棋型等级
{
    LV_NONE = 0,
    LV_JJO2, LV_JO2, LV_CO2,        // 跳两格 / 跳一格 / 连
    LV_S3,                          // 眠三 (不分跳连)
    LV_JO3, LV_CO3,                 // 跳活三 / 连活三
    LV_S4,  LV_O4,  LV_5
};

// 组合分
constexpr i64 S_5    = 77'777'777'777;   // 五连
constexpr i64 S_O4   =  7'777'777'777;   // 活四
constexpr i64 S_S4S4 =  7'777'777'777;   // 双眠四
constexpr i64 S_S4O3 =     77'777'777;   // 眠四活三
constexpr i64 S_O3O3 =      7'777'777;   // 双活三
constexpr i64 S_S4S3 =      1'777'777;   // 眠四眠三
constexpr i64 S_S4O2 =        777'777;   // 眠四活二
constexpr i64 S_S4   =        177'777;   // 冲(眠)四
constexpr i64 S_O3S3 =         37'777;   // 活三眠三
constexpr i64 S_O3O2 =         17'777;   // 活三活二
constexpr i64 S_CO3  =         17'777;   // 连活三
constexpr i64 S_JO3  =         12'777;   // 跳活三
constexpr i64 S_S3S3 =          1'777;   // 双眠三
constexpr i64 S_S3O2 =          1'277;   // 眠三活二
constexpr i64 S_S3   =            777;   // 眠三
constexpr i64 S_O2O2 =            177;   // 双活二
constexpr i64 S_CO2  =             37;   // 连活二
constexpr i64 S_JO2  =             17;   // 跳一格的活二
constexpr i64 S_JJO2 =              7;   // 跳两格的活二
// 强不可打断, 先中可被 中+堵 打断, 弱可被中打断
// 我在想: 有些组合好像没什么用, 还不如直接加

struct Move                         // 候选点
{
    i16 x = 0;
    i16 y = 0;
};