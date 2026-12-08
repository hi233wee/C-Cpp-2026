#pragma once

// 主程序唯一能看到的 AI 接口。
// 里面只做转发，不写搜索逻辑；主程序不需要知道 ai:: 下面有什么。

#include "core/DEF.hpp"
#include "engine/ai.hpp"


namespace app
{

inline Move ai_think(ui8 side)
{
	return ai::AI(side);
}

inline void ai_reset_stats()
{
	g_last_depth = 0;
	g_last_score = 0;
	g_last_ms = 0;
}

}	// namespace app
