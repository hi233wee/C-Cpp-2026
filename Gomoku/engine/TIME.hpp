#pragma once
#include "core/DEF.hpp"

#include <chrono>


using Clock = std::chrono::steady_clock;

inline bool g_overtime = false;
inline Clock::time_point g_time_limit = Clock::now();
inline ui16 g_nodes = 0;	// 访问次数

// 根用
inline bool intime()
{
    return !g_overtime; // 防止出来之后才超时被跳过
}

// 枝用
inline bool over_time()
{
	// 每个节点都查就太费时
    if (++g_nodes & 1023) { return g_overtime; }
	if (Clock::now() > g_time_limit) { g_overtime = true; }
	return g_overtime;
}

// 初始化
inline void timer_start(ui16 ms)
{
	g_overtime = false;
	g_time_limit = Clock::now() + std::chrono::milliseconds(ms);
}
