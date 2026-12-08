// WASM 版引擎入口：只依赖搜索/评估，不碰 SFML
//
// 前端每次调用时把整个棋盘传进来（225 个 int，0=黑 1=白 2=空），
// 引擎重算一遍缓存再搜索。eval_board 只要 23 µs，比维护两份状态更省心。
//
// 导出的 C 接口：
//   gomoku_ai(me, think_ms)  搜索一手，返回搜到的主搜索深度
//   gomoku_last_x/y()        上一手搜索结果
//   gomoku_win(x, y, me)     落子后是否成五（扫描版，不依赖缓存）

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "engine/AI_DEF.hpp"
#include "engine/AI_GLOBAL.hpp"
#include "engine/board_score.hpp"
#include "engine/gen_moves.hpp"
#include "engine/hash.hpp"
#include "engine/try_move.hpp"
#include "engine/tt.hpp"
#include "engine/time.hpp"
#include "engine/search.hpp"

// 本文件是 AI 的另一个入口, 内部名字直接摊开
using namespace ai::def;

namespace {

int g_lx = SIZE / 2;
int g_ly = SIZE / 2;
int g_depth = 0;
int g_score_lo = 0;   // 根分值低 32 位
int g_score_hi = 0;   // 根分值高 32 位

void set_score(i64 v)
{
	g_score_lo = cast_<i32>(v & 0xFFFFFFFFLL);
	g_score_hi = cast_<i32>((v >> 32) & 0xFFFFFFFFLL);
}

void clear_all()
{
	for (i16 y = 0; y < SIZE; ++y)
		for (i16 x = 0; x < SIZE; ++x) { bit_del(x, y); }

	undo_top = 0;
	undo_depth = 0;
	board_val[0] = board_val[1] = 0;

	for (i16 i = 0; i < SIZE * SIZE; ++i)
	{
		point_val[i] = 0;
		empty_val[0][i] = empty_val[1][i] = 0;
		for (i16 d = 0; d < 4; ++d)
		{
			point_levels[i][d] = LV_NONE;
			empty_levels[0][i][d] = LV_NONE;
			empty_levels[1][i][d] = LV_NONE;
		}
	}
}

// 与 AI.hpp 里的 AI_put_first 同逻辑（那里 include 了 SFML，不能复用）
void root_put_first(Node& nd, i16 n)
{
	if (TTEntry* entry = tt_probe(g_key))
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
		for (i16 i = n; i > 0; --i) { std::swap(nd.list[i], nd.list[i - 1]); }
		nd.list[0] = nd.tt;
	}
}

}	// namespace


extern "C" {

// 从 225 个格子重建棋盘并重算全部缓存
void gomoku_set_board(const int* cells, int count)
{
	clear_all();

	const int n = (count < SIZE * SIZE) ? count : SIZE * SIZE;
	for (int i = 0; i < n; ++i)
	{
		if (cells[i] == 0 || cells[i] == 1)
		{
			bit_put(cast_<i16>(i % SIZE), cast_<i16>(i / SIZE),
				cast_<ui8>(cells[i]));
		}
	}

	undo_top = 0;
	undo_depth = 0;

	eval_board();
	hash_board();
}

// 搜索一手，返回主搜索到达的深度（0 表示无棋可下）
int gomoku_ai(int me, int think_ms)
{
	tt_clear();

	eval_board();
	hash_board();

	Node& nd = node[0];

	i16 n = gen_moves(cast_<ui8>(me), ai::def::ROOT_LIMIT, nd.list);
	if (n <= 0) { g_lx = g_ly = SIZE / 2; g_depth = 0; return 0; }

	ai::timer_start(cast_<ui16>(think_ms < 50 ? 50 : think_ms));

	g_depth = 0;

	for (ui8 d = 2; d <= ai::def::MAX_DEPTH; d += 2)
	{
		root_put_first(nd, n);

		i16 tmpi = 0;
		i64 tmpv = -INF - d;

		for (i16 i = 0; i < n && ai::intime(); ++i)
		{
			if (AI_check_win(nd.list[i].x, nd.list[i].y, cast_<ui8>(me)))
			{
				g_lx = nd.list[i].x;
				g_ly = nd.list[i].y;
				g_depth = d;
				set_score(INF - d);
				return d;
			}

			Node& ch = node[1];
			ch.me = cast_<ui8>(me) ^ 1;
			ch.depth = d - 1;
			ch.ply = 1;
			ch.alpha = -INF;
			ch.beta = -tmpv;

			do_move(nd.list[i].x, nd.list[i].y, cast_<ui8>(me));

			i64 v = -negamax(ch);
			if (v > tmpv) { tmpv = v; tmpi = i; }

			undo_move(nd.list[i].x, nd.list[i].y, cast_<ui8>(me));
		}

		if (!ai::intime()) { break; }

		std::swap(nd.list[0], nd.list[tmpi]);
		tt_store(TTEntry{ g_key, tmpv, d, nd.list[0].x, nd.list[0].y, TT_EXACT });

		g_depth = d;
		set_score(tmpv);
	}

	g_lx = nd.list[0].x;
	g_ly = nd.list[0].y;
	return g_depth;
}

int gomoku_last_x() { return g_lx; }
int gomoku_last_y() { return g_ly; }
int gomoku_last_depth() { return g_depth; }
int gomoku_score_lo() { return g_score_lo; }
int gomoku_score_hi() { return g_score_hi; }

// 落子后判胜
int gomoku_win(int x, int y, int me)
{
	return check_win(cast_<i16>(x), cast_<i16>(y), cast_<ui8>(me)) ? 1 : 0;
}

// 棋盘上已落子数（用于判和）
int gomoku_stone_count()
{
	int n = 0;
	for (i16 y = 0; y < SIZE; ++y)
		for (i16 x = 0; x < SIZE; ++x)
			if (bit_at(x, y) != 2) { ++n; }
	return n;
}

}	// extern "C"
