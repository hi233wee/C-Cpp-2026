#pragma once

#include "core/DEF.hpp"
#include "core/TYPE.hpp"
#include "engine/AI_DEF.hpp"
#include "engine/AI_GLOBAL.hpp"
#include "ui/UI_DEF.hpp"
#include "ui/UI_GLOBAL.hpp"
#include "ui/UI_TYPE.hpp"
#include "ui/gui.hpp"

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>


namespace ui
{

using namespace def;


// 用户交互事件
enum class EventType : ui8
{
	None,	// 没有事件
	Close,	// 关窗
	Place,	// 落子
	Reset,	// 重置
	Undo,	// 撤销
	AI,		// 让 AI 走
	Hover	// 鼠标悬停
};

struct Event
{
	EventType type = EventType::None;
	i16 x = 0;
	i16 y = 0;	// 棋盘格坐标
};


// 由横坐标反算思考时间
inline void set_think_from_x(cf32 x)
{
	f32 t = (x - SLIDER_X0) / (SLIDER_X1 - SLIDER_X0);
		t = std::clamp(t, 0.f, 1.f);

	ui16 v = cast_<ui16>(cast_<f32>(THINK_MIN) + t * cast_<f32>(THINK_MAX - THINK_MIN));
		 v = cast_<ui16>(((v + THINK_STEP / 2) / THINK_STEP) * THINK_STEP);

	if (v < THINK_MIN) { v = THINK_MIN; }
	if (v > THINK_MAX) { v = THINK_MAX; }
	ai::g_think_ms = v;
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

		Vec2f const p = g_window.mapPixelToCoords(mouse->position);

		// 右侧面板
		if (p.x >= SIDE)
		{
			// 滑条, 上下各留 SLIDER_HIT, 方便点
			if (std::abs(p.y - SLIDER_Y) <= SLIDER_HIT
				&& p.x >= SLIDER_X0 - 6.f && p.x <= SLIDER_X1 + 6.f)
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
		i16 gx = cast_<i16>(std::round((p.x - OFFSET) / cast_<f64>(CELL)));
		i16 gy = cast_<i16>(std::round((p.y - OFFSET) / cast_<f64>(CELL)));
		return { EventType::Place, gx, gy };
	}

	return {};
}


// 访问悬停位置
inline Event poll_hover()
{
	Vec2f const world = g_window.mapPixelToCoords(sf::Mouse::getPosition(g_window));
	i16 gx = cast_<i16>(std::round((world.x - OFFSET) / cast_<f64>(CELL)));
	i16 gy = cast_<i16>(std::round((world.y - OFFSET) / cast_<f64>(CELL)));

	if (gx < 0 || gx >= SIZE || gy < 0 || gy >= SIZE) { return {}; }
	return { EventType::Hover, gx, gy };
}

}	// namespace ui
