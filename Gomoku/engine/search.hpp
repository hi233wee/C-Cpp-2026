#pragma once

#include "core/GLOBAL.hpp"
#include "engine/ai_def.hpp"
#include "engine/ai_global.hpp"
#include "engine/board_score.hpp"
#include "engine/gen_moves.hpp"
#include "engine/tt.hpp"
#include "engine/hash.hpp"
#include "engine/try_move.hpp"
#include "engine/time.hpp"

#include <algorithm>

// 本文件是 AI 内部实现, 下面用的棋型 / 缓存直接摊开
using namespace ai::def;


// 封装搜索上下文
struct Node
{
	struct Best	// 最佳点
	{
		i16 x = 0;
		i16 y = 0;
		i64 score = -INF;
		Best() = default;
		Best(ui8 ply) : score(-INF + ply) {}
	};
	Best best;
	i64  alpha = -INF;
	i64  beta = INF;
	Move tt;				// 置换表给的手
	Move list[SIZE * SIZE];	// 生成的手
	ui8  me = ui8{ 2 };
	ui8  depth = 0;
	ui8  ply = 0;
	bool bigger = false;	// 涨过 alpha
	bool pvs = false;		// 搜过全窗
	bool cut = false;		// 剪枝了
	Node() = default;
	Node(ui8 ply) : best(ply) {}
};
// 搜索上下文
inline Node node[ai::def::MAX_DEPTH + 7];


inline i64 negamax(Node& nd);

// 搜一手
inline void search_move(Node& nd, i16 x, i16 y)
{
	if (bit_at(x, y) != 2) { return; }

	if (AI_check_win(x, y, nd.me))
	{
		nd.best.score = INF - nd.ply;
		nd.best.x = x;
		nd.best.y = y;
		nd.cut = true;
		return;	// 早点赢好
	}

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
		nd.best.score = v;
		nd.best.x = x;
		nd.best.y = y;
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
		nd.tt.x = nd.tt.y = -1;
		return false;
	}

	nd.tt.x = entry->mx;
	nd.tt.y = entry->my;

	if (bit_at(entry->mx, entry->my) != 2)
	{
		nd.tt.x = nd.tt.y = -1;
		return false;
	}

	if (entry->depth >= nd.depth)
	{
		if (entry->flag == TT_EXACT)
		{
			nd.best.score = entry->score;
			nd.best.x = entry->mx;
			nd.best.y = entry->my;
			return true;
		}
		if (entry->flag == TT_LOWER) { nd.alpha = std::max(nd.alpha, entry->score); }
		if (entry->flag == TT_UPPER) { nd.beta  = std::min(nd.beta , entry->score); }
		if (nd.alpha >= nd.beta)
		{
			nd.best.score = entry->score;
			nd.best.x = entry->mx;
			nd.best.y = entry->my;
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
	if (nd.depth == 0) { return board_val[nd.me] - board_val[nd.me ^ 1]; }

	i16 n = gen_moves(nd.me, cast_<i16>(nd.depth + std::log2(nd.depth)), nd.list);
	if (n <= 0) { return board_val[nd.me] - board_val[nd.me ^ 1]; }

	nd.best = Node::Best(nd.ply);
	nd.bigger = false;
	nd.pvs = false;
	nd.cut = false;

	if (put_first(nd)) { return nd.best.score; }

	if (ai::over_time()) { return board_val[nd.me] - board_val[nd.me ^ 1]; }

	for (i16 i = 0; i < n; ++i)
	{
		if (nd.list[i].x == nd.tt.x && nd.list[i].y == nd.tt.y) { continue; }

		search_move(nd, nd.list[i].x, nd.list[i].y);

		if (nd.cut) { break; }
		nd.pvs = true;
	}
	if (!ai::intime()) { return nd.best.score; }

	// best.score <= alpha: 搜完得到上界, 子节点剪枝会返回 -alpha 的值
	//				   又因为会改 alpha, 所以用 nobigger
	// best.score >=  beta: 剪枝了, 得到下界
	// alpha < best.score < beta: 搜完得到精确值
	tt_store(TTEntry{ g_key, nd.best.score, nd.depth, nd.best.x, nd.best.y,
		nd.bigger ? (nd.best.score >= nd.beta ? TT_LOWER : TT_EXACT) : TT_UPPER });

	return nd.best.score;
}
// 我试了很多, 发现加 killer 反而更慢, 就去掉了
