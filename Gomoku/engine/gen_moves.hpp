#pragma once

#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "engine/ai_def.hpp"
#include "engine/ai_global.hpp"
#include "engine/point_score.hpp"

#include <algorithm>
#include <bit>

// 本文件是 AI 内部实现, 下面用的棋型 / 缓存直接摊开
using namespace ai;


// 五格模版 (贴边截断)
struct Mask5Table
{
    ui64 v[SIZE] = {};

    constexpr Mask5Table()
    {
        for (i16 x = 0; x < SIZE; ++x)
            for (i16 i = (x > 1 ? x - 2 : 0); i <= (x < SIZE - 2 ? x + 2 : SIZE - 1); ++i)
                v[x] |= (1ull << i);
    }
};
inline constexpr Mask5Table g_mask5;


// 生成候选位图
inline void gen_cand(ui64(&cand)[SIZE])
{
	for (i16 y = 0; y < SIZE; ++y)	// 有子的地方把五格模版铺进上下五行
	{
		ui64 occ = board[0][y] | board[1][y];

		while (occ)
		{
			i16 x = cast_<i16>(std::countr_zero(occ));
			occ &= occ - 1;

			ui64 m = g_mask5.v[x];

			for (i16 yy = (y > 2 ? y - 2 : 0); yy <= (y < SIZE - 3 ? y + 2 : SIZE - 1); ++yy)
			{
				cand[yy] |= m;
			}
		}
	}
}	// 可以在 do_move 那不撤销更新


// 候选点生成
inline i16 gen_moves(ui8 me, cui16 limit, Move (&out)[SIZE * SIZE])
{
	if (limit <= 0 && ai::g_score_keep_pct == 0) { return 0; }

	ui64 cand[SIZE] = {};
	static i64 score[SIZE * SIZE];		// top-limit 用
	static i64 all_score[SIZE * SIZE];	// 先存全部候选分
	static Move pts[SIZE * SIZE];		// 对应的点

	gen_cand(cand);

	i16 n = 0;
	i64 best = 0;

	for (i16 y = 0; y < SIZE; ++y)
	{
		ui64 bits = cand[y] & ~(board[0][y] | board[1][y]);	// 只留空格

		while (bits)
		{
			i16 x = cast_<i16>(std::countr_zero(bits));
			bits &= bits - 1;

			i64 mine = empty_val[me][y * SIZE + x];
			i64 opp  = empty_val[me ^ 1][y * SIZE + x];

			i64 s;
			if (mine >= S_5) { s = S_5 << 7; }	// 防止去堵 4
			else if (opp <= S_5 && mine >= S_O4) { s = S_O4 << 7; }
			else { s = cast_<i64>(cast_<f64>(mine) * ai::MINE_W + cast_<f64>(opp) * ai::OPP_W); }

			pts[n] = { x, y };
			all_score[n] = s;
			++n;
			if (s > best) { best = s; }
		}
	}

	if (n == 0)
	{
		i16 cx = SIZE / 2, cy = SIZE / 2;
		if (bit_at(cx, cy) == 2)	// 空盘:下天元
		{
			out[0].x = cx;
			out[0].y = cy;
			return 1;
		}
		return 0;
	}

	// 分数比例模式：不看 limit，只保留最高分 pct% 以上的点
	if (ai::g_score_keep_pct > 0 && best > 0)
	{
		const i64 bar = best * ai::g_score_keep_pct;
		i16 w = 0;
		for (i16 i = 0; i < n; ++i)
		{
			if (all_score[i] * 100 < bar) { continue; }
			score[w] = all_score[i];
			out[w]   = pts[i];
			++w;
		}
		// 按分数降序，同分保持扫描顺序
		for (i16 i = 1; i < w; ++i)
		{
			const i64 s = score[i];
			const Move m = out[i];
			i16 j = i;
			for (; j > 0 && score[j - 1] < s; --j)
			{
				score[j] = score[j - 1];
				out[j]   = out[j - 1];
			}
			score[j] = s;
			out[j]   = m;
		}
		return w;
	}

	// 原来的 top-limit 路径
	if (limit <= 0) { return 0; }
	i16 m = 0;
	for (i16 i = 0; i < n; ++i)
	{
		const i64 s = all_score[i];
		if (m == limit && s <= score[limit - 1]) { continue; }

		i16 pos = m;
		if (m < limit) { ++m; }
		else { pos = cast_<i16>(limit - 1); }

		for (; pos > 0 && score[pos - 1] < s; --pos)
		{
			score[pos] = score[pos - 1];
			out[pos]   = out[pos - 1];
		}
		score[pos] = s;
		out[pos]   = pts[i];
	}
	return m;
}
