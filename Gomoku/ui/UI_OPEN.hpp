#pragma once

// 主程序唯一能看到的 UI 接口。
// 窗口、DPI、字体、图标、事件、绘制都收在这里；main_game.cpp 不再出现任何 #ifdef。

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "ui/ui.hpp"
#include "ui/event.hpp"
#include "ui/font.hpp"
#include "ui/icon.hpp"

#include <SFML/Graphics.hpp>


#ifdef _WIN32
extern "C" void  gomoku_make_dpi_aware();
extern "C" float gomoku_dpi_scale();
#endif

#ifdef GOMOKU_SINGLE_FILE
extern "C" void gomoku_load_embedded_font();
#endif


namespace app
{

inline void init()
{
	f32 dpi_scale = 1.f;

#ifdef _WIN32
	gomoku_make_dpi_aware();
	dpi_scale = gomoku_dpi_scale();
	if (dpi_scale < 1.f) { dpi_scale = 1.f; }
	if (dpi_scale > 3.f) { dpi_scale = 3.f; }
#endif

	ui::g_dpi = dpi_scale;
	ui::g_window = ui::get_window(dpi_scale);

	ui::resize(ui::g_window.getSize());
	ui::apply_icon();

	// 居中
	const Vec2u screen = sf::VideoMode::getDesktopMode().size;
	const Vec2u size = ui::g_window.getSize();
	ci32 x = (cast_<i32>(screen.x) - cast_<i32>(size.x)) / 2;
	ci32 y = (cast_<i32>(screen.y) - cast_<i32>(size.y)) / 2;
	ui::g_window.setPosition(Vec2i(x < 0 ? 0 : x, y < 0 ? 0 : y));

#ifdef GOMOKU_SINGLE_FILE
	gomoku_load_embedded_font();
#endif
	ui::load_font();
}


inline bool window_open()
{
	return ui::g_window.isOpen();
}

inline void close()
{
	ui::g_window.close();
}

inline Event poll()
{
	return ui::poll_ui();
}

inline Event hover()
{
	return ui::poll_hover();
}

inline void draw()
{
	ui::draw_screen();
}

inline void draw_hover(i16 x, i16 y, ui8 color)
{
	ui::draw_hover_stone(x, y, color);
}

inline void draw_result(ui8 winner)
{
	ui::draw_text(winner == 3 ? "平局" : (winner == 1 ? "黑棋胜" : "白棋胜"));
}

inline void present()
{
	ui::g_window.display();
}

}	// namespace app
