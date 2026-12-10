#pragma once


#include "core/TYPE.hpp"
#include "ui/ui_global.hpp"
#include "ui/ui_type.hpp"

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>


// 纯画图原语：只认窗口、位置、大小、颜色，不认版面、不认对局状态。
// ui/ui.hpp 负责算好这些参数再调用这里。
namespace ui
{

inline constexpr Color NO_EDGE(0, 0, 0, 0);


// 物理像素 / 逻辑像素 (Win 缩放 125% 时是 1.25)
inline f32 pixel_ratio()
{
	return g_dpi > 0.f ? g_dpi : 1.f;
}


inline void clear(Window& w, Color c)
{
	w.clear(c);
}


// 直线
inline void line(Window& w, Vec2f a, Vec2f b, Color c, f32 thickness = 2.f)
{
	VertexArr v(sf::PrimitiveType::Lines, thickness);
	v[0] = Vertex(a, c);
	v[1] = Vertex(b, c);
	w.draw(v);
}


// 圆角矩形 (center 是中心)
inline void rounded_box(Window& w, Vec2f center, Vec2f size, Color fill, f32 radius,
	Color edge = NO_EDGE, f32 edge_w = 0.f)
{
	constexpr ui8 arc_len = 2; // 每段弧长
	constexpr f32 pi = 3.14159265f;
	f32 r = std::clamp(radius, 0.f, std::min(size.x, size.y) / 2.f);
	cui64 seg = cast_<ui64>(std::ceil(pi * r / (2.f * arc_len)));	// 每个圆角的分段数

	Convex box;
	box.setPointCount((seg + 1) * 4ull);

	cf32 corners[4][2] = {
		{ size.x - r, size.y - r },
		{          r, size.y - r },
		{          r,          r },
		{ size.x - r,          r }
	};	// 四个圆角的圆心相对坐标 (按象限排)

	for (ui8 i = 0; i < 4; ++i)
		for (ui8 j = 0; j <= seg; ++j)
		{
			cf32 a = (cast_<f32>(i) + cast_<f32>(j) / cast_<f32>(seg)) * pi / 2.f;	// 角度
			box.setPoint(i * seg + j,
				Vec2f(corners[i][0] + r * std::cos(a), corners[i][1] + r * std::sin(a)));
		}

	box.setFillColor(fill);
	box.setPosition(center - Vec2f(size.x / 2.f, size.y / 2.f));	// 原点在左上角
	if (edge_w > 0.f)
	{
		box.setOutlineColor(edge);
		box.setOutlineThickness(edge_w);
	}
	w.draw(box);
}


// 矩形 (center 是中心)
inline void rectangle(Window& w, Vec2f center, Vec2f size, Color fill,
	Color edge = NO_EDGE, f32 edge_w = 0.f)
{
	Rectangle box(size);
	box.setFillColor(fill);
	box.setPosition(center - Vec2f(size.x / 2.f, size.y / 2.f));
	if (edge_w > 0.f)
	{
		box.setOutlineColor(edge);
		box.setOutlineThickness(edge_w);
	}
	w.draw(box);
}


// 圆形
inline void circle(Window& w, Vec2f center, f32 r, Color fill,
	Color edge = NO_EDGE, f32 edge_w = 0.f)
{
	Circle dot(r);
	dot.setOrigin(Vec2f(r, r));
	dot.setFillColor(fill);
	dot.setPosition(center);
	if (edge_w > 0.f)
	{
		dot.setOutlineColor(edge);
		dot.setOutlineThickness(edge_w);
	}
	w.draw(dot);
}


// 缩放到指定大小
inline void sprite(Window& w, Texture const& tex, Vec2f pos, Vec2f size)
{
	f32 x = cast_<f32>(tex.getSize().x);
	f32 y = cast_<f32>(tex.getSize().y);
	if (x <= 0.f || y <= 0.f) { return; }

	Sprite s(tex);
	s.setScale(Vec2f(size.x / x, size.y / y));
	s.setPosition(pos);
	w.draw(s);
}


// 矩形中心 (文字居中要用)
inline Vec2f center_of(RectF r)
{
	return Vec2f(r.position.x + r.size.x / 2.f, r.position.y + r.size.y / 2.f);
}


// 文字尺寸 (逻辑像素)
// SFML 的 characterSize 是字形栅格化尺寸, 视图放大后字会发虚、看着比 html 小;
// 这里按物理像素栅格化, 再按 1/d 缩回逻辑尺寸, 高缩放屏幕上笔画才和 html 一样扎实。
inline Vec2f text_size(Font& f, const String& s, ui16 size)
{
	cf32 d = pixel_ratio();

	Text t(f);
	t.setString(s);
	t.setCharacterSize(cast_<ui16>(cast_<f32>(size) * d + 0.5f));

	RectF b = t.getLocalBounds();
	return Vec2f(b.size.x / d, b.size.y / d);
}


// 文字 (左上角在 pos)
inline void text(Window& w, Font& f, const String& s, Vec2f pos, ui16 size, Color c)
{
	cf32 d = pixel_ratio();

	Text t(f);
	t.setString(s);
	t.setCharacterSize(cast_<ui16>(cast_<f32>(size) * d + 0.5f));
	t.setScale(Vec2f(1.f / d, 1.f / d));
	t.setFillColor(c);

	RectF b = t.getLocalBounds();
	t.setPosition(Vec2f(pos.x - b.position.x / d, pos.y - b.position.y / d));
	w.draw(t);
}


// 文字 (中心在 center)
inline void text_center(Window& w, Font& f, const String& s, Vec2f center, ui16 size, Color c)
{
	cf32 d = pixel_ratio();

	Text t(f);
	t.setString(s);
	t.setCharacterSize(cast_<ui16>(cast_<f32>(size) * d + 0.5f));
	t.setScale(Vec2f(1.f / d, 1.f / d));
	t.setFillColor(c);

	RectF b = t.getLocalBounds();
	t.setPosition(Vec2f(
		center.x - b.size.x / 2.f / d - b.position.x / d,
		center.y - b.size.y / 2.f / d - b.position.y / d));
	w.draw(t);
}


// 棋盘网格 + 星位 (origin 是边框左上角)
inline void board_grid(Window& w, Vec2f origin, f32 offset, f32 cell, ui16 n,
	f32 star_r, Color line_color, Color star_color)
{
	cf32 a = origin.x + offset;
	cf32 b = origin.y + offset;
	cf32 edge = cast_<f32>(n - 1) * cell;

	for (ui16 i = 0; i < n; ++i)
	{
		cf32 t = cast_<f32>(i) * cell;
		line(w, Vec2f(a, b + t), Vec2f(a + edge, b + t), line_color);
		line(w, Vec2f(a + t, b), Vec2f(a + t, b + edge), line_color);
	}

	// 15 路: 四个三三点加天元
	for (i16 x : { 3, 7, 11 })
		for (i16 y : { 3, 7, 11 })
		{
			if ((x == 7) != (y == 7)) { continue; }
			circle(w, Vec2f(a + cast_<f32>(x) * cell,
				b + cast_<f32>(y) * cell), star_r, star_color);
		}
}

}	// namespace ui
