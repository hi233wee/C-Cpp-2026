#pragma once

#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "engine/ai_def.hpp"
#include "engine/ai_global.hpp"
#include "engine/board_score.hpp"
#include "engine/hash.hpp"

#include <algorithm>

// 本文件是 AI 内部实现, 下面用的棋型 / 缓存直接摊开
using namespace ai::def;


// 撤销用的旧值快照
struct UndoRec
{
	ui16 place = 0;
	ui8  d = 0;
	ui8  kind = 0;	// 0 黑 , 1 白 , 2/3 空
	Level lv = LV_NONE;
	i64  v = 0;
};

constexpr ui16 UNDO_MAX   = ai::def::MAX_DEPTH * 64;	// 4 向 8 点 2 色
constexpr ui8  UNDO_DEPTH = ai::def::MAX_DEPTH + 7;

static UndoRec undo_stack[UNDO_MAX];
static ui16    undo_top = 0;
static ui16    undo_base[UNDO_DEPTH];		// 每层 do_move 前的栈顶
static ui8     undo_depth = 0;


// 试下
inline void do_move(i16 x, i16 y, ui8 me)
{
	undo_base[undo_depth++] = undo_top;

	for (ui8 d = 0; d < 4; ++d)
	{
		i16 lo = -4, hi = 4;
		line_span(lo, hi, x, y, g_dirs[d][0], g_dirs[d][1]);

		for (i16 p = lo; p <= hi; ++p)
		{
			if (p == 0) { continue; }		// 这是空点, 没动过, 不用管

			i16 nx = x + g_dirs[d][0] * p, ny = y + g_dirs[d][1] * p;
			ui16 place = cast_<ui16>(ny * SIZE + nx);

			switch (bit_at(nx, ny))
			{
			case 0:
				undo_stack[undo_top++] = { place, d, 0, point_levels[place][d], point_val[place] };
				break;
			case 1:
				undo_stack[undo_top++] = { place, d, 1, point_levels[place][d], point_val[place] };
				break;
			case 2:
				undo_stack[undo_top++] = { place, d, 2, empty_levels[0][place][d], empty_val[0][place] };
				undo_stack[undo_top++] = { place, d, 3, empty_levels[1][place][d], empty_val[1][place] };
				break;
			}
		}
	}

	bit_put(x, y, me);
	g_key ^= g_z.v[me][y * SIZE + x];

	update_point(x, y);
}


// 撤销
inline void undo_move(i16 x, i16 y, ui8 me)
{
	ui16 place0 = cast_<ui16>(y * SIZE + x);

	board_val[me] -= point_val[place0];
	point_val[place0] = 0;
	for (ui8 d = 0; d < 4; ++d) { point_levels[place0][d] = LV_NONE; }

	bit_del(x, y);
	g_key ^= g_z.v[me][y * SIZE + x];

	ui16 base = undo_base[--undo_depth];

	while (undo_top > base)
	{
		--undo_top;
		const UndoRec& r = undo_stack[undo_top];

		switch (r.kind)
		{
		case 0:
			board_val[0] += r.v - point_val[r.place];
			point_val[r.place] = r.v;
			point_levels[r.place][r.d] = r.lv;
			break;
		case 1:
			board_val[1] += r.v - point_val[r.place];
			point_val[r.place] = r.v;
			point_levels[r.place][r.d] = r.lv;
			break;
		case 2:
			empty_val[0][r.place] = r.v;
			empty_levels[0][r.place][r.d] = r.lv;
			break;
		case 3:
			empty_val[1][r.place] = r.v;
			empty_levels[1][r.place][r.d] = r.lv;
			break;
		}
	}
}
