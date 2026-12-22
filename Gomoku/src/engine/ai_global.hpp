#pragma once

#include "core/DEF.hpp"
#include "core/TYPE.hpp"
#include "engine/ai_def.hpp"


namespace _ai_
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
