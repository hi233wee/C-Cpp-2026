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

	// 当前版面，窗口尺寸一变就重算
	inline Layout g_lay = def::make_layout(def::WINDOW_W, def::WINDOW_H);


	// 窗口尺寸变化：视图与 1 像素对应 1 单位，同时重算版面
	inline void resize(Vec2u size)
	{
		cf32 w = size.x > 0 ? cast_<f32>(size.x) : 1.f;
		cf32 h = size.y > 0 ? cast_<f32>(size.y) : 1.f;

		g_window.setView(sf::View(RectF({ 0.f, 0.f }, { w, h })));
		g_lay = def::make_layout(w, h);
	}
}
