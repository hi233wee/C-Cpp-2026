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

// 版面参数: UI_DEF.hpp
// 窗口 / 字体 / 交互状态: UI_GLOBAL.hpp


namespace ui
{

using namespace def;


// 复用同一个 Text, 省去每帧构造（draw 会立刻把顶点抄进渲染队列, 之后改它不影响已画的）
inline Text& text(const String& s, ui16 size, Color c)
{
	static Text t(g_font);
	t.setString(s);
	t.setCharacterSize(size);
	t.setFillColor(c);
	return t;
}


// 获取窗口
inline Window get_window(cf32 scale = 1.f)
{
	cui32 w = cast_<ui32>(WINDOW_W * scale);
	cui32 h = cast_<ui32>(WINDOW_H * scale);

	Window window(sf::VideoMode(Vec2u(w, h)), "Gomoku");
	window.setView(sf::View(RectF({ 0.f, 0.f }, { WINDOW_W, WINDOW_H })));
	return window;
}


// 画棋盘线 + 星位
inline void draw_lines()
{
	constexpr static auto TypeLines = sf::PrimitiveType::Lines;
	constexpr static f32 STAR_R = 2.2f;

	static Circle star(STAR_R);

	for (ui16 i = 0; i < SIZE; i++)
	{
		cf32 t = OFFSET + cast_<f32>(i) * CELL;
		cf32 edge = OFFSET + cast_<f32>(SIZE - 1) * CELL;

		Vertex hline[] = {
			Vertex(Vec2f(OFFSET, t), grid),
			Vertex(Vec2f(edge,   t), grid)
		};
		g_window.draw(hline, 2, TypeLines);

		Vertex vline[] = {
			Vertex(Vec2f(t, OFFSET), grid),
			Vertex(Vec2f(t, edge),   grid)
		};
		g_window.draw(vline, 2, TypeLines);
	}

	star.setFillColor(grid);
	for (i16 x : { 3, 7, 11 })
		for (i16 y : { 3, 7, 11 })
		{
			if (x != 7 && y != 7) { continue; }
			star.setPosition(Vec2f(OFFSET + cast_<f32>(x) * CELL - STAR_R,
				OFFSET + cast_<f32>(y) * CELL - STAR_R));
			g_window.draw(star);
		}
}


// 画悬停预览
inline void draw_hover_stone(i16 x, i16 y, ui8 color)
{
	constexpr static f32 GHOST_R = CELL / 2.f - 2.f;

	static Circle ghost(GHOST_R);

	cf32 cx = OFFSET + cast_<f32>(x) * CELL;
	cf32 cy = OFFSET + cast_<f32>(y) * CELL;

	ghost.setPosition(Vec2f(cx - GHOST_R, cy - GHOST_R));
	ghost.setFillColor(color == 0 ? ghost_b : ghost_w);
	ghost.setOutlineThickness(1.f);
	ghost.setOutlineColor(ghost_edge);
	g_window.draw(ghost);
}


// 画棋子
inline void draw_stone(i16 x, i16 y, ui8 color)
{
	constexpr static f32 PIECE_R = CELL / 2.f - 2.f;

	static Circle piece(PIECE_R);

	cf32 cx = OFFSET + cast_<f32>(x) * CELL;
	cf32 cy = OFFSET + cast_<f32>(y) * CELL;

	piece.setPosition(Vec2f(cx - PIECE_R, cy - PIECE_R));
	piece.setFillColor(color == 0 ? stone_b_fill : stone_w_fill);
	piece.setOutlineThickness(1.f);
	piece.setOutlineColor(color == 0 ? stone_b_edge : stone_w_edge);
	g_window.draw(piece);
}


// 面板底板
inline void draw_panel()
{
	static Rectangle panel{ Vec2f(PANEL_W, SIDE) };
	panel.setPosition(Vec2f(SIDE, 0.f));
	panel.setFillColor(bg_panel);
	g_window.draw(panel);

	static Rectangle edge{ Vec2f(1.f, SIDE) };
	edge.setPosition(Vec2f(SIDE, 0.f));
	edge.setFillColor(line_panel);
	g_window.draw(edge);
}


// 返回按钮矩形, 0 撤销, 1 重开, 2 AI
inline RectF button_rect(i32 idx)
{
	if (idx == 2)
	{
		return RectF(Vec2f(PX, BTN_ROW2_Y), Vec2f(PR - PX, BTN_H));
	}
	cf32 x = (idx == 0) ? PX : (PX + BTN_W + GAP);
	return RectF(Vec2f(x, BTN_ROW1_Y), Vec2f(BTN_W, BTN_H));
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
	Text& label = text(U8("轮到"), FS_M, dim);
	label.setPosition(Vec2f(PX, TURN_Y));
	g_window.draw(label);

	cui8 side = g_turn_side;

	// 棋色文字
	Text& who = text(U8(side == 0 ? "黑棋" : "白棋"), FS_L, ink);
	RectF b = who.getLocalBounds();
	cf32 ty = TURN_Y + 22.f;
	who.setPosition(Vec2f(PX + 30.f, ty));
	g_window.draw(who);

	// 左边棋子, 垂直居中对齐
	constexpr static f32 DOT_R = 9.f;

	cf32 cy = ty + b.position.y + b.size.y / 2.f;
	static Circle dot(DOT_R);
	dot.setOrigin(Vec2f(DOT_R, DOT_R));
	dot.setPosition(Vec2f(PX + 10.f, cy));
	dot.setFillColor(side == 0 ? stone_b_fill : stone_w_fill);
	dot.setOutlineColor(side == 0 ? stone_b_edge : stone_w_edge);
	dot.setOutlineThickness(1.f);
	g_window.draw(dot);
}


// 思考时间滑条
inline void draw_slider()
{
	Text& label = text(U8("AI 思考预算"), FS_M, dim);
	label.setPosition(Vec2f(PX, SLIDER_LABEL_Y));
	g_window.draw(label);

	i8 buf[24];
	std::snprintf(buf, sizeof(buf), "%u ms", cast_<ui32>(ai::g_think_ms));

	Text& value = text(buf, FS_M, ink);
	RectF vb = value.getLocalBounds();
	value.setPosition(Vec2f(PR - vb.size.x - vb.position.x, SLIDER_LABEL_Y));
	g_window.draw(value);

	cf32 track_w = SLIDER_X1 - SLIDER_X0;

	static Rectangle bar{ Vec2f(track_w, TRACK_H) };
	bar.setSize(Vec2f(track_w, TRACK_H));
	bar.setPosition(Vec2f(SLIDER_X0, SLIDER_Y - TRACK_H / 2.f));
	bar.setFillColor(track);
	g_window.draw(bar);

	cf32 t = cast_<f32>(ai::g_think_ms - THINK_MIN) / cast_<f32>(THINK_MAX - THINK_MIN);
	cf32 kx = SLIDER_X0 + track_w * t;

	static Rectangle fill{ Vec2f(1.f, TRACK_H) };
	fill.setSize(Vec2f(kx - SLIDER_X0, TRACK_H));
	fill.setPosition(Vec2f(SLIDER_X0, SLIDER_Y - TRACK_H / 2.f));
	fill.setFillColor(track_fill);
	g_window.draw(fill);

	static Circle knob(KNOB_R);
	knob.setOrigin(Vec2f(KNOB_R, KNOB_R));
	knob.setPosition(Vec2f(kx, SLIDER_Y));
	knob.setFillColor(track_fill);
	g_window.draw(knob);
}


// 深度 / 局面分 / 用时 / 手数
inline void draw_stats()
{
	constexpr static ci8* KEYS[4] = { "深度", "局面分", "用时", "手数" };

	static i8 vals[4][24];
	std::snprintf(vals[0], sizeof(vals[0]), "%d",   cast_<i32>(ai::g_last_depth));
	std::snprintf(vals[1], sizeof(vals[1]), "%lld", ai::g_last_score);
	std::snprintf(vals[2], sizeof(vals[2]), "%u ms", cast_<ui32>(ai::g_last_ms));
	std::snprintf(vals[3], sizeof(vals[3]), "%d",   cast_<i32>(g_step_count));

	for (ui8 i = 0; i < 4; ++i)
	{
		cf32 y = STATS_Y + cast_<f32>(i) * STATS_ROW;

		Text& key = text(U8(KEYS[i]), FS_S, dim);
		key.setPosition(Vec2f(PX, y));
		g_window.draw(key);

		// text() 复用同一个对象, 宽度要先取出来
		cf32 kw = key.getLocalBounds().size.x;

		Text& value = text(vals[i], FS_S, i == 1 ? accent : ink);
		value.setPosition(Vec2f(PX + kw + 10.f, y));
		g_window.draw(value);
	}
}

// 按钮
inline void draw_buttons()
{
	draw_button_box(0, false);
	draw_center_text(button_rect(0), U8("撤销"), FS_L, ink);

	draw_button_box(1, false);
	draw_center_text(button_rect(1), U8("重开"), FS_L, ink);

	draw_button_box(2, true);
	draw_center_text(button_rect(2), U8("让 AI 走"), FS_L, btn_hot_text);
}


// 画整个屏幕
inline void draw_screen()
{
	g_window.clear(bg_window);

	static Rectangle board_rect{ Vec2f(SIDE, SIDE) };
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
	constexpr static f32 CX = SIDE / 2.f;
	constexpr static f32 CY = SIDE / 2.f;

	// 压暗整个棋盘
	static Rectangle dark{ Vec2f(SIDE, SIDE) };
	dark.setPosition(Vec2f(0.f, 0.f));
	dark.setFillColor(mask);
	g_window.draw(dark);

	Text& title = text(U8(s), FS_XL, accent);
	RectF box = title.getLocalBounds();

	cf32 card_w = box.size.x + PAD_CARD_X * 2.f;

	static Rectangle card{ Vec2f(1.f, 1.f) };
	card.setSize(Vec2f(card_w, CARD_H));
	card.setPosition(Vec2f(CX - card_w / 2.f, CY - CARD_H / 2.f));
	card.setFillColor(card_bg);
	card.setOutlineColor(card_edge);
	card.setOutlineThickness(2.f);
	g_window.draw(card);

	title.setPosition(Vec2f(
		CX - box.size.x / 2.f - box.position.x,
		CY - box.size.y / 2.f - box.position.y - 6.f));
	g_window.draw(title);

	// 下面一条细线，作为视觉收尾
	static Rectangle rule{ Vec2f(1.f, 2.f) };
	rule.setSize(Vec2f(card_w * 0.55f, 2.f));
	rule.setPosition(Vec2f(CX - card_w * 0.275f, CY + CARD_H / 2.f - 18.f));
	rule.setFillColor(card_rule);
	g_window.draw(rule);
}

}	// namespace ui
