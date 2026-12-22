#pragma once

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "engine/ai_def.hpp"
#include "engine/ai_global.hpp"
#include "engine/point_score.hpp"

#include <bit>


namespace _ai_
{

struct MoveMsg
{
	i16 n = 0;
	bool win = false;
	bool lose = false;
};

// 生成候选位图
inline void gen_cand(ui64(&cand)[SIZE])
{
	static ui64 LOW = (1ull << SIZE) - 1;
	for (i16 y = 0; y < SIZE; ++y)	// 生成一行掩码铺上去
	{
		ui64 occ = board[0][y] | board[1][y];
		if (!occ) { continue; }
		ui64 m = (occ | (occ << 1) | (occ << 2) | (occ >> 1) | (occ >> 2)) & LOW;
		i16 y0 = (y > 2) ? (y - 2) : 0;
		i16 y1 = (y < SIZE - 3) ? (y + 2) : (SIZE - 1);
		for (i16 yy = y0; yy <= y1; ++yy) { cand[yy] |= m; }
	}
}	// 可以试试在 do_move 那不撤销更新


// 候选点生成
inline MoveMsg gen_moves(ui8 me, cui16 limit, Move (&out)[SIZE * SIZE])
{
	if (limit <= 0) { return { 0, false, false }; }

	ui64 cand[SIZE] = {};
	static i64 score[SIZE * SIZE];

	gen_cand(cand);

	i16 n = 0;
	ui8 opp5 = 0;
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
				out[0] = { x, y };
				return { 1, true, false };
			}
			else if (opp >= S_5)
			{
				++opp5;
				n = 0;
				win4 = false;
				out[0] = { x, y };
			}
			else if (opp5 || win4) { continue; }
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
			out[pos] = { x, y };
		}
	}

	if (opp5 >= 2) { return { 1, false, true}; }
	if (win4) { return { 1, true, false }; }

	if (n == 0)
	{
		i16 cx = SIZE / 2, cy = SIZE / 2;
		if (bit_at(cx, cy) == 2)	// 空盘: 下天元
		{
			out[0] = { cx, cy };
			return { 1, false, false };
		}
		return { 0, false, false };
	}
	return { n, false, false };
}

}	// namespace _ai_
// 还可以试: 智能判断留多少, 可以每层留固定比例, 再加根据搜索层数留比例
// 虽然觉得也是负优化
