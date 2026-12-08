#pragma once

#include "engine/ai_def.hpp"


// AI 内部：每点棋型缓存 + 局面分, 界面/主程序一律不该碰
// 跨步统计 g_last_* 是 AI 写、UI 读，放 core/GLOBAL.hpp。
namespace ai::def
{
	// 有子点
	inline Level point_levels[SIZE * SIZE][4];	// 每点每方向的型
	inline i64   point_val[SIZE * SIZE];		// 每点的组合分
	inline i64   board_val[3] = { 0 };			// 双方局面分

	// 空点试下
	inline Level empty_levels[2][SIZE * SIZE][4];
	inline i64   empty_val[2][SIZE * SIZE];


	// 落子之前判断 (用 empty_val)
	inline bool AI_check_win(i16 x, i16 y, ui8 me)
	{
		return empty_val[me][cast_<ui16>(y * SIZE + x)] >= S_5;
	}
}
