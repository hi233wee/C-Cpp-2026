#pragma once


#include "core/DEF.hpp"
#include "core/TYPE.hpp"
#include "ui/ui_global.hpp"
#include "ui/ui_type.hpp"

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>


namespace _ui_
{

inline constexpr Color NO_EDGE(0, 0, 0, 0);


// 物理像素 / 逻辑像素
inline f32 pixel_ratio()
{
	Vec2f d = pixel_ratio_xy();
	return std::max(d.x, d.y);
}


inline void clear(Color c)
{
	g_window.clear(c);
}


// 棋盘网格线的物理像素吸附, 宽度取整到整数物理像素, 且不小于 1
// 无 AA 的四边形按像素中心采样
// 宽度不是整数物理像素时会被隐式量化成 0 / 1 / 2 个
// 像素就 (整条消失 / 有的粗有的细)
// 吸附后任何落点都恰好覆盖整数个
// 调用方的坐标系统是逻辑的, 所以是 w_phys / d
inline f32 stroke_w(cf32 logical_w)
{
	if (logical_w <= 0.f) { return 0.f; }

	cf32 d = pixel_ratio();
	return std::max(1.f, std::round(logical_w * d)) / d;
}


// 圆角矩形 (center 是中心)
inline void rounded_box(Vec2f center, Vec2f size, Color fill, f32 radius,
	Color edge = NO_EDGE, f32 edge_w = 0.f)
{
	constexpr ui8 arc_len = 2; // 每段弧长
	constexpr f32 pi = 3.14159265f;

	cf32 sx = size.x;
	cf32 sy = size.y;
	if (sx <= 0.f || sy <= 0.f) { return; }

	f32 r = std::clamp(radius, 0.f, std::min(sx, sy) / 2.f);
	cui64 seg = 1 + cast_<ui64>(std::ceil(pi * r / (2.f * arc_len)));	// 每个圆角的端点数

	Convex box;
	box.setPointCount(seg * 4ull);

	cf32 corners[4][2] = {
		{ sx - r, sy - r },
		{      r, sy - r },
		{      r,      r },
		{ sx - r,      r }
	};	// 四个圆角的圆心相对坐标 (按象限排)

	for (ui8 i = 0; i < 4; ++i)
		for (ui8 j = 0; j < seg; ++j)
		{
			cf32 a = (cast_<f32>(i) + cast_<f32>(j) / cast_<f32>(seg)) * pi / 2.f;	// 角度
			box.setPoint(cast_<ui64>(i) * seg
				+ cast_<ui64>(j),
				Vec2f(corners[i][0] + r * std::cos(a), corners[i][1] + r * std::sin(a)));
		}

	box.setFillColor(fill);
	box.setPosition(center - Vec2f(sx / 2.f, sy / 2.f));	// 原点在左上角
	if (edge_w > 0.f)
	{
		box.setOutlineColor(edge);
		box.setOutlineThickness(edge_w);
	}
	g_window.draw(box);
}


// 矩形 (center 是中心)
inline void rectangle(Vec2f center, Vec2f size, Color fill,
	Color edge = NO_EDGE, f32 edge_w = 0.f)
{
	if (size.x <= 0.f || size.y <= 0.f) { return; }

	Rectangle box(size);
	box.setFillColor(fill);
	box.setPosition(center - Vec2f(size.x / 2.f, size.y / 2.f));
	if (edge_w > 0.f)
	{
		box.setOutlineColor(edge);
		box.setOutlineThickness(edge_w);
	}
	g_window.draw(box);
}


// 圆形
inline void circle(Vec2f center, f32 r, Color fill,
	Color edge = NO_EDGE, f32 edge_w = 0.f)
{
	if (r <= 0.f) { return; }

	Circle dot(r);
	dot.setOrigin(Vec2f(r, r));
	dot.setFillColor(fill);
	dot.setPosition(center);
	if (edge_w > 0.f)
	{
		dot.setOutlineColor(edge);
		dot.setOutlineThickness(edge_w);
	}
	g_window.draw(dot);
}


// 缩放到指定大小
inline void sprite(Texture const& tex, Vec2f pos, Vec2f size)
{
	if (size.x <= 0.f || size.y <= 0.f) { return; }

	f32 x = cast_<f32>(tex.getSize().x);
	f32 y = cast_<f32>(tex.getSize().y);
	if (x <= 0.f || y <= 0.f) { return; }

	Sprite s(tex);
	s.setScale(Vec2f(size.x / x, size.y / y));
	s.setPosition(pos);
	g_window.draw(s);
}


// 字形栅格化补偿
//   C = max(1, round(size × dpi)), s = size / C
// size 是 f32 标称值 (Layout 里的字号不取整), 几何 / 绘制用的物理等价
inline ui16 glyph_size(cf32 size)
{
	cf32 phys = size * pixel_ratio();
	f32 C = phys > 0.f ? cast_<f32>(std::lround(phys)) : 1.f;
	if (C < 1.f) { C = 1.f; }

	return cast_<ui16>(C);
}


// 文字步进宽度 (逻辑像素, 含尾随空格)
inline f32 text_advance(Text& t, cf32 s)
{
	auto const& g = t.getShapedGlyphs();
	return g.empty() ? 0.f : (g.back().position.x + g.back().glyph.advance) * s;
	// getLocalBounds 是墨迹盒, 中英文混排和尾随空格都会算错
}


// 文字尺寸 (逻辑像素)
inline Vec2f text_size(Font& f, const String& s, f32 size)
{
	Text t(f);
	t.setString(s);

	ui16 size_px = glyph_size(size);
	cf32 sc = size / cast_<f32>(size_px);
	t.setCharacterSize(size_px);
	t.setScale(Vec2f(sc, sc));

	RectF b = t.getLocalBounds();
	// 宽度取步进宽度 (含尾随空格), 高度取墨迹高
	return Vec2f(text_advance(t, sc), b.size.y * sc);
}


// 文字 (左边贴 pos.x, 竖直方向以 pos.y 为中线)
inline void text(Font& f, const String& s, Vec2f pos, f32 size, Color c)
{
	Text t(f);
	t.setString(s);

	ui16 size_px = glyph_size(size);
	cf32 sc = size / cast_<f32>(size_px);
	t.setCharacterSize(size_px);
	t.setScale(Vec2f(sc, sc));
	t.setFillColor(c);

	RectF b = t.getLocalBounds();
	t.setPosition(Vec2f(pos.x, pos.y - (b.position.y + b.size.y / 2.f) * sc));
	g_window.draw(t);
}


// 文字 (中心在 center)
inline void text_center(Font& f, const String& s, Vec2f center, f32 size, Color c)
{
	Text t(f);
	t.setString(s);

	ui16 size_px = glyph_size(size);
	cf32 sc = size / cast_<f32>(size_px);
	t.setCharacterSize(size_px);
	t.setScale(Vec2f(sc, sc));
	t.setFillColor(c);

	RectF b = t.getLocalBounds();
	t.setPosition(Vec2f(center.x - text_advance(t, sc) / 2.f,
		center.y - (b.position.y + b.size.y / 2.f) * sc));
	g_window.draw(t);
}


// 棋盘网格 + 星位 (origin 是边框左上角)
// 线宽与星位都是"薄量"
// 亚像素尺寸的无 AA 图元会被光栅化
// 所以必须做像素对齐
inline void board_grid(Vec2f origin, f32 offset, f32 cell, ui16 n,
	f32 star_r, f32 line_w, Color line_color, Color star_color)
{
	// 线宽吸附到整数物理像素
	line_w = stroke_w(line_w);

	cf32 d = pixel_ratio();

	// 星位是实心圆, 只有盖住整个像素才显示
	// 而且各颗星位的落点不同, 半径不变时覆盖像素数会变, 所以
	// 1. 圆心吸附到物理像素中心
	// 2. 半径吸附成整数物理像素且 ≥ 0.5 (保守计算)
	cf32 const star_rp = std::max(0.5f, std::round(star_r * d)) / d;	// 逻辑单位
	auto star_at = [&](f32 sx, f32 sy)
	{
		if (star_r <= 0.f) { return; }
		cf32 cx = (std::floor(sx * d) + 0.5f) / d;
		cf32 cy = (std::floor(sy * d) + 0.5f) / d;
		circle(Vec2f(cx, cy), star_rp, star_color);
	};

	cf32 a = origin.x + offset;
	cf32 b = origin.y + offset;
	cf32 edge = cast_<f32>(n - 1) * cell;

	for (ui16 i = 0; i < n; ++i)
	{
		cf32 t = cast_<f32>(i) * cell;
		rectangle(Vec2f(a + edge / 2.f, b + t), Vec2f(edge, line_w), line_color);
		rectangle(Vec2f(a + t, b + edge / 2.f), Vec2f(line_w, edge), line_color);
	}

	constexpr auto manhettan = [](i16 x0, i16 y0, i16 x1, i16 y1) -> i16 {
		return std::abs(x0 - x1) + std::abs(y0 - y1);
	};
	if (SIZE & 1)	// 奇数
	{
		i16 c = SIZE / 2;
		i16 fitst = c - SIZE / 10 * 4;
		for (i16 x = fitst; x < SIZE - 1; x += 4)
		{
			for (i16 y = fitst; y < SIZE - 1; y += 4)
			{
				if (manhettan(x, y, c, c) % 8 != 0) { continue; }
				star_at(a + cast_<f32>(x) * cell, b + cast_<f32>(y) * cell);
			}
		}
		return;
	}
	else	// 偶数
	{
		// 用两倍坐标算距离 (半格为单位)
		i16 c2 = SIZE - 1;
		for (i16 x = 0; x < SIZE; ++x)
		{
			i16 dx = std::abs(2 * x - c2);
			if (dx % 8 != 3 || dx + 2 > c2) { continue; }	// 最外圈不落在边框上
			for (i16 y = 0; y < SIZE; ++y)
			{
				i16 dy = std::abs(2 * y - c2);
				if (dy % 8 != 3 || dy + 2 > c2) { continue; }
				if ((dx + dy) % 16 != 6) { continue; }
				star_at(a + cast_<f32>(x) * cell, b + cast_<f32>(y) * cell);
			}
		}
		return;
	}
}

}	// namespace _ui_
