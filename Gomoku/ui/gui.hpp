#pragma once

// 纯画图原语：只认窗口、位置、大小、颜色，不认版面、不认对局状态。
// ui/ui.hpp 负责算好这些参数再调用这里。

#include "core/TYPE.hpp"
#include "ui/ui_type.hpp"

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>


namespace gui
{

inline constexpr Color NO_EDGE(0, 0, 0, 0);


inline void clear(Window& w, Color c)
{
	w.clear(c);
}


inline void line(Window& w, Vec2f a, Vec2f b, Color c)
{
	Vertex v[] = { Vertex(a, c), Vertex(b, c) };
	w.draw(v, 2, sf::PrimitiveType::Lines);
}


// 圆角矩形：SFML 3.1 没有 RoundedRectangleShape，用凸多边形拼
inline Convex rounded_box(Vec2f size, f32 radius, Color fill, Color edge, f32 edge_w)
{
	f32 r = std::clamp(radius, 0.f, std::min(size.x, size.y) / 2.f);
	constexpr ui8 SEG = 6;

	Convex box;
	box.setPointCount(4 * SEG);

	cf32 corners[4][2] = {
		{ size.x - r,        r },
		{ size.x - r, size.y - r },
		{        r, size.y - r },
		{        r,        r }
	};

	for (ui8 i = 0; i < 4; ++i)
		for (ui8 j = 0; j < SEG; ++j)
		{
			cf32 a = (cast_<f32>(i) + cast_<f32>(j) / cast_<f32>(SEG))
				* 3.14159265f / 2.f - 3.14159265f / 2.f;
			box.setPoint(cast_<ui32>(i) * SEG + j,
				Vec2f(corners[i][0] + r * std::cos(a), corners[i][1] + r * std::sin(a)));
		}

	box.setFillColor(fill);
	if (edge_w > 0.f)
	{
		box.setOutlineColor(edge);
		box.setOutlineThickness(edge_w);
	}
	return box;
}


inline void rect(Window& w, RectF r, Color fill,
	f32 radius = 0.f, Color edge = NO_EDGE, f32 edge_w = 0.f)
{
	if (radius <= 0.f)
	{
		sf::RectangleShape box(r.size);
		box.setPosition(r.position);
		box.setFillColor(fill);
		if (edge_w > 0.f)
		{
			box.setOutlineColor(edge);
			box.setOutlineThickness(edge_w);
		}
		w.draw(box);
		return;
	}

	Convex box = rounded_box(r.size, radius, fill, edge, edge_w);
	box.setPosition(r.position);
	w.draw(box);
}


inline void circle(Window& w, Vec2f center, f32 r, Color fill,
	Color edge = NO_EDGE, f32 edge_w = 0.f)
{
	Circle dot(r);
	dot.setOrigin(Vec2f(r, r));
	dot.setPosition(center);
	dot.setFillColor(fill);
	if (edge_w > 0.f)
	{
		dot.setOutlineColor(edge);
		dot.setOutlineThickness(edge_w);
	}
	w.draw(dot);
}


inline void sprite(Window& w, Texture const& tex, Vec2f pos, Vec2f size)
{
	f32 n = cast_<f32>(tex.getSize().x);
	if (n <= 0.f) { return; }

	Sprite s(tex);
	s.setScale(Vec2f(size.x / n, size.y / n));
	s.setPosition(pos);
	w.draw(s);
}


inline Vec2f text_size(Font& f, const String& s, ui16 size)
{
	Text t(f);
	t.setString(s);
	t.setCharacterSize(size);
	RectF b = t.getLocalBounds();
	return Vec2f(b.size.x, b.size.y);
}


// pos 是文字视觉顶边（会扣掉字形的局部偏移）
inline void text(Window& w, Font& f, Vec2f pos, const String& s, ui16 size, Color c)
{
	Text t(f);
	t.setString(s);
	t.setCharacterSize(size);
	t.setFillColor(c);

	RectF b = t.getLocalBounds();
	t.setPosition(Vec2f(pos.x - b.position.x, pos.y - b.position.y));
	w.draw(t);
}


inline void text_center(Window& w, Font& f, RectF r, const String& s, ui16 size, Color c)
{
	Text t(f);
	t.setString(s);
	t.setCharacterSize(size);
	t.setFillColor(c);

	RectF b = t.getLocalBounds();
	t.setPosition(Vec2f(
		r.position.x + (r.size.x - b.size.x) / 2.f - b.position.x,
		r.position.y + (r.size.y - b.size.y) / 2.f - b.position.y));
	w.draw(t);
}


// 棋盘网格 + 星位：n×n 个点，offset 是第一条线到外框的距离
inline void grid(Window& w, Vec2f origin, f32 offset, f32 cell, ui16 n,
	f32 star_r, Color line_color, Color star_color)
{
	cf32 edge = offset + cast_<f32>(n - 1) * cell;

	for (ui16 i = 0; i < n; ++i)
	{
		cf32 t = offset + cast_<f32>(i) * cell;
		line(w, Vec2f(origin.x + offset, origin.y + t),
			Vec2f(origin.x + edge, origin.y + t), line_color);
		line(w, Vec2f(origin.x + t, origin.y + offset),
			Vec2f(origin.x + t, origin.y + edge), line_color);
	}

	for (i16 x : { 3, 7, 11 })
		for (i16 y : { 3, 7, 11 })
		{
			// 标准 15 路星位：四角 + 天元，不画十字上的四点
			if ((x == 7) != (y == 7)) { continue; }
			circle(w, Vec2f(origin.x + offset + cast_<f32>(x) * cell,
				origin.y + offset + cast_<f32>(y) * cell), star_r, star_color);
		}
}

}	// namespace gui
