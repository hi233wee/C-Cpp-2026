#pragma once

#include "core/DEF.hpp"
#include "core/TYPE.hpp"
#include "ui/ui_def.hpp"
#include "ui/ui_global.hpp"
#include "ui/ui_type.hpp"
#include "ui/ui.hpp"

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>


namespace ui
{
// 由横坐标反算思考时间
inline void set_think_from_x(cf32 x)
{
	Layout const& L = g_lay;

	f32 t = (x - L.slider_x0) / (L.slider_x1 - L.slider_x0);
		t = std::clamp(t, 0.f, 1.f);

	ui32 v = cast_<ui32>(cast_<f32>(THINK_MIN) + t * cast_<f32>(THINK_MAX - THINK_MIN));
		 v = cast_<ui32>(((v + THINK_STEP / 2) / THINK_STEP) * THINK_STEP);

	if (v < THINK_MIN) { v = THINK_MIN; }
	if (v > THINK_MAX) { v = THINK_MAX; }
	g_think_ms = v;
}


// 访问交互事件
inline Event poll_ui()
{
	while (auto event = g_window.pollEvent())
	{
		if (event->is<sf::Event::Closed>())
		{
			return { EventType::Close };
		}

		// 拖边缩放：视图和版面一起重算
		if (auto* resized = event->getIf<sf::Event::Resized>())
		{
			resize(resized->size);
			continue;
		}

		if (auto* moved = event->getIf<sf::Event::MouseMoved>())
		{
			if (g_drag) { set_think_from_x(g_window.mapPixelToCoords(moved->position).x); }
			continue;
		}

		if (auto* released = event->getIf<sf::Event::MouseButtonReleased>())
		{
			if (released->button == sf::Mouse::Button::Left) { g_drag = false; }
			continue;
		}

		auto* mouse = event->getIf<sf::Event::MouseButtonPressed>();
		if (!mouse || mouse->button != sf::Mouse::Button::Left) { continue; }

		Layout const& L = g_lay;
		Vec2f const p = g_window.mapPixelToCoords(mouse->position);

		// 右侧面板 (竖版时在棋盘下方)
		if (p.x >= L.panel_x && p.x <= L.panel_x + L.panel
			&& p.y >= L.panel_y && p.y <= L.panel_y + L.panel_h)
		{
			// 滑条, 上下左右各留 hit 范围, 方便点
			if (std::abs(p.y - L.slider_y * L.kr) <= L.slider_hit
				&& p.x >= L.slider_x0 - L.slider_hit * L.kr
				&& p.x <= L.slider_x1 + L.slider_hit * L.kr)
			{
				g_drag = true;
				set_think_from_x(p.x);
				continue;
			}

			if (button_rect(2).contains(p)) { return { EventType::AI }; }
			if (button_rect(0).contains(p)) { return { EventType::Undo }; }
			if (button_rect(1).contains(p)) { return { EventType::Reset }; }
			continue;
		}

		// 棋盘
		i16 gx = cast_<i16>(std::round((p.x - L.board_x - L.offset) / cast_<f64>(L.cell)));
		i16 gy = cast_<i16>(std::round((p.y - L.board_y - L.offset) / cast_<f64>(L.cell)));
		return { EventType::Place, gx, gy };
	}

	return {};
}


// 访问悬停位置
inline Event poll_hover()
{
	Layout const& L = g_lay;

	Vec2f const world = g_window.mapPixelToCoords(sf::Mouse::getPosition(g_window));
	i16 gx = cast_<i16>(std::round((world.x - L.board_x - L.offset) / cast_<f64>(L.cell)));
	i16 gy = cast_<i16>(std::round((world.y - L.board_y - L.offset) / cast_<f64>(L.cell)));

	if (gx < 0 || gx >= SIZE || gy < 0 || gy >= SIZE) { return {}; }
	return { EventType::Hover, gx, gy };
}

}	// namespace ui
