#pragma once

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "engine/ai_def.hpp"
#include "engine/ai_global.hpp"
#include "engine/gen_moves.hpp"
#include "engine/time.hpp"
#include "engine/try_move.hpp"

#include <bit>


namespace _ai_
{
constexpr ui8 QS_MOVE_LIMIT = 37;

struct QS_Node
{
	i64 alpha = 0;
	i64 beta = 0;
	i64 best = 0;
	ui8 me = 0;
	ui8 ply = 0;	// QS 相对层数
	ui8 base = 0;	// 进入 QS 时的主搜索 ply
	Move list[QS_MOVE_LIMIT];
};
inline QS_Node qs_node[MAX_DEPTH + 7];

inline ui8 qs_depth = 0;

inline i64 qs_score(QS_Node& nd)
{
	if (nd.ply >= qs_depth) { return board_val[nd.me] - board_val[nd.me ^ 1]; }

	if (over_time()) { return board_val[nd.me] - board_val[nd.me ^ 1]; }

	ui64 cand[SIZE] = {};
	gen_cand(cand);

	i16  n = 0;
	ui8 no = 0;

	for (i16 y = 0; y < SIZE; ++y)
	{
		ui64 bits = cand[y] & ~(board[0][y] | board[1][y]);

		while (bits)
		{
			i16 x = cast_<i16>(std::countr_zero(bits));
			bits &= bits - 1;
			ui16 place = cast_<ui16>(y * SIZE + x);

			if (empty_val[nd.me][place] >= S_5) { return INF - (nd.base + nd.ply); }
			if (empty_val[nd.me ^ 1][place] >= S_5)
			{
				++no;
				n = 1;
				nd.list[0] = { x, y };
				continue;
			}
			if (no) { continue; }
			if (empty_val[nd.me][place] >= S_S4 && n < QS_MOVE_LIMIT)
			{
				nd.list[n++] = { x, y };
			}
		}
	}

	if (no >= 2) { return -INF + (nd.base + nd.ply); }
	if (no == 1)
	{
		do_move(nd.list[0].x, nd.list[0].y, nd.me);

		QS_Node& ch = qs_node[nd.ply + 1];
		ch.alpha = -nd.beta;
		ch.beta = -nd.alpha;
		ch.me = nd.me ^ 1;
		ch.ply = nd.ply + 1;
		ch.base = nd.base;

		i64 v = -qs_score(ch);

		undo_move(nd.list[0].x, nd.list[0].y, nd.me);

		return v;
	}

	nd.best = board_val[nd.me] - board_val[nd.me ^ 1];	// 不继续的选择
	if (nd.best >= nd.beta) { return nd.best; }
	if (nd.best > nd.alpha) { nd.alpha = nd.best; }	// stand-pat

	for (i16 i = 0; i < n; ++i)
	{
		do_move(nd.list[i].x, nd.list[i].y, nd.me);

		QS_Node& ch = qs_node[nd.ply + 1];
		ch.alpha = -nd.beta;
		ch.beta = -nd.alpha;
		ch.me = nd.me ^ 1;
		ch.ply = nd.ply + 1;
		ch.base = nd.base;

		i64 v = -qs_score(ch);

		undo_move(nd.list[i].x, nd.list[i].y, nd.me);

		if (v > nd.best) { nd.best = v; }
		if (nd.best > nd.alpha) { nd.alpha = nd.best; }
		if (nd.alpha >= nd.beta) { break; }
	}
	return nd.best;
}

}	// namespace _ai_
