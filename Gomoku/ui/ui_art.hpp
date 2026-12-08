#pragma once

// html 版没有外部图片：棋盘木纹、棋子渐变、圆角都是 canvas / CSS 画出来的。
// 这里用同样的参数把它们生成为纹理，exe 和 html 看到的就是同一套画面。
// 只放素材生成，不放任何对局逻辑；界面外部用不到，所以沉到 ui::def。

#include "core/TYPE.hpp"
#include "ui/UI_DEF.hpp"
#include "ui/UI_TYPE.hpp"

#include <algorithm>
#include <cmath>


namespace ui::def
{

inline Color mix(Color a, Color b, f32 t)
{
	return Color(
		cast_<ui8>(cast_<f32>(a.r) + (cast_<f32>(b.r) - cast_<f32>(a.r)) * t + 0.5f),
		cast_<ui8>(cast_<f32>(a.g) + (cast_<f32>(b.g) - cast_<f32>(a.g)) * t + 0.5f),
		cast_<ui8>(cast_<f32>(a.b) + (cast_<f32>(b.b) - cast_<f32>(a.b)) * t + 0.5f),
		a.a);
}

// 三段径向渐变：t 落在 0 / mid / 1 三个色标之间
inline Color ramp(Color hi, Color mid, Color lo, f32 mid_at, f32 t)
{
	t = std::clamp(t, 0.f, 1.f);
	if (t < mid_at) { return mix(hi, mid, t / mid_at); }
	return mix(mid, lo, (t - mid_at) / (1.f - mid_at));
}


// 棋盘：底色 + 每 7px 一条 10% 透明度的木纹，四角按 canvas 的 10px 圆角裁掉
inline Texture const& board_tex()
{
	static Texture tex;
	static bool loaded = [] {
		constexpr ui32 N = 602;
		constexpr ui32 R = 10;

		Image img(Vec2u(N, N), bg_board);

		for (ui32 i = 0; i < N; i += 7)
		{
			cf32 y0 = cast_<f32>(i) + std::sin(cast_<f32>(i) * 0.07f) * 3.f;
			cf32 y1 = cast_<f32>(i) + std::sin(cast_<f32>(i + 40) * 0.07f) * 3.f;

			for (ui32 x = 0; x < N; ++x)
			{
				ci32 y = cast_<ci32>(std::lround(y0 + (y1 - y0) * cast_<f32>(x) / cast_<f32>(N - 1)));
				if (y < 0 || y >= cast_<ci32>(N)) { continue; }

				Color p = img.getPixel(Vec2u(x, cast_<ui32>(y)));
				cf32 a = cast_<f32>(board_grain.a) / 255.f;
				img.setPixel(Vec2u(x, cast_<ui32>(y)), mix(p, board_grain, a));
			}
		}

		// 四角圆角：圆外的像素全透明
		for (ui32 y = 0; y < N; ++y)
			for (ui32 x = 0; x < N; ++x)
			{
				cf32 cx = x < R ? cast_<f32>(R) : (x >= N - R ? cast_<f32>(N - R - 1) : cast_<f32>(x));
				cf32 cy = y < R ? cast_<f32>(R) : (y >= N - R ? cast_<f32>(N - R - 1) : cast_<f32>(y));
				if (std::hypot(cast_<f32>(x) - cx, cast_<f32>(y) - cy) > cast_<f32>(R)) { continue; }

				Color p = img.getPixel(Vec2u(x, y));
				p.a = 0;
				img.setPixel(Vec2u(x, y), p);
			}

		bool ok = tex.loadFromImage(img);
		tex.setSmooth(true);
		return ok;
	}();
	(void)loaded;
	return tex;
}


// 棋子 / 轮到谁的小圆点：#2 之外都走这张径向渐变纹理
inline Texture const& ball_tex(bool dark, bool small = false)
{
	static Texture textures[2][2];
	static bool loaded = [] {
		for (ui8 d = 0; d < 2; ++d)
			for (ui8 s = 0; s < 2; ++s)
			{
				const ui32 N = s ? 64 : 128;
				cf32 r = cast_<f32>(N) * 0.46f;
				cf32 c = cast_<f32>(N) / 2.f;
				cf32 fx = c - r * 0.35f;
				cf32 fy = c - r * 0.38f;
				cf32 stroke = cast_<f32>(N) * (s ? 0.022f : 0.027f);

				Image img(Vec2u(N, N), Color::Transparent);

				for (ui32 y = 0; y < N; ++y)
					for (ui32 x = 0; x < N; ++x)
					{
						cf32 px = cast_<f32>(x) + 0.5f;
						cf32 py = cast_<f32>(y) + 0.5f;
						cf32 dc = std::hypot(px - c, py - c);
						if (dc > r + 1.f) { continue; }

						cf32 df = std::hypot(px - fx, py - fy);
						Color col = d == 0
							? ramp(dark_hi, dark_mid, dark_lo, 0.45f, df / r)
							: ramp(light_hi, light_mid, light_lo, 0.55f, df / r);

						if (dc > r - stroke)
						{
							col = d == 0
								? (s ? dot_edge : dark_edge)
								: (s ? dot_edge : light_edge);
						}
						col.a = cast_<ui8>(255.f * std::clamp(r - dc + 0.5f, 0.f, 1.f));
						img.setPixel(Vec2u(x, y), col);
					}

				bool ok = textures[d][s].loadFromImage(img);
				if (!ok) { return false; }
				textures[d][s].setSmooth(true);
			}
		return true;
	}();
	(void)loaded;
	return textures[dark ? 1 : 0][small ? 1 : 0];
}


// html 的 border-radius: 面板 10px / 按钮 7px；SFML 3 没现成圆角矩形，用凸多边形拼
inline Convex round_box(Vec2f size, f32 radius, Color fill, Color edge)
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
	box.setOutlineColor(edge);
	box.setOutlineThickness(1.f);
	return box;
}

}	// namespace ui::def
