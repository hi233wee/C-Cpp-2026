#pragma once

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "engine/ai_def.hpp"
#include "engine/ai_global.hpp"
#include "engine/gen_moves.hpp"
#include "engine/hash.hpp"
#include "engine/qs.hpp"
#include "engine/time.hpp"
#include "engine/tt.hpp"
#include "engine/try_move.hpp"

#include <algorithm>


namespace _ai_
{

// 封装搜索上下文
struct Node
{
	struct Best	// 最佳点
	{
		i64 score = -INF;
		i16 x = 0;
		i16 y = 0;
		/*
		Best() = default;
		Best(ui8 ply) : score(-INF - ply) {}
		Best(const Best& o) : score(o.score), x(o.x), y(o.y) {}
		Best(Best&& o) : score(o.score), x(o.x), y(o.y) {}*/
	};
	Best best;
	i64  alpha = -INF;
	i64  beta = INF;
	Move tt;				// 置换表给的手
	Move list[SIZE * SIZE];	// 生成的手
	ui8  me = ui8{ 2 };
	ui8  depth = 0;
	ui8  ply = 0;
	bool pvs = false;		// 搜过全窗
	bool cut = false;		// 剪枝了
	bool bigger = false;	// 涨过 alpha
	// Node() = default;
	// Node(ui8 ply) : best(ply) {}
};
// 搜索上下文
inline Node node[MAX_DEPTH + 7];


inline i64 negamax(Node& nd);

// 搜一手
inline void search_move(Node& nd, i16 x, i16 y)
{
	if (bit_at(x, y) != 2) { return; }

	/*if (AI_check_win(x, y, nd.me))
	{
		nd.best = { INF - nd.ply, x, y };
		nd.cut = true;
		nd.bigger = true;
		return;	// 早点赢好
	}*/ // 因为 gen_move 干了

	i64 v;

	Node& ch = node[nd.ply + 1];
	ch.me = nd.me ^ 1;
	ch.depth = nd.depth - 1;
	ch.ply = nd.ply + 1;

	do_move(x, y, nd.me);

	if (!nd.pvs)	// 第一手全窗, 之后空窗白搜
	{
		ch.alpha = -nd.beta;
		ch.beta = -nd.alpha;
		v = -negamax(ch);
		nd.pvs = true;
	}
	else
	{
		ch.alpha = -nd.alpha - 1;
		ch.beta = -nd.alpha;
		v = -negamax(ch);

		if (v > nd.alpha && v < nd.beta)
		{
			ch.alpha = -nd.beta;
			ch.beta = -nd.alpha;
			v = -negamax(ch);
		}
	}

	undo_move(x, y, nd.me);

	if (v > nd.best.score)
	{
		nd.best = { v, x, y };
	}
	if (v > nd.alpha)
	{
		nd.alpha = v;
		nd.bigger = true;
	}
	if (nd.alpha >= nd.beta) { nd.cut = true; }
}


// 表手优先, 先搜它, 深度够用它的分
inline bool put_first(Node &nd)
{
	TTEntry* entry = tt_probe(g_key);

	if (!entry)
	{
		nd.tt = { -1,-1 };
		return false;
	}
	if (bit_at(entry->mx, entry->my) != 2)
	{
		nd.tt = { -1,-1 };
		return false;
	}

	nd.tt = { entry->mx, entry->my };

	if (entry->depth >= nd.depth)
	{
		if (entry->flag == TT_EXACT)
		{
			nd.best = { entry->score, entry->mx, entry->my };
			return true;
		}
		if (entry->flag == TT_LOWER) { nd.alpha = std::max(nd.alpha, entry->score); }
		if (entry->flag == TT_UPPER) { nd.beta  = std::min(nd.beta , entry->score); }
		if (nd.alpha >= nd.beta)
		{
			nd.best = { entry->score, entry->mx, entry->my };
			return true;
		}
	}

	search_move(nd, entry->mx, entry->my);
	nd.pvs = true;

	return nd.cut;
}


// 极大极小搜索, 以 nd.me 的视角
inline i64 negamax(Node &nd)
{
	if (nd.depth == 1)
	{
		QS_Node& ch = qs_node[0];
		ch.alpha = nd.alpha;
		ch.beta = nd.beta;
		ch.me = nd.me;
		ch.ply = 0;
		ch.base = nd.ply;
		return qs_score(ch);
	}

	if (over_time()) { return board_val[nd.me] - board_val[nd.me ^ 1]; }

	MoveMsg msg = gen_moves(nd.me, nd.depth + ui8log2(nd.depth), nd.list);
	if (msg.win) { return INF - nd.ply; }
	if (msg.lose) { return -INF + nd.ply; }
	if (msg.n <= 0) { return board_val[nd.me] - board_val[nd.me ^ 1]; }

	nd.best = { -INF - nd.ply, 0, 0 };
	nd.pvs = false;
	nd.cut = false;
	nd.bigger = false;

	if (put_first(nd)) { return nd.best.score; }

	for (i16 i = 0; i < msg.n; ++i)
	{
		if (nd.list[i].x == nd.tt.x && nd.list[i].y == nd.tt.y) { continue; }

		search_move(nd, nd.list[i].x, nd.list[i].y);

		if (nd.cut) { break; }
		nd.pvs = true;
	}
	if (!intime()) { return nd.best.score; }

	// best.score <= alpha: 搜完得到上界, 子节点剪枝会返回 -alpha 的值
	//				   又因为会改 alpha, 所以用 nobigger
	// best.score >=  beta: 剪枝了, 得到下界
	// alpha < best.score < beta: 搜完得到精确值
	tt_store(TTEntry{ g_key, nd.best.score, nd.best.x, nd.best.y, nd.depth,
		nd.bigger ? (nd.best.score >= nd.beta ? TT_LOWER : TT_EXACT) : TT_UPPER });

	return nd.best.score;
}
// 我试了很多, 发现
// killer, VCF 都没收益

}	// namespace _ai_