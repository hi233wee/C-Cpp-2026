#pragma once

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "engine/AI_DEF.hpp"
#include "engine/AI_GLOBAL.hpp"
#include "ui/UI_DEF.hpp"
#include "ui/UI_GLOBAL.hpp"
#include "ui/UI_TYPE.hpp"
#include "ui/font.hpp"
#include "ui/ui_art.hpp"

#include <SFML/Graphics.hpp>
#include <algorithm>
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

	cf32 ox = L.board_x, oy = L.board_y;
	cf32 edge = L.offset + cast_<f32>(SIZE - 1) * L.cell;

	for (ui16 i = 0; i < SIZE; i++)
	{
		cf32 t = L.offset + cast_<f32>(i) * L.cell;

		Vertex hline[] = {
			Vertex(Vec2f(ox + L.offset, oy + t), grid),
			Vertex(Vec2f(ox + edge,     oy + t), grid)
		};
		g_window.draw(hline, 2, TypeLines);

		Vertex vline[] = {
			Vertex(Vec2f(ox + t, oy + L.offset), grid),
			Vertex(Vec2f(ox + t, oy + edge),     grid)
		};
		g_window.draw(vline, 2, TypeLines);
	}

	star.setRadius(L.star_r);
	star.setFillColor(grid);
	for (i16 x : { 3, 7, 11 })
		for (i16 y : { 3, 7, 11 })
		{
			if (x != 7 && y != 7) { continue; }
			star.setPosition(Vec2f(ox + L.offset + cast_<f32>(x) * L.cell - L.star_r,
				oy + L.offset + cast_<f32>(y) * L.cell - L.star_r));
			g_window.draw(star);
		}
}


// 画悬停预览
inline void draw_hover_stone(i16 x, i16 y, ui8 color)
{
	Layout const& L = g_lay;

	static Circle ghost;

	cf32 cx = L.board_x + L.offset + cast_<f32>(x) * L.cell;
	cf32 cy = L.board_y + L.offset + cast_<f32>(y) * L.cell;

	ghost.setRadius(L.piece_r);
	ghost.setPosition(Vec2f(cx - L.piece_r, cy - L.piece_r));
	ghost.setFillColor(color == 0 ? hover_dark : hover_light);
	g_window.draw(ghost);
}


// 画棋子
inline void draw_stone(i16 x, i16 y, ui8 color)
{
	Layout const& L = g_lay;

	static Circle shadow;
	Texture const& tex = def::ball_tex(color == 0);
	static Sprite piece(tex);

	cf32 cx = L.board_x + L.offset + cast_<f32>(x) * L.cell;
	cf32 cy = L.board_y + L.offset + cast_<f32>(y) * L.cell;

	// html 里棋子先画一层 rgba(0,0,0,.28) 的投影，再画渐变本体
	shadow.setRadius(L.piece_r);
	shadow.setPosition(Vec2f(cx - L.piece_r + 1.2f * L.kl,
		cy - L.piece_r + 1.8f * L.kl));
	shadow.setFillColor(stone_shadow);
	g_window.draw(shadow);

	f32 n = cast_<f32>(tex.getSize().x);
	piece.setTexture(tex);
	piece.setScale(Vec2f(L.piece_r * 2.f / n, L.piece_r * 2.f / n));
	piece.setPosition(Vec2f(cx - L.piece_r, cy - L.piece_r));
	g_window.draw(piece);
}


// 最后一手：html 里的 #ffd166 小圆点
inline void draw_last()
{
	if (g_last_x < 0 || g_last_y < 0) { return; }

	Layout const& L = g_lay;
	cf32 r = def::px(4.2f) * L.kl;

	static Circle mark;
	mark.setRadius(r);
	mark.setOrigin(Vec2f(r, r));
	mark.setPosition(Vec2f(
		L.board_x + L.offset + cast_<f32>(g_last_x) * L.cell,
		L.board_y + L.offset + cast_<f32>(g_last_y) * L.cell));
	mark.setFillColor(last_move);
	mark.setOutlineThickness(def::px(1.4f) * L.kl);
	mark.setOutlineColor(bg_window);
	g_window.draw(mark);
}


