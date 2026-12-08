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
#include <cstdint>


// 不引 windows.h：它会在全局定义 SIZE / Rectangle，和 core/DEF、ui_type 撞名。
// 只声明这两个 Win10+ API，调用约定按 __stdcall，x86/x64 都链接 user32.lib。
#ifdef _WIN32
extern "C" __declspec(dllimport) int __stdcall SetProcessDpiAwarenessContext(void* ctx);
extern "C" __declspec(dllimport) unsigned int __stdcall GetDpiForSystem();
#endif

#ifdef GOMOKU_SINGLE_FILE
#include "ui/font_data.hpp"	// 由 win/make_font_header.cpp 生成
#endif


namespace app
{

#ifdef _WIN32
inline void make_dpi_aware()
{
	SetProcessDpiAwarenessContext(
		reinterpret_cast<void*>(static_cast<std::intptr_t>(-4)));	// PER_MONITOR_AWARE_V2
}

inline f32 system_dpi_scale()
{
	cui32 dpi = GetDpiForSystem();
	return dpi ? cast_<f32>(dpi) / 96.f : 1.f;
}
#endif


inline void init()
{
	f32 dpi_scale = 1.f;

#ifdef _WIN32
	make_dpi_aware();
	dpi_scale = system_dpi_scale();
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
	ui::g_font_mem = ui::font_data::DATA;
	ui::g_font_mem_size = ui::font_data::SIZE;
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

// AI 思考期间用户可能会乱点，思考完把积压的鼠标事件丢掉，
// 否则下一帧会把这些点击当成新的落子/按钮。关窗和缩放仍然保留。
inline void discard_events()
{
	while (auto event = ui::g_window.pollEvent())
	{
		if (event->is<sf::Event::Closed>()) { ui::g_window.close(); }
		else if (auto* resized = event->getIf<sf::Event::Resized>())
		{
			ui::resize(resized->size);
		}
	}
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
