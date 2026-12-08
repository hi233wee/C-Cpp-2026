#pragma once

#include "ui/UI_DEF.hpp"
#include "ui/UI_TYPE.hpp"

#include <SFML/Graphics.hpp>


// UI 运行期状态：窗口 / 字体 / 版面 / 交互
namespace ui
{
	inline Window g_window;		// 唯一的窗口
	inline Font   g_font;		// 唯一的字体
	inline bool   g_drag = false;	// 滑条是否正在拖

	// 系统缩放（125% 时 = 1.25）。窗口按物理像素创建，版面按 CSS 逻辑像素算，
	// 这样 exe 的 602px 棋盘和 html 的 602px CSS 棋盘在屏幕上一样大。
	inline f32 g_dpi = 1.f;

	// 当前版面，窗口尺寸一变就重算
	inline Layout g_lay = def::make_layout(def::WINDOW_W, def::WINDOW_H);


	// 窗口尺寸变化：把物理像素换算成 CSS 逻辑像素，视图与版面用同一套逻辑单位
	inline void resize(Vec2u size)
	{
		f32 d = g_dpi > 0.f ? g_dpi : 1.f;
		cf32 w = size.x > 0 ? cast_<f32>(size.x) / d : 1.f;
		cf32 h = size.y > 0 ? cast_<f32>(size.y) / d : 1.f;

		g_window.setView(sf::View(RectF({ 0.f, 0.f }, { w, h })));
		g_lay = def::make_layout(w, h);
	}
}
