#ifdef _WIN32
extern "C" void  gomoku_make_dpi_aware();
extern "C" float gomoku_dpi_scale();
#endif

#include <cstring>

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "engine/ai.hpp"
#include "engine/AI_DEF.hpp"
#include "engine/AI_GLOBAL.hpp"
#include "ui/UI_DEF.hpp"
#include "ui/UI_GLOBAL.hpp"
#include "ui/UI_TYPE.hpp"
#include "ui/event.hpp"
#include "ui/gui.hpp"
#include "ui/icon.hpp"
#include "ui/font.hpp"

#ifdef GOMOKU_SINGLE_FILE
extern "C" void gomoku_load_embedded_font();   // 单文件版, 从 exe 资源取字体
#endif

static ui8 step_x[SIZE * SIZE] = { 0 };
static ui8 step_y[SIZE * SIZE] = { 0 };
static ui8 step_count = 0;
static ui8 me = 0;              // 0 黑 , 1 白 , 2 空
static ui8 winner = 0;          // 0 没结束, 1 黑, 2 白, 3 平


// 落一手
static void play(i16 x, i16 y)
{
	bit_put(x, y, me);
	step_x[step_count] = cast_<ui8>(x);
	step_y[step_count] = cast_<ui8>(y);
	g_last_x = x;
	g_last_y = y;
	++step_count;
	g_step_count = step_count;

	if (check_win(x, y, me)) { winner = me + 1; }
	if (step_count >= SIZE * SIZE) { winner = 3; }
	me ^= 1;
	g_turn_side = me;
}


int main()
{
#ifdef _WIN32
	gomoku_make_dpi_aware();
	// 125% 缩放下 html 的 602 CSS px 是 752 物理 px；exe 也按系统 DPI 放大，
	// 之后视图再把物理像素除回 CSS 逻辑像素，字号和间距就不会显得比 html 小。
	f32 dpi_scale = gomoku_dpi_scale();
	if (dpi_scale < 1.f) { dpi_scale = 1.f; }
	if (dpi_scale > 3.f) { dpi_scale = 3.f; }
#else
	cf32 dpi_scale = 1.f;
#endif

	ui::g_dpi = dpi_scale;
	ui::g_window = ui::get_window(dpi_scale);

	// 视图 1 单位 = 1 像素; 顺带算一遍初始版面
	ui::resize(ui::g_window.getSize());
	ui::apply_icon();

	// 居中
	{
		const Vec2u screen = sf::VideoMode::getDesktopMode().size;
		const Vec2u size = ui::g_window.getSize();
		ci32 x = (cast_<i32>(screen.x) - cast_<i32>(size.x)) / 2;
		ci32 y = (cast_<i32>(screen.y) - cast_<i32>(size.y)) / 2;
		ui::g_window.setPosition(Vec2i(x < 0 ? 0 : x, y < 0 ? 0 : y));
	}

#ifdef GOMOKU_SINGLE_FILE
	gomoku_load_embedded_font();
#endif
	ui::load_font();

	while (ui::g_window.isOpen())
	{
		for (;;)
		{
			ui::Event ev = ui::poll_ui();

			if (ev.type == ui::EventType::None) { break; }
			if (ev.type == ui::EventType::Close) { ui::g_window.close(); break; }

			if (ev.type == ui::EventType::Place && !winner)
			{
				if (ev.x >= 0 && ev.x < SIZE && ev.y >= 0 && ev.y < SIZE && bit_at(ev.x, ev.y) == 2)
				{
					play(ev.x, ev.y);
				}
			}

			if (ev.type == ui::EventType::Reset)
			{
				memset(board, 0, sizeof(board));
				memset(step_x, 0, sizeof(step_x));
				memset(step_y, 0, sizeof(step_y));
				step_count = me = winner = 0;
				g_turn_side = 0;
				g_step_count = 0;
				g_last_x = g_last_y = -1;
				ai::g_last_depth = 0;
				ai::g_last_score = 0;
			}

			if (ev.type == ui::EventType::Undo && step_count > 0)
			{
				--step_count;
				bit_del(step_x[step_count], step_y[step_count]);
				g_last_x = step_count > 0 ? cast_<i16>(step_x[step_count - 1]) : -1;
				g_last_y = step_count > 0 ? cast_<i16>(step_y[step_count - 1]) : -1;
				me ^= 1;
				winner = 0;
				g_step_count = step_count;
				g_turn_side = me;
			}

			if (ev.type == ui::EventType::AI && !winner)
			{
				Move mv = ai::AI(me);
				play(mv.x, mv.y);
			}
		}

		ui::draw_screen();

		ui::Event hover = ui::poll_hover();
		if (!winner && hover.type == ui::EventType::Hover && bit_at(hover.x, hover.y) == 2)
		{
			ui::draw_hover_stone(hover.x, hover.y, me);
		}

		if (winner)
		{
			ui::draw_text(winner == 3 ? "平局" : (winner == 1 ? "黑棋胜" : "白棋胜"));
		}

		ui::g_window.display();
	}

	return 0;
}
