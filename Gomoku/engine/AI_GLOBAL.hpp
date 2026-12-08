#pragma once

#include "engine/AI_DEF.hpp"


// AI 状态：跨步统计 + 实时预算
namespace ai
{
	inline ui16 g_think_ms   = def::THINK_DEFAULT;	// 由界面滑条实时改
	inline ui8  g_last_depth = 0;					// 上一步完成深度
	inline i64  g_last_score = 0;					// 上一步根分值
	inline ui32 g_last_ms    = 0;					// 上一步实际用时
}


// AI 内部：每点棋型缓存 + 局面分, 界面/主程序一律不该碰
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
