#pragma once


#include "core/TYPE.hpp"
#include "ui/ui_def.hpp"
#include "ui/ui_type.hpp"

#include <algorithm>
#include <cmath>


namespace ui
{

// a * (1 - t) + b * t
inline Color mix(Color a, Color b, f32 t)
{
	t = std::clamp(t, 0.f, 1.f);
	return Color(
		cast_<ui8>(cast_<f32>(a.r) + (cast_<f32>(b.r) - cast_<f32>(a.r)) * t + 0.5f),
		cast_<ui8>(cast_<f32>(a.g) + (cast_<f32>(b.g) - cast_<f32>(a.g)) * t + 0.5f),
		cast_<ui8>(cast_<f32>(a.b) + (cast_<f32>(b.b) - cast_<f32>(a.b)) * t + 0.5f),
		a.a);
}

// 三段径向渐变 (两段 mix)
inline Color ramp(Color hi, Color mid, Color lo, f32 mid_at, f32 t)
{
	t = std::clamp(t, 0.f, 1.f);
	if (t < mid_at) { return mix(hi, mid, t / mid_at); }
	return mix(mid, lo, (t - mid_at) / (1.f - mid_at));
}


// 棋盘不再是纹理：底色圆角矩形与木纹都由 ui.hpp 的 draw_board_bg() 按逻辑坐标矢量绘制
// （整屏缓存 RenderTexture 也治不了「固定分辨率贴图被放大」——那是方法本身的问题，
//  只有不吃纹理缩放才能让 602 / 1044 / 1404 三种逻辑尺寸下的木纹密度与锐度一致）。
// 这里只保留棋子纹理：BALL_TEX_N = 128 在现实窗口下**始终是缩小采样**。



// 棋子径向渐变纹理
inline Texture const& ball_tex(bool dark)
{
	static Texture textures[2];
	static bool loaded = [] {
		for (ui8 d = 0; d < 2; ++d)
		{
			constexpr ui32 N = BALL_TEX_N;
			constexpr f32 r = cast_<f32>(N) * BALL_RADIUS_K;
			constexpr f32 c = cast_<f32>(N) * BALL_CENTER_K;
			constexpr f32 fx = c - r * BALL_FX_K;
			constexpr f32 fy = c - r * BALL_FY_K;
			constexpr f32 stroke = cast_<f32>(N) * BALL_STROKE_K;

			Image img(Vec2u(N, N), Color::Transparent);

			for (ui32 y = 0; y < N; ++y)
				for (ui32 x = 0; x < N; ++x)
				{
					cf32 px = cast_<f32>(x) + 0.5f;
					cf32 py = cast_<f32>(y) + 0.5f;
					cf32 dc = std::hypot(px - c, py - c);
					if (dc > r + RAMP_AA) { continue; }

					cf32 df = std::hypot(px - fx, py - fy);
					Color col = d == 0
						? ramp(dark_hi, dark_mid, dark_lo, RAMP_DARK_MID, df / r)
						: ramp(light_hi, light_mid, light_lo, RAMP_LIGHT_MID, df / r);

					if (dc > r - stroke)
					{
						col = d == 0 ? dark_edge : light_edge;
					}
					col.a = cast_<ui8>(ALPHA_OPAQUE * std::clamp(r - dc + 0.5f, 0.f, 1.f));
					img.setPixel(Vec2u(x, y), col);
				}

			bool ok = textures[d].loadFromImage(img);
			if (!ok) { return false; }
			textures[d].setSmooth(true);
		}
		return true;
	}();
	(void)loaded;
	return textures[dark ? 0 : 1];
}


}	// namespace ui
