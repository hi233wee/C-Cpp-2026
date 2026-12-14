#pragma once

#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "engine/ai_def.hpp"
#include "engine/ai_global.hpp"
#include "engine/point_score.hpp"

#include <algorithm>
#include <bit>


namespace ai
{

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
	if (limit <= 0) { return 0; }

	ui64 cand[SIZE] = {};
	static i64 score[SIZE * SIZE];

	gen_cand(cand);

	i16 n = 0;
	bool opp5 = false;
	bool win4 = false;
	bool fight = false;	// 对手能活 4, 我没活 4, 冲或堵才行

	for (i16 y = 0; y < SIZE; ++y)
	{
		ui64 bits = cand[y] & ~(board[0][y] | board[1][y]);	// 只留空格

		while (bits)
		{
			i16 x = cast_<i16>(std::countr_zero(bits));
			bits &= bits - 1;

			i64 mine = empty_val[me][y * SIZE + x];
			i64 opp  = empty_val[me ^ 1][y * SIZE + x];

			if (mine >= S_5)
			{
				out[0].x = x;
				out[0].y = y;
				return 1;
			}
			else if (opp5) { continue; }
			else if (opp >= S_5)
			{
				n = 0;
				opp5 = true;
				out[0].x = x;
				out[0].y = y;
			}
			else if (win4) { continue; }
			else if (mine >= S_O4) { n = 0; win4 = true; }
			else if (fight)
			{
				i16 place = y * SIZE + x;
				if (max_level(empty_levels[me][place]) < LV_S4 &&
					opp < S_S4) { continue; }
			}
			else if (opp >= S_O4)
			{
				fight = true;
				i16 gap = 0;

				for (i16 i = 0; i < n; ++i)
				{
					score[i] = score[i + gap];
					out[i] = out[i + gap];

					i16 place = out[i].y * SIZE + out[i].x;
					if (max_level(empty_levels[me][place]) >= LV_S4 ||
						empty_val[me ^ 1][place] >= S_S4) { continue; }

					++gap;
					--n;
					--i;
				}	// 我相信双活三不多
			}
			
			i64 s = cast_<i64>(cast_<f64>(mine) * MINE_W + cast_<f64>(opp) * OPP_W);

			if (n == limit && s <= score[limit - 1]) { continue; }

			// 大部分 limit 小, 插排快
			i16 pos = n;
			if (n < limit) { ++n; }
			else { pos = cast_<i16>(limit - 1); }

			for (; pos > 0 && score[pos - 1] < s; --pos)
			{
				score[pos] = score[pos - 1];
				out[pos]   = out[pos - 1];
			}
			score[pos] = s;
			out[pos].x = x;
			out[pos].y = y;
		}
	}

	if (n == 0)
	{
		i16 cx = SIZE / 2, cy = SIZE / 2;
		if (bit_at(cx, cy) == 2)	// 空盘: 下天元
		{
			out[0].x = cx;
			out[0].y = cy;
			return 1;
		}
		return 0;
	}
	return n;
}

}	// namespace ai
// 还可以试: 智能判断留多少, 可以每层留固定比例, 再加根据搜索层数留比例
// 虽然觉得也是负优化
