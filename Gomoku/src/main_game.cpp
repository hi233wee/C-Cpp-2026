#include <cstring>

#include "core/TYPE.hpp"
#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "engine/AI_OPEN.hpp"
// 取消下一行注释开启字体内嵌版 (先跑 tools/asset/make_font_header.cpp 生成 src/ui/font_data.hpp)
#include "ui/FONT_EMBED.hpp"
#include "ui/UI_OPEN.hpp"


namespace _app_
{

// 落一手
static void play(i16 x, i16 y)
{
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
}


static void reset()
{
	memset(board, 0, sizeof(board));
	memset(step_x, 0, sizeof(step_x));
	memset(step_y, 0, sizeof(step_y));

	step_count = me = winner = 0;
	g_step_count = 0;
	g_turn_side = 0;
	g_last_x = g_last_y = -1;

	ai_reset_stats();
}


static void undo()
{
	if (step_count == 0) { return; }

	--step_count;
	bit_del(step_x[step_count], step_y[step_count]);
	me ^= 1;
	winner = 0;
	g_step_count = step_count;
	g_turn_side = me;

	g_last_x = step_count > 0 ? cast_<i16>(step_x[step_count - 1]) : -1;
	g_last_y = step_count > 0 ? cast_<i16>(step_y[step_count - 1]) : -1;
	g_last_depth = 0;
	g_last_score = 0;
	g_last_ms = 0;
}


static i32 run()
{
	init();

	while (window_open())
	{
		for (;;)
		{
			Event ev = poll();

			if (ev.type == EventType::None) { break; }
			if (ev.type == EventType::Close) { close(); return 0; }

			if (ev.type == EventType::Place && !winner)
			{
				if (ev.x >= 0 && ev.x < SIZE && ev.y >= 0 && ev.y < SIZE
					&& bit_at(ev.x, ev.y) == 2)
				{
					play(ev.x, ev.y);
				}
			}

			if (ev.type == EventType::Reset) { reset(); }

			if (ev.type == EventType::Undo) { undo(); }

			if (ev.type == EventType::AI && !winner)
			{
				_ui_::g_ai_busy = true;
				draw();			// 先画「AI 思考中…」
				present();

				Move mv = ai_think(me);
				_ui_::g_ai_busy = false;

				if (mv.x >= 0) { play(mv.x, mv.y); }
				discard_events();
			}
		}

		draw();

		Event h = hover();
		if (!winner && h.type == EventType::Hover && bit_at(h.x, h.y) == 2)
		{
			draw_hover(h.x, h.y, me);
		}

		if (winner) { draw_result(winner); }

		present();
	}

	return 0;
}

}	// namespace _app_


int main()	// main() 必须放全局命名空间里
{
	return _app_::run();
}
