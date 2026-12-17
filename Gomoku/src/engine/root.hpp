#pragma once

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "engine/ai_def.hpp"
#include "engine/ai_global.hpp"
#include "engine/board_score.hpp"
#include "engine/gen_moves.hpp"
#include "engine/hash.hpp"
#include "engine/search.hpp"
#include "engine/time.hpp"
#include "engine/tt.hpp"
#include "engine/try_move.hpp"

#include <algorithm>

// 点打分: point_score.hpp
//
// 给整个局面打分: board_score.hpp
//
// 候选点生成与排序: gen_moves.hpp
//
// 搜索: search.hpp
//
// 哈希: hash.hpp
//
// 置换表: tt.hpp


namespace ai
{

// 最佳手优先
inline void put_first(Node& nd, ci16 n)
{
	if (TTEntry* entry = tt_probe(g_key))	// 查表
	{
		nd.tt.x = entry->mx;
		nd.tt.y = entry->my;
		if (bit_at(nd.tt.x, nd.tt.y) != 2) { return; }

		for (i16 i = 0; i < n; ++i)
		{
			if (nd.list[i].x == nd.tt.x && nd.list[i].y == nd.tt.y)
			{
				for (; i > 0; --i) { std::swap(nd.list[i], nd.list[i - 1]); }
				return;
			}
		}
		for (i16 i = n; i > 0; --i)
		{
			std::swap(nd.list[i], nd.list[i - 1]);
		}
		nd.list[0] = nd.tt;	// 硬插要配合清 TT
	}
}

// 返回根节点选出的手
inline Move root(cui8 me)
{
	g_time_start();

	if (g_clear_tt_each_move) { tt_clear(); }	// 现在是清和不清有时好有时坏, 神了

	/*	可能原因
	keep 
	一部分来自上一步遗留的深条目 (比如 24 层),
	一部分来自本步的新搜索 (比如 14 层),
	tmpv 拿这两种数比大小, 就不是同一把尺子了;
	清表后同一步内所有分数都来自同一轮迭代, 比较才自洽.
	*/

	eval_board();
	hash_board();

	Node& nd = node[0];

	i16 n0 = gen_moves(me, MAX_DEPTH, nd.list);
	if (n0 <= 0)
	{
		g_last_depth = 0;
		g_last_score = board_val[me] - board_val[me ^ 1];
		g_time_end();
		return Move{-1, -1};
	}
	if (n0 == 1)
	{
		g_last_depth = 1;
		do_move(nd.list[0].x, nd.list[0].y, me);
		g_last_score = board_val[me] - board_val[me ^ 1];
		undo_move(nd.list[0].x, nd.list[0].y, me);
		g_time_end();
		return nd.list[0];
	}

	timer_start(g_think_ms);

	for (ui8 d = 2; d <= MAX_DEPTH; d += 2) // 迭代加深方便控时
	{
		i16 n = std::min<i16>(n0, d + i8log2(d));

		put_first(nd, n);

		i16 tmpi = 0;
		i64 tmpv = -INF - d;

		for (i16 i = 0; i < n && intime(); ++i)
		{
			if (AI_check_win(nd.list[i].x, nd.list[i].y, me))
			{
				g_last_depth = 1;
				g_last_score = INF;
				g_time_end();
				return nd.list[i];
			}
			else
			{
				Node& ch = node[1];
				ch.alpha = -INF;
				ch.beta = -tmpv;
				ch.me = me ^ 1;
				ch.depth = d - 1;
				ch.ply = 1;

				do_move(nd.list[i].x, nd.list[i].y, me);

				i64 v = -negamax(ch);
				if (v > tmpv) { tmpv = v; tmpi = i; }

				undo_move(nd.list[i].x, nd.list[i].y, me);
			}

		}
		if (!intime()) { break; } // 不用 over_time()

		g_last_depth = d;
		g_last_score = tmpv;

		std::swap(nd.list[0], nd.list[tmpi]);

		tt_store(TTEntry{ g_key, tmpv, nd.list[0].x, nd.list[0].y, d, TT_EXACT });
	}

	g_time_end();
	return nd.list[0]; // 最佳都被换到 0
}

}

// 待办:
//   0. 我的 AI 真神了, 接什么传统优化都不行
//   3. 可以考虑分块, 若一个区域没有变化, 或许可以用那个区域搜索结果 (难写)
//   7. 最直接的问题: 叶子估值直接返回静态 (难写)
