#pragma once

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "ui/ui_def.hpp"
#include "ui/ui_global.hpp"
#include "ui/ui_type.hpp"
#include "ui/ui.hpp"

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>


namespace _ui_
{
// 由横坐标反算思考时间
inline void set_think_from_x(cf32 x)
{
	Layout const& L = g_lay;

	// 圆钮边缘顶到轨道边缘就到头了
	cf32 x0 = L.slider_x0;
	cf32 x1 = L.slider_x1;
	f32 t = (std::clamp(x, x0, x1) - x0) / (x1 - x0);
	t = std::clamp(t, 0.f, 1.f);

	// 140 个刻度等分轨道
	ui16 tick = cast_<ui16>(t * cast_<f32>(THINK_TICK_MAX) + 0.5f);
	tick = std::min(tick, THINK_TICK_MAX);
	g_think_ms = think_from_tick(tick);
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

		// 拖边缩放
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
		if (p.x >= L.panel_x && p.x <= L.panel_x + L.panel_w
			&& p.y >= L.panel_y && p.y <= L.panel_y + L.panel_h)
		{
			// 滑条, 上下左右各留 hit 范围, 方便点
			if (std::abs(p.y - L.slider_cy) <= L.slider_hit
				&& p.x >= L.track_x0 - L.slider_hit
				&& p.x <= L.track_x1 + L.slider_hit)
			{
				g_drag = true;
				set_think_from_x(p.x);
				continue;
			}

			if (button_rect(BTN_AI).contains(p)) { return { EventType::AI }; }
			if (button_rect(BTN_UNDO).contains(p)) { return { EventType::Undo }; }
			if (button_rect(BTN_RESET).contains(p)) { return { EventType::Reset }; }
			continue;
		}

		// 棋盘 (极窄窗里棋盘被压成 0, 此时不判落子, 防止 0/0)
		if (L.board_cell <= 0.f) { continue; }

		i16 gx = cast_<i16>(std::round((p.x - L.board_x - L.board_offset) / cast_<f64>(L.board_cell)));
		i16 gy = cast_<i16>(std::round((p.y - L.board_y - L.board_offset) / cast_<f64>(L.board_cell)));
		return { EventType::Place, gx, gy };
	}

	return {};
}


// 访问悬停位置
inline Event poll_hover()
{
	Layout const& L = g_lay;

	if (L.board_cell <= 0.f) { return {}; }	// 极窄窗棋盘为 0, 不判悬停

	Vec2f const world = g_window.mapPixelToCoords(sf::Mouse::getPosition(g_window));
	i16 gx = cast_<i16>(std::round((world.x - L.board_x - L.board_offset) / cast_<f64>(L.board_cell)));
	i16 gy = cast_<i16>(std::round((world.y - L.board_y - L.board_offset) / cast_<f64>(L.board_cell)));

	if (gx < 0 || gx >= SIZE || gy < 0 || gy >= SIZE) { return {}; }
	return { EventType::Hover, gx, gy };
}

}	// namespace _ui_
