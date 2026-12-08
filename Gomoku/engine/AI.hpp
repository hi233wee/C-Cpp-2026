#pragma once

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "engine/AI_DEF.hpp"
#include "engine/AI_GLOBAL.hpp"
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


// 主函数：返回根节点选出的手
inline Move AI(cui8 me)
{
	tt_clear();	// 现在是清和不清有时好有时坏, 神了

	/*	目前可能原因
	keep 每步有 2.4 倍的"更深条目直接给分"
	—— 根节点每个候选手的分数，
	一部分来自上一步遗留的深条目（比如 24 层）、
	一部分来自本步的新搜索（比如 14 层），
	tmpv 拿这两种数比大小，就不是同一把尺子了；
	清表后同一步内所有分数都来自同一轮迭代，比较才自洽。
	*/

	eval_board();
	hash_board();

	g_time_start();

	Node& nd = node[0];

	i16 n0 = gen_moves(me, def::ROOT_LIMIT, nd.list);
	if (n0 <= 0)
	{
		g_last_depth = 0;
		g_last_score = 0;
		g_time_end();
		return Move{};
	}

	timer_start(g_think_ms);

	for (ui8 d = 2; d <= def::MAX_DEPTH; d += 2) // 迭代加深方便控时
	{
		i16 n = std::min(n0, cast_<i16>(d << 1));

		put_first(nd, n);

		i16 tmpi = 0;
		i64 tmpv = -def::INF - d;

		for (i16 i = 0; i < n && intime(); ++i)
		{
			if (def::AI_check_win(nd.list[i].x, nd.list[i].y, me))
			{
				g_last_depth = 1;
				g_last_score = def::INF;
				g_time_end();
				return nd.list[i];
			}
			else
			{
				Node& ch = node[1];
				ch.me = me ^ 1;
				ch.depth = d - 1;
				ch.ply = 1;
				ch.alpha = -def::INF;
				ch.beta = -tmpv;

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

		tt_store(TTEntry{ g_key, tmpv, d, nd.list[0].x, nd.list[0].y, TT_EXACT });
	}

	g_time_end();
	return nd.list[0]; // 最佳都被换到 0
}

}	// namespace ai

// 待办:
//	 1. gen_moves() 智能判断留多少, 可以每层留固定比例, 再加根据搜索层数留比例
//   2. VCF: 只搜"冲四 -> 必应"这条强制线, 每步都是强制手, 能穿 20~30 步, 补深度不够的洞
//   3. Quiescence: 叶子只搜强制手(冲四/活四)直到安静, 别在"还在打"的局面硬评估
//   7. LMR: 排序靠后的手先按 depth-2 搜, 结果超过 alpha 再补搜, 省 20~30%
