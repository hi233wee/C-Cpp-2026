#pragma once

// 版面组合：按 Layout 算位置、颜色、字号，然后调用 gui 的形状原语。
// 这里不直接碰 sf::，只认 gui::rect / gui::circle / gui::sprite / gui::text。

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "ui/ui_def.hpp"
#include "ui/ui_global.hpp"
#include "ui/ui_type.hpp"
#include "ui/font.hpp"
#include "ui/gui.hpp"
#include "ui/ui_art.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>


namespace ui
{

// 获取窗口（可拖边缩放, 尺寸以设计基准起步）
inline Window get_window(cf32 scale = 1.f)
{
	cui32 w = cast_<ui32>(def::WINDOW_W * scale);
	cui32 h = cast_<ui32>(def::WINDOW_H * scale);

	return Window(sf::VideoMode(Vec2u(w, h)), "Gomoku", sf::Style::Default);
}


// 返回按钮矩形, 0 撤销, 1 重开, 2 AI
inline RectF button_rect(i32 idx)
{
	Layout const& L = g_lay;

	if (idx == 2)
	{
		return RectF(Vec2f(L.px, L.btn_row2_y), Vec2f(L.pr - L.px, L.btn_h));
	}
	cf32 x = (idx == 0) ? L.px : (L.px + L.btn_w + def::BTN_GAP * L.kr);
	return RectF(Vec2f(x, L.btn_row1_y), Vec2f(L.btn_w, L.btn_h));
}


// 画悬停预览
inline void draw_hover_stone(i16 x, i16 y, ui8 color)
{
	Layout const& L = g_lay;

	cf32 cx = L.board_x + L.offset + cast_<f32>(x) * L.cell;
	cf32 cy = L.board_y + L.offset + cast_<f32>(y) * L.cell;

	gui::circle(g_window, Vec2f(cx, cy), L.piece_r,
		color == 0 ? hover_dark : hover_light);
}


// 画棋子
inline void draw_stone(i16 x, i16 y, ui8 color)
{
	Layout const& L = g_lay;

	Texture const& tex = def::ball_tex(color == 0);

	cf32 cx = L.board_x + L.offset + cast_<f32>(x) * L.cell;
	cf32 cy = L.board_y + L.offset + cast_<f32>(y) * L.cell;

	// html 里棋子先画一层 rgba(0,0,0,.28) 的投影，再画渐变本体
	gui::circle(g_window, Vec2f(cx + 1.2f * L.kl, cy + 1.8f * L.kl),
		L.piece_r, stone_shadow);

	gui::sprite(g_window, tex, Vec2f(cx - L.piece_r, cy - L.piece_r),
		Vec2f(L.piece_r * 2.f, L.piece_r * 2.f));
}


// 最后一手：html 里的 #ffd166 小圆点
inline void draw_last()
{
	if (g_last_x < 0 || g_last_y < 0) { return; }

	Layout const& L = g_lay;
	cf32 r = def::px(4.2f) * L.kl;

	cf32 cx = L.board_x + L.offset + cast_<f32>(g_last_x) * L.cell;
	cf32 cy = L.board_y + L.offset + cast_<f32>(g_last_y) * L.cell;

	gui::circle(g_window, Vec2f(cx, cy), r, last_move, bg_window, def::px(1.4f) * L.kl);
}


// 面板底板
inline void draw_panel()
{
	Layout const& L = g_lay;

	gui::rect(g_window, RectF(Vec2f(L.panel_x, L.panel_y), Vec2f(L.panel, L.panel_h)),
		bg_panel, def::px(10.f) * L.kr, panel_edge, 1.f);
}


// 画按钮背景 / 框
inline void draw_button_box(i32 idx, bool primary)
{
	Layout const& L = g_lay;
	RectF r = button_rect(idx);

	gui::rect(g_window, r, primary ? btn_hot_bg : btn_bg,
		def::px(7.f) * L.kr, primary ? btn_hot_edge : btn_edge, 1.f);
}


// 标题：五子棋 SFML
inline void draw_title()
{
	Layout const& L = g_lay;

	String head_s = U8("五子棋 ");
	gui::text(g_window, g_font, Vec2f(L.px, L.title_y), head_s, L.fs_title, ink);

	cf32 w = gui::text_size(g_font, head_s, L.fs_title).x;
	gui::text(g_window, g_font, Vec2f(L.px + w, L.title_y), U8("SFML"), L.fs_title, accent);
}


// 轮到谁
inline void draw_turn()
{
	Layout const& L = g_lay;

	gui::text(g_window, g_font, Vec2f(L.px, L.turn_label_y), U8("轮到"), L.fs_s, dim);

	cui8 side = g_turn_side;
	gui::text(g_window, g_font,
		Vec2f(L.px + L.dot_r * 2.f + def::px(9.f) * L.kr, L.turn_y),
		U8(side == 0 ? "黑棋" : "白棋"), L.fs_m, ink);

	Texture const& dot_tex = def::ball_tex(side == 0, true);
	gui::sprite(g_window, dot_tex,
		Vec2f(L.px, L.turn_y + cast_<f32>(L.fs_m) * 0.75f - L.dot_r),
		Vec2f(L.dot_r * 2.f, L.dot_r * 2.f));
}


// 思考时间滑条
inline void draw_slider()
{
	Layout const& L = g_lay;

	gui::text(g_window, g_font, Vec2f(L.px, L.slider_label_y),
		U8("AI 思考预算"), L.fs_s, dim);

	i8 buf[24];
	std::snprintf(buf, sizeof(buf), "%u ms", cast_<ui32>(g_think_ms));

	cf32 vw = gui::text_size(g_font, buf, L.fs_s).x;
	gui::text(g_window, g_font, Vec2f(L.pr - vw, L.slider_label_y), buf, L.fs_s, ink);

	cf32 track_w = L.slider_x1 - L.slider_x0;
	cf32 track_y = L.slider_y - L.track_h / 2.f;

	gui::rect(g_window, RectF(Vec2f(L.slider_x0, track_y), Vec2f(track_w, L.track_h)), track);

	cf32 t = cast_<f32>(g_think_ms - THINK_MIN) / cast_<f32>(THINK_MAX - THINK_MIN);
	cf32 kx = L.slider_x0 + track_w * t;

	gui::rect(g_window, RectF(Vec2f(L.slider_x0, track_y), Vec2f(kx - L.slider_x0, L.track_h)),
		track_fill);

	gui::circle(g_window, Vec2f(kx, L.slider_y), L.knob_r, track_fill);
}


// 深度 / 局面分 / 用时 / 手数：所有数字对齐到同一列（和 html 的 grid 一样）
inline void draw_stats()
{
	Layout const& L = g_lay;

	constexpr static ci8* KEYS[4] = { "深度", "局面分", "用时", "手数" };

	static i8 vals[4][24];
	std::snprintf(vals[0], sizeof(vals[0]), "%d",   cast_<i32>(g_last_depth));
	std::snprintf(vals[1], sizeof(vals[1]), "%lld", g_last_score);
	std::snprintf(vals[2], sizeof(vals[2]), "%u ms", cast_<ui32>(g_last_ms));
	std::snprintf(vals[3], sizeof(vals[3]), "%d",   cast_<i32>(g_step_count));

	// 标签列宽取最宽的那个（局面分），这样四行数字起点一致
	cf32 kw = gui::text_size(g_font, U8(KEYS[1]), L.fs_s).x + def::px(7.f) * L.kr;

	for (ui8 i = 0; i < 4; ++i)
	{
		cf32 y = L.stats_y + cast_<f32>(i) * L.stats_row;

		gui::text(g_window, g_font, Vec2f(L.px, y), U8(KEYS[i]), L.fs_s, dim);
		gui::text(g_window, g_font, Vec2f(L.px + kw, y), vals[i], L.fs_s,
			i == 1 ? accent : ink);
	}
}


// 按钮
inline void draw_buttons()
{
	Layout const& L = g_lay;

	draw_button_box(0, false);
	gui::text_center(g_window, g_font, button_rect(0), U8("撤销"), L.fs_l, ink);

	draw_button_box(1, false);
	gui::text_center(g_window, g_font, button_rect(1), U8("重开"), L.fs_l, ink);

	draw_button_box(2, true);
	gui::text_center(g_window, g_font, button_rect(2), U8("让 AI 走"), L.fs_l, btn_hot_text);
}


// 底部提示（固定一行, 不随状态变高, 按钮就不会被顶走）
inline void draw_hint()
{
	Layout const& L = g_lay;
	gui::text(g_window, g_font, Vec2f(L.px, L.hint_y), U8("7777777"), L.fs_s, dim);
}


// 画整个屏幕
inline void draw_screen()
{
	Layout const& L = g_lay;

	gui::clear(g_window, bg_window);

	Texture const& board_tex = def::board_tex();
	gui::sprite(g_window, board_tex, Vec2f(L.board_x, L.board_y),
		Vec2f(L.side, L.side));

	gui::grid(g_window, Vec2f(L.board_x, L.board_y), L.offset, L.cell,
		cast_<ui16>(SIZE), L.star_r, grid, grid);

	for (i16 i = 0; i < SIZE; ++i)
		for (i16 j = 0; j < SIZE; ++j)
		{
			ui8 c = bit_at(i, j);
			if (c != 2) { draw_stone(i, j, c); }
		}

	draw_last();
	draw_panel();
	draw_title();
	draw_turn();
	draw_slider();
	draw_stats();
	draw_buttons();
	draw_hint();
}


// 终局提示
inline void draw_text(ci8* s)
{
	Layout const& L = g_lay;

	cf32 cx = L.board_x + L.side / 2.f;
	cf32 cy = L.board_y + L.side / 2.f;

	// 压暗整个棋盘
	gui::rect(g_window, RectF(Vec2f(L.board_x, L.board_y), Vec2f(L.side, L.side)), mask);

	String title_s = U8(s);
	Vec2f tb = gui::text_size(g_font, title_s, L.fs_xl);

	cf32 card_w = tb.x + L.card_pad_x * 2.f;

	gui::rect(g_window,
		RectF(Vec2f(cx - card_w / 2.f, cy - L.card_h / 2.f), Vec2f(card_w, L.card_h)),
		card_bg, def::px(12.f) * L.kr, card_edge, 2.f);

	gui::text(g_window, g_font,
		Vec2f(cx - tb.x / 2.f, cy - tb.y / 2.f - 4.f * L.kr), title_s, L.fs_xl, accent);

	// 下面一条细线，作为视觉收尾
	gui::rect(g_window,
		RectF(Vec2f(cx - card_w * 0.275f, cy + L.card_h / 2.f - 12.f * L.kr),
			Vec2f(card_w * 0.55f, 2.f)), card_rule);
}

}	// namespace ui
