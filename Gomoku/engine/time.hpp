#pragma once

#include "core/DEF.hpp"
#include "engine/AI_DEF.hpp"
#include "engine/AI_GLOBAL.hpp"

#include <chrono>


// 搜索计时
namespace ai
{
	using steady_clock = std::chrono::steady_clock;
	using milliseconds = std::chrono::milliseconds;

	inline bool overtime = false;
	inline steady_clock::time_point time_limit = steady_clock::now();
	inline ui16 time_nodes = 0;	// 访问次数


	// 根用：防止出来之后才超时被跳过
	inline bool intime()
	{
		return !overtime;
	}

	// 枝用：每个节点都查表就太费时
	inline bool over_time()
	{
		if (++time_nodes & def::TIME_CHECK) { return overtime; }
		if (steady_clock::now() > time_limit) { overtime = true; }
		return overtime;
	}

	// 初始化预算
	inline void timer_start(cui16 ms)
	{
		overtime = false;
		time_limit = steady_clock::now() + milliseconds(ms);
	}


	// 计 AI 单步时长
	inline steady_clock::time_point g_time_begin = steady_clock::now();

	inline void g_time_start()
	{
		g_time_begin = steady_clock::now();
	}

	inline void g_time_end()
	{
		g_last_ms = cast_<ui32>(std::chrono::duration_cast<milliseconds>(
			steady_clock::now() - g_time_begin).count());
	}
}
