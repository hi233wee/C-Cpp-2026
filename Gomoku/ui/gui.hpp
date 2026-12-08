#pragma once

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "engine/AI_DEF.hpp"
#include "engine/AI_GLOBAL.hpp"
#include "ui/UI_DEF.hpp"
#include "ui/UI_GLOBAL.hpp"
#include "ui/UI_TYPE.hpp"
#include "ui/text.hpp"

#include <SFML/Graphics.hpp>
#include <cmath>
#include <cstdio>

// 版面参数: UI_DEF.hpp（make_layout 按窗口尺寸算）
// 窗口 / 字体 / 当前版面: UI_GLOBAL.hpp


namespace ui
{

// 复用同一个 Text, 省去每帧构造（draw 会立刻把顶点抄进渲染队列, 之后改它不影响已画的）
inline Text& text(const String& s, ui16 size, Color c)
{
	static Text t(g_font);
	t.setString(s);
	t.setCharacterSize(size);
	t.setFillColor(c);
	return t;
}


// 获取窗口（可拖边缩放, 尺寸以设计基准起步）
inline Window get_window(cf32 scale = 1.f)
{
	cui32 w = cast_<ui32>(def::WINDOW_W * scale);
	cui32 h = cast_<ui32>(def::WINDOW_H * scale);

	Window window(sf::VideoMode(Vec2u(w, h)), "Gomoku", sf::Style::Default);
	return window;
}


// 画棋盘线 + 星位
inline void draw_lines()
{
	Layout const& L = g_lay;

	constexpr static auto TypeLines = sf::PrimitiveType::Lines;

	static Circle star;

	cf32 edge = L.offset + cast_<f32>(SIZE - 1) * L.cell;

	for (ui16 i = 0; i < SIZE; i++)
	{
		cf32 t = L.offset + cast_<f32>(i) * L.cell;

		Vertex hline[] = {
			Vertex(Vec2f(L.offset, t), grid),
			Vertex(Vec2f(edge,     t), grid)
		};
		g_window.draw(hline, 2, TypeLines);

		Vertex vline[] = {
			Vertex(Vec2f(t, L.offset), grid),
			Vertex(Vec2f(t, edge),     grid)
		};
		g_window.draw(vline, 2, TypeLines);
	}

	star.setRadius(L.star_r);
	star.setFillColor(grid);
	for (i16 x : { 3, 7, 11 })
		for (i16 y : { 3, 7, 11 })
		{
			if (x != 7 && y != 7) { continue; }
			star.setPosition(Vec2f(L.offset + cast_<f32>(x) * L.cell - L.star_r,
				L.offset + cast_<f32>(y) * L.cell - L.star_r));
			g_window.draw(star);
		}
}


// 画悬停预览
inline void draw_hover_stone(i16 x, i16 y, ui8 color)
{
	Layout const& L = g_lay;

	static Circle ghost;

	cf32 cx = L.offset + cast_<f32>(x) * L.cell;
	cf32 cy = L.offset + cast_<f32>(y) * L.cell;

	ghost.setRadius(L.piece_r);
	ghost.setPosition(Vec2f(cx - L.piece_r, cy - L.piece_r));
	ghost.setFillColor(color == 0 ? ghost_b : ghost_w);
	ghost.setOutlineThickness(1.f);
	ghost.setOutlineColor(ghost_edge);
	g_window.draw(ghost);
}


// 画棋子
inline void draw_stone(i16 x, i16 y, ui8 color)
{
	Layout const& L = g_lay;

	static Circle piece;

	cf32 cx = L.offset + cast_<f32>(x) * L.cell;
	cf32 cy = L.offset + cast_<f32>(y) * L.cell;

	piece.setRadius(L.piece_r);
	piece.setPosition(Vec2f(cx - L.piece_r, cy - L.piece_r));
	piece.setFillColor(color == 0 ? stone_b_fill : stone_w_fill);
	piece.setOutlineThickness(1.f);
	piece.setOutlineColor(color == 0 ? stone_b_edge : stone_w_edge);
	g_window.draw(piece);
}


// 面板底板（占棋盘右侧剩余宽度）
inline void draw_panel()
{
	Layout const& L = g_lay;

	static Rectangle panel;
	panel.setSize(Vec2f(L.panel, L.side));
	panel.setPosition(Vec2f(L.side, 0.f));
	panel.setFillColor(bg_panel);
	g_window.draw(panel);

	static Rectangle edge;
	edge.setSize(Vec2f(1.f, L.side));
	edge.setPosition(Vec2f(L.side, 0.f));
	edge.setFillColor(line_panel);
	g_window.draw(edge);
}


// 返回按钮矩形, 0 撤销, 1 重开, 2 AI
inline RectF button_rect(i32 idx)
{
	Layout const& L = g_lay;

	if (idx == 2)
	{
		return RectF(Vec2f(L.px, L.btn_row2_y), Vec2f(L.pr - L.px, L.btn_h));
	}
	cf32 x = (idx == 0) ? L.px : (L.px + L.btn_w + L.gap);
	return RectF(Vec2f(x, L.btn_row1_y), Vec2f(L.btn_w, L.btn_h));
}

// 画按钮背景 / 框
inline void draw_button_box(i32 idx, bool primary)
{
	RectF r = button_rect(idx);

	static Rectangle box;
	box.setSize(Vec2f(r.size.x, r.size.y));
	box.setPosition(Vec2f(r.position.x, r.position.y));
	box.setFillColor(primary ? btn_hot_bg : btn_bg);
	box.setOutlineColor(primary ? btn_hot_edge : btn_edge);
	box.setOutlineThickness(1.f);
	g_window.draw(box);
}

// 在中心画字
inline void draw_center_text(RectF r, const String& s, ui16 size, Color c)
{
	Text& t = text(s, size, c);
	RectF b = t.getLocalBounds();
	t.setPosition(Vec2f(
		r.position.x + (r.size.x - b.size.x) / 2.f - b.position.x,
		r.position.y + (r.size.y - b.size.y) / 2.f - b.position.y));
	g_window.draw(t);
}


// 轮到谁
inline void draw_turn()
{
	Layout const& L = g_lay;

	Text& label = text(U8("轮到"), L.fs_m, dim);
	label.setPosition(Vec2f(L.px, L.turn_y));
	g_window.draw(label);

	cui8 side = g_turn_side;

	// 棋色文字
	Text& who = text(U8(side == 0 ? "黑棋" : "白棋"), L.fs_l, ink);
	RectF b = who.getLocalBounds();
	cf32 ty = L.turn_y + 22.f * L.kr;
	who.setPosition(Vec2f(L.px + 30.f * L.kr, ty));
	g_window.draw(who);

	// 左边棋子, 垂直居中对齐
	cf32 cy = ty + b.position.y + b.size.y / 2.f;

	static Circle dot;
	dot.setRadius(L.dot_r);
	dot.setOrigin(Vec2f(L.dot_r, L.dot_r));
	dot.setPosition(Vec2f(L.px + 10.f * L.kr, cy));
	dot.setFillColor(side == 0 ? stone_b_fill : stone_w_fill);
	dot.setOutlineColor(side == 0 ? stone_b_edge : stone_w_edge);
	dot.setOutlineThickness(1.f);
	g_window.draw(dot);
}


// 思考时间滑条
inline void draw_slider()
{
	Layout const& L = g_lay;

	Text& label = text(U8("AI 思考预算"), L.fs_m, dim);
	label.setPosition(Vec2f(L.px, L.slider_label_y));
	g_window.draw(label);

	i8 buf[24];
	std::snprintf(buf, sizeof(buf), "%u ms", cast_<ui32>(ai::g_think_ms));

	Text& value = text(buf, L.fs_m, ink);
	RectF vb = value.getLocalBounds();
	value.setPosition(Vec2f(L.pr - vb.size.x - vb.position.x, L.slider_label_y));
	g_window.draw(value);

	cf32 track_w = L.slider_x1 - L.slider_x0;
	cf32 track_y = L.slider_y - L.track_h / 2.f;

	static Rectangle bar;
	bar.setSize(Vec2f(track_w, L.track_h));
	bar.setPosition(Vec2f(L.slider_x0, track_y));
	bar.setFillColor(track);
	g_window.draw(bar);

	cf32 t = cast_<f32>(ai::g_think_ms - def::THINK_MIN) / cast_<f32>(def::THINK_MAX - def::THINK_MIN);
	cf32 kx = L.slider_x0 + track_w * t;

	static Rectangle fill;
	fill.setSize(Vec2f(kx - L.slider_x0, L.track_h));
	fill.setPosition(Vec2f(L.slider_x0, track_y));
	fill.setFillColor(track_fill);
	g_window.draw(fill);

	static Circle knob;
	knob.setRadius(L.knob_r);
	knob.setOrigin(Vec2f(L.knob_r, L.knob_r));
	knob.setPosition(Vec2f(kx, L.slider_y));
	knob.setFillColor(track_fill);
	g_window.draw(knob);
}


// 深度 / 局面分 / 用时 / 手数
inline void draw_stats()
{
	Layout const& L = g_lay;

	constexpr static ci8* KEYS[4] = { "深度", "局面分", "用时", "手数" };

	static i8 vals[4][24];
	std::snprintf(vals[0], sizeof(vals[0]), "%d",   cast_<i32>(ai::g_last_depth));
	std::snprintf(vals[1], sizeof(vals[1]), "%lld", ai::g_last_score);
	std::snprintf(vals[2], sizeof(vals[2]), "%u ms", cast_<ui32>(ai::g_last_ms));
	std::snprintf(vals[3], sizeof(vals[3]), "%d",   cast_<i32>(g_step_count));

	for (ui8 i = 0; i < 4; ++i)
	{
		cf32 y = L.stats_y + cast_<f32>(i) * L.stats_row;

		Text& key = text(U8(KEYS[i]), L.fs_s, dim);
		key.setPosition(Vec2f(L.px, y));
		g_window.draw(key);

		// text() 复用同一个对象, 宽度要先取出来
		cf32 kw = key.getLocalBounds().size.x;

		Text& value = text(vals[i], L.fs_s, i == 1 ? accent : ink);
		value.setPosition(Vec2f(L.px + kw + 10.f * L.kr, y));
		g_window.draw(value);
	}
}

// 按钮
inline void draw_buttons()
{
	Layout const& L = g_lay;

	draw_button_box(0, false);
	draw_center_text(button_rect(0), U8("撤销"), L.fs_l, ink);

	draw_button_box(1, false);
	draw_center_text(button_rect(1), U8("重开"), L.fs_l, ink);

	draw_button_box(2, true);
	draw_center_text(button_rect(2), U8("让 AI 走"), L.fs_l, btn_hot_text);
}


// 画整个屏幕
inline void draw_screen()
{
	Layout const& L = g_lay;

	g_window.clear(bg_window);

	static Rectangle board_rect;
	board_rect.setSize(Vec2f(L.side, L.side));
	board_rect.setPosition(Vec2f(0.f, 0.f));
	board_rect.setFillColor(bg_board);
	g_window.draw(board_rect);

	draw_lines();

	for (i16 i = 0; i < SIZE; ++i)
		for (i16 j = 0; j < SIZE; ++j)
		{
			ui8 c = bit_at(i, j);
			if (c != 2) { draw_stone(i, j, c); }
		}

	draw_panel();
	draw_turn();
	draw_slider();
	draw_stats();
	draw_buttons();
}

// 终局提示
inline void draw_text(ci8* s)
{
	Layout const& L = g_lay;

	cf32 cx = L.side / 2.f;
	cf32 cy = L.side / 2.f;

	// 压暗整个棋盘
	static Rectangle dark;
	dark.setSize(Vec2f(L.side, L.side));
	dark.setPosition(Vec2f(0.f, 0.f));
	dark.setFillColor(mask);
	g_window.draw(dark);

	Text& title = text(U8(s), L.fs_xl, accent);
	RectF box = title.getLocalBounds();

	cf32 card_w = box.size.x + L.card_pad_x * 2.f;

	static Rectangle card;
	card.setSize(Vec2f(card_w, L.card_h));
	card.setPosition(Vec2f(cx - card_w / 2.f, cy - L.card_h / 2.f));
	card.setFillColor(card_bg);
	card.setOutlineColor(card_edge);
	card.setOutlineThickness(2.f);
	g_window.draw(card);

	title.setPosition(Vec2f(
		cx - box.size.x / 2.f - box.position.x,
		cy - box.size.y / 2.f - box.position.y - 6.f * L.kr));
	g_window.draw(title);

	// 下面一条细线，作为视觉收尾
	static Rectangle rule;
	rule.setSize(Vec2f(card_w * 0.55f, 2.f));
	rule.setPosition(Vec2f(cx - card_w * 0.275f, cy + L.card_h / 2.f - 18.f * L.kr));
	rule.setFillColor(card_rule);
	g_window.draw(rule);
}

}	// namespace ui
