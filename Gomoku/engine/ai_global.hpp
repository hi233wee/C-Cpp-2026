#pragma once

#include "engine/ai_def.hpp"

#include <algorithm>


// AI 内部：每点棋型缓存 + 局面分, 界面/主程序一律不该碰
// 跨步统计 g_last_* 是 AI 写、UI 读，放 core/GLOBAL.hpp。
namespace ai
{
	inline ui8 g_limit_mode = LIM_LOG2;	// 默认保持线上口径，对局程序可切换

	// 0 = 按外界 limit 留候选；>0 = 只留 score >= 最高分 * pct/100，忽略 limit
	// 最高分 <= 0 时自动退回 limit 路径（空盘/全零分不会一下留 200 多点）
	inline ui8 g_score_keep_pct = 0;

	// 每步是否清置换表。默认 true 与线上一致；对局测试可关掉测「保留」策略。
	inline bool g_clear_tt_each_move = true;

	// 根节点候选池：模式 2 的 d*2 最大到 2*MAX_DEPTH，一次生成够用
	inline i16 root_pool_limit()
	{
		return g_limit_mode == LIM_2D_D2 ? 2 * MAX_DEPTH : ROOT_LIMIT;
	}

	// 每一层迭代实际搜索的根候选数
	inline i16 root_limit(ui8 d)
	{
		switch (g_limit_mode)
		{
		case LIM_2D_D2: { i16 r = d; return r + r; }
		case LIM_LOG2:  { i16 r = d; return std::min<i16>(ROOT_LIMIT, r + i8log2(d)); }
		default:        return ROOT_LIMIT;
		}
	}

	// 子节点候选数
	inline i16 child_limit(ui8 depth)
	{
		i16 r = depth;
		return g_limit_mode == LIM_LOG2 ? r + i8log2(depth) : r + 2;
	}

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
