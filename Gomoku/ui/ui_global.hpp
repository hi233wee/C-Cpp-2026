#pragma once

#include "ui/ui_def.hpp"
#include "ui/ui_type.hpp"

#include <SFML/Graphics.hpp>


// UI 运行期状态, 窗口 / 字体 / 版面 / 交互
namespace ui
{
	inline Window g_window;		// 唯一的窗口
	inline Font   g_font;		// 唯一的字体
	inline bool   g_drag = false;	// 滑条是否正在拖
	inline bool   g_ai_busy = false;	// AI 同步思考中，底部提示切到「思考中」

	// 缩放, sf 不会随 dpi 缩放, 要自己算
	inline f32 g_dpi = 1.f;

	// 当前版面
	inline Layout g_lay = make_layout(WINDOW_W, WINDOW_H);


	// 窗口尺寸变化：把物理像素换算成 CSS 逻辑像素，视图与版面用同一套逻辑单位
	inline void resize(Vec2u size)
	{
		f32 d = g_dpi > 0.f ? g_dpi : 1.f;
		cf32 w = size.x > 0 ? cast_<f32>(size.x) / d : 1.f;
		cf32 h = size.y > 0 ? cast_<f32>(size.y) / d : 1.f;

		g_window.setView(sf::View(RectF({ 0.f, 0.f }, { w, h })));
		g_lay = make_layout(w, h);
	}
}
