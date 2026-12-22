// 性能诊断 CLI: 每行 "n x1 y1 ...", 输出 "x y depth score ms nodes gen qs"
#include "core/TYPE.hpp"
#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "engine/AI_OPEN.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>

namespace
{

void hard_reset()
{
	std::memset(board, 0, sizeof(board));
	std::memset(step_x, 0, sizeof(step_x));
	std::memset(step_y, 0, sizeof(step_y));
	step_count = me = winner = 0;
	g_step_count = 0;
	g_turn_side = 0;
	g_last_x = g_last_y = -1;
	std::memset(_ai_::point_val, 0, sizeof(_ai_::point_val));
	std::memset(_ai_::point_levels, 0, sizeof(_ai_::point_levels));
	std::memset(_ai_::empty_val, 0, sizeof(_ai_::empty_val));
	std::memset(_ai_::empty_levels, 0, sizeof(_ai_::empty_levels));
	_ai_::board_val[0] = _ai_::board_val[1] = _ai_::board_val[2] = 0;
	_ai_::g_key = 0;
	_ai_::undo_top = 0;
	_ai_::undo_depth = 0;
	_ai_::tt_clear();
	_app_::ai_reset_stats();
}

bool play(i16 x, i16 y)
{
	if (x < 0 || x >= SIZE || y < 0 || y >= SIZE || bit_at(x, y) != 2) { return false; }
	bit_put(x, y, me);
	step_x[step_count] = cast_<ui8>(x);
	step_y[step_count] = cast_<ui8>(y);
	++step_count;
	g_step_count = step_count;
	g_last_x = x;
	g_last_y = y;
	if (check_win(x, y, me)) { winner = me + 1; }
	if (step_count >= SIZE * SIZE) { winner = 3; }
	me ^= 1;
	g_turn_side = me;
	return true;
}

}	// namespace

int main(int argc, char** argv)
{
	ui8 max_depth = argc > 1 ? cast_<ui8>(std::atoi(argv[1])) : _ai_::MAX_DEPTH;
	ui32 budget = argc > 2 ? cast_<ui32>(std::atoi(argv[2])) : 700;
	_ai_::g_perf_max_depth = max_depth;
	g_think_ms = budget;

	std::string line;
	line.reserve(4096);
	while (std::getline(std::cin, line))
	{
		if (line.empty()) continue;
		if (line[0] == 'Q') break;
		int n = 0, pos = 0;
		if (std::sscanf(line.c_str(), "%d%n", &n, &pos) != 1) continue;
		hard_reset();
		_ai_::dbg_nodes = 0;
		_ai_::dbg_gen_nodes = 0;
		_ai_::dbg_qs_nodes = 0;
		const char* p = line.c_str() + pos;
		bool ok = true;
		for (int i = 0; i < n; ++i)
		{
			int x = 0, y = 0, used = 0;
			if (std::sscanf(p, "%d %d%n", &x, &y, &used) != 2) { ok = false; break; }
			p += used;
			if (!play(cast_<i16>(x), cast_<i16>(y))) { ok = false; break; }
		}
		if (!ok) { std::printf("-1 -1 0 0 0 0 0 0\n"); std::fflush(stdout); continue; }
		Move mv = _app_::ai_think(g_turn_side);
		std::printf("%d %d %d %lld %u %llu %llu %llu\n", mv.x, mv.y,
			cast_<int>(g_last_depth), cast_<long long>(g_last_score), g_last_ms,
			static_cast<unsigned long long>(_ai_::dbg_nodes),
			static_cast<unsigned long long>(_ai_::dbg_gen_nodes),
			static_cast<unsigned long long>(_ai_::dbg_qs_nodes));
		std::fflush(stdout);
	}
	return 0;
}
