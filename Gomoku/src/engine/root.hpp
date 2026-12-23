#pragma once

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "engine/ai_def.hpp"
#include "engine/ai_global.hpp"
#include "engine/board_score.hpp"
#include "engine/gen_moves.hpp"
#include "engine/hash.hpp"
#include "engine/search.hpp"
#include "engine/qs.hpp"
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


namespace _ai_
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

	if (g_clear_tt_each_move) { tt_clear(); }
	// 关于清不清 tt :
	// 通过实践证明, 就是因为之前叶子返回静态估值, 不同深度下分数准确性不保证
	// 有 QS 明显改善
	// 还有一个问题:
	// 不同条件下窗口不同, tt 标签可能失效

	eval_board();
	hash_board();

	Node& nd = node[0];

	MoveMsg msg0 = gen_moves(me, MAX_DEPTH, nd.list);
	if (msg0.win)
	{
		g_last_depth = 1;
		g_last_score = INF - 1;
		g_time_end();
		return nd.list[0];
	}
	if (msg0.lose)
	{
		g_last_depth = 1;
		g_last_score = -INF + 1;
		g_time_end();
		return nd.list[0];
	}
	if (msg0.n <= 0)
	{
		g_last_depth = 0;
		g_last_score = board_val[me] - board_val[me ^ 1];
		g_time_end();
		return Move{-1, -1};
	}
	/*if (msg0.n == 1)
	{
		g_last_depth = 1;
		do_move(nd.list[0].x, nd.list[0].y, me);
		g_last_score = board_val[me] - board_val[me ^ 1];
		undo_move(nd.list[0].x, nd.list[0].y, me);
		g_time_end();
		return nd.list[0];
	}*/	// 不清 tt 了这个会减少为下一次的搜索

	timer_start(g_think_ms);

	for (ui8 d = 2; d <= MAX_DEPTH; d += 2) // 迭代加深方便控时
	{
		i16 n = std::min<i16>(msg0.n, d + ui8log2(d));
		qs_depth = std::max<ui8>(d < 5 ? 3 : 7, d >> 1);

		put_first(nd, n);

		i16 tmpi = 0;
		i64 tmpv = -INF - d;

		for (i16 i = 0; i < n && intime(); ++i)
		{
			/*if (AI_check_win(nd.list[i].x, nd.list[i].y, me))
			{
				g_last_depth = 1;
				g_last_score = INF - 1;
				g_time_end();
				return nd.list[i];
			}*/  // 因为 gen_move 干了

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
//   把最大等级, 大于等于活三(或冲四)点, 丢进缓存
//   LMR, RFP, LMP, 强制手延长
//   置换表杀棋分 ply , 跨手老化 (可以试试全局当前第几手)
//   qs 少搜了堵对方 (不知道要不要加)
//   根层 VCF 必杀 + 根层扫雷 (找己杀, 排除让对手杀的候选)
//   以上一些条件可以放一个函数在 root 里调用来算