// 面板底板
inline void draw_panel()
{
	Layout const& L = g_lay;

	Convex panel = def::round_box(Vec2f(L.panel, L.panel_h),
		def::px(10.f) * L.kr, bg_panel, panel_edge);
	panel.setPosition(Vec2f(L.panel_x, L.panel_y));
	g_window.draw(panel);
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

// 画按钮背景 / 框
inline void draw_button_box(i32 idx, bool primary)
{
	Layout const& L = g_lay;
	RectF r = button_rect(idx);

	Convex box = def::round_box(r.size, def::px(7.f) * L.kr,
		primary ? btn_hot_bg : btn_bg,
		primary ? btn_hot_edge : btn_edge);
	box.setPosition(r.position);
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


// 标题：五子棋 SFML
inline void draw_title()
{
	Layout const& L = g_lay;

	Text& head = text(U8("五子棋 "), L.fs_title, ink);
	RectF b = head.getLocalBounds();
	head.setPosition(Vec2f(L.px, L.title_y - b.position.y));
	g_window.draw(head);

	Text& tag = text(U8("SFML"), L.fs_title, accent);
	tag.setPosition(Vec2f(L.px + b.size.x, L.title_y - b.position.y));
	g_window.draw(tag);
}


// 轮到谁
inline void draw_turn()
{
	Layout const& L = g_lay;

	Text& label = text(U8("轮到"), L.fs_s, dim);
	label.setPosition(Vec2f(L.px, L.turn_label_y - label.getLocalBounds().position.y));
	g_window.draw(label);

	cui8 side = g_turn_side;

	Text& who = text(U8(side == 0 ? "黑棋" : "白棋"), L.fs_m, ink);
	RectF b = who.getLocalBounds();
	who.setPosition(Vec2f(L.px + L.dot_r * 2.f + def::px(9.f) * L.kr, L.turn_y - b.position.y));
	g_window.draw(who);

	Texture const& dot_tex = def::ball_tex(side == 0, true);
	static Sprite dot(dot_tex);
	f32 dn = cast_<f32>(dot_tex.getSize().x);
	dot.setTexture(dot_tex);
	dot.setScale(Vec2f(L.dot_r * 2.f / dn, L.dot_r * 2.f / dn));
	dot.setPosition(Vec2f(L.px, L.turn_y + cast_<f32>(L.fs_m) * 0.75f - L.dot_r));
	g_window.draw(dot);
}


// 思考时间滑条
inline void draw_slider()
{
	Layout const& L = g_lay;

	Text& label = text(U8("AI 思考预算"), L.fs_s, dim);
	label.setPosition(Vec2f(L.px, L.slider_label_y - label.getLocalBounds().position.y));
	g_window.draw(label);

	i8 buf[24];
	std::snprintf(buf, sizeof(buf), "%u ms", cast_<ui32>(ai::g_think_ms));

	Text& value = text(buf, L.fs_s, ink);
	RectF vb = value.getLocalBounds();
	value.setPosition(Vec2f(L.pr - vb.size.x - vb.position.x,
		L.slider_label_y - vb.position.y));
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


// 深度 / 局面分 / 用时 / 手数：所有数字对齐到同一列（和 html 的 grid 一样）
inline void draw_stats()
{
	Layout const& L = g_lay;

	constexpr static ci8* KEYS[4] = { "深度", "局面分", "用时", "手数" };

	static i8 vals[4][24];
	std::snprintf(vals[0], sizeof(vals[0]), "%d",   cast_<i32>(ai::g_last_depth));
	std::snprintf(vals[1], sizeof(vals[1]), "%lld", ai::g_last_score);
	std::snprintf(vals[2], sizeof(vals[2]), "%u ms", cast_<ui32>(ai::g_last_ms));
	std::snprintf(vals[3], sizeof(vals[3]), "%d",   cast_<i32>(g_step_count));

	// 标签列宽取最宽的那个（局面分），这样四行数字起点一致
	static Text probe(g_font);
	probe.setCharacterSize(L.fs_s);
	probe.setString(U8(KEYS[1]));
	cf32 kw = probe.getLocalBounds().size.x + def::px(7.f) * L.kr;

	for (ui8 i = 0; i < 4; ++i)
	{
		cf32 y = L.stats_y + cast_<f32>(i) * L.stats_row;

		Text& key = text(U8(KEYS[i]), L.fs_s, dim);
		key.setPosition(Vec2f(L.px, y - key.getLocalBounds().position.y));
		g_window.draw(key);

		Text& value = text(vals[i], L.fs_s, i == 1 ? accent : ink);
		value.setPosition(Vec2f(L.px + kw, y - value.getLocalBounds().position.y));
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


// 底部提示（固定一行, 不随状态变高, 按钮就不会被顶走）
inline void draw_hint()
{
	Layout const& L = g_lay;

	Text& t = text(U8("7777777"), L.fs_s, dim);
	t.setPosition(Vec2f(L.px, L.hint_y - t.getLocalBounds().position.y));
	g_window.draw(t);
}


// 画整个屏幕
inline void draw_screen()
{
	Layout const& L = g_lay;

	g_window.clear(bg_window);

	Texture const& board_tex = def::board_tex();
	static Sprite board(board_tex);
	f32 bn = cast_<f32>(board_tex.getSize().x);
	board.setScale(Vec2f(L.side / bn, L.side / bn));
	board.setPosition(Vec2f(L.board_x, L.board_y));
	g_window.draw(board);

	draw_lines();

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
	static Rectangle dark;
	dark.setSize(Vec2f(L.side, L.side));
	dark.setPosition(Vec2f(L.board_x, L.board_y));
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
		cy - box.size.y / 2.f - box.position.y - 4.f * L.kr));
	g_window.draw(title);

	// 下面一条细线，作为视觉收尾
	static Rectangle rule;
	rule.setSize(Vec2f(card_w * 0.55f, 2.f));
	rule.setPosition(Vec2f(cx - card_w * 0.275f, cy + L.card_h / 2.f - 12.f * L.kr));
	rule.setFillColor(card_rule);
	g_window.draw(rule);
}

}	// namespace ui
