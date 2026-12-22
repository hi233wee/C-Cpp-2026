#pragma once

#include "core/TYPE.hpp"
#include "ui/ui_def.hpp"
#include "ui/layout.hpp"
#include "ui/ui_type.hpp"

#include <SFML/Graphics.hpp>


// UI 运行期状态, 窗口 / 字体 / 版面 / 交互
namespace _ui_
{
	inline Window g_window;		// 唯一的窗口
	inline Font   g_font;		// 唯一的字体
	inline bool   g_drag = false;	// 滑条是否正在拖
	inline bool   g_ai_busy = false;	// AI 思考中

	// 缩放, 建窗口用逻辑像素 (需要自己计算) , 显示出来用物理像素 (系统自动缩放)
	inline Vec2f g_dpi = { 1.f, 1.f };

	inline Vec2f pixel_ratio_xy()
	{
		return Vec2f(g_dpi.x > 0.f ? g_dpi.x : 1.f, g_dpi.y > 0.f ? g_dpi.y : 1.f);
	}

	// 当前版面
	inline Layout g_lay = make_layout(WINDOW_W, WINDOW_H);


	// 窗口尺寸变化, 传进来物理像素, 换算成逻辑像素
	inline void resize(Vec2u size)
	{
		Vec2f d = pixel_ratio_xy();
		cf32 w = size.x > 0 ? cast_<f32>(size.x) / d.x : 1.f;
		cf32 h = size.y > 0 ? cast_<f32>(size.y) / d.y : 1.f;

		g_window.setView(sf::View(RectF({ 0.f, 0.f }, { w, h })));
		g_lay = make_layout(w, h);
	}
}
