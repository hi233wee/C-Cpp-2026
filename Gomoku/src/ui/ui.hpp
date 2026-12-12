#pragma once

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "ui/ui_def.hpp"
#include "ui/ui_global.hpp"
#include "ui/ui_type.hpp"
#include "ui/layout.hpp"
#include "ui/font.hpp"
#include "ui/gui.hpp"
#include "ui/art.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>


namespace ui
{

inline constexpr i32 BTN_UNDO  = 0;
inline constexpr i32 BTN_RESET = 1;
inline constexpr i32 BTN_AI    = 2;

// 获取窗口 (可拖边缩放, 尺寸以设计基准起步)
// 乘 scale 后必须 lround 再转 ui32：cast_ 是截断，638 × 1.25 = 797.5 会被截成 797，
// 除以 1.25 得回 637.6 的逻辑高 → panel_h 变成 601.6 这类非整数版面。
inline Window get_window(cf32 scale = 1.f)
{
	cui32 w = cast_<ui32>(std::lround(WINDOW_W * scale));
	cui32 h = cast_<ui32>(std::lround(WINDOW_H * scale));

	return Window(sf::VideoMode(Vec2u(w, h)), "Gomoku", sf::Style::Default);
}


// 返回按钮中心, 0 撤销, 1 重开, 2 AI
inline Vec2f button_center(i32 idx)
{
	Layout const& L = g_lay;

	if (idx == BTN_AI) { return Vec2f(L.btn_cx2, L.btn_cy2); }
	return Vec2f(idx == BTN_UNDO ? L.btn_lx1 : L.btn_rx1, L.btn_cy1);
}


// 返回按钮矩形, 0 撤销, 1 重开, 2 AI
inline RectF button_rect(i32 idx)
{
	Layout const& L = g_lay;
	cf32 w = (idx == BTN_AI) ? L.btn_w2 : L.btn_w1;
	Vec2f c = button_center(idx);

	return RectF(c - Vec2f(w / 2.f, L.btn_h / 2.f), Vec2f(w, L.btn_h));
}


// 画悬停预览
inline void draw_hover_stone(i16 x, i16 y, ui8 color)
{
	Layout const& L = g_lay;

	cf32 cx = L.board_x + L.board_offset + cast_<f32>(x) * L.board_cell;
	cf32 cy = L.board_y + L.board_offset + cast_<f32>(y) * L.board_cell;

	circle(Vec2f(cx, cy), L.stone_r,
		color == 0 ? hover_dark : hover_light);
}


// 画棋子
inline void draw_stone(i16 x, i16 y, ui8 color)
{
	Layout const& L = g_lay;

	Texture const& tex = ball_tex(color == 0);

	cf32 cx = L.board_x + L.board_offset + cast_<f32>(x) * L.board_cell;
	cf32 cy = L.board_y + L.board_offset + cast_<f32>(y) * L.board_cell;

	// 先画一层投影, 本体
	circle(Vec2f(cx + L.shadow_x, cy + L.shadow_y),
		L.stone_r, stone_shadow);

	sprite(tex, Vec2f(cx - L.stone_r, cy - L.stone_r),
		Vec2f(L.stone_r * 2.f, L.stone_r * 2.f));
}


// 最后一手小圆点
inline void draw_last()
{
	if (g_last_x < 0 || g_last_y < 0) { return; }

	Layout const& L = g_lay;

	cf32 cx = L.board_x + L.board_offset + cast_<f32>(g_last_x) * L.board_cell;
	cf32 cy = L.board_y + L.board_offset + cast_<f32>(g_last_y) * L.board_cell;

	// 描边宽度直接传 Layout 原值（严格 1 × board_k）：本轮只对网格线与星位做像素对齐，
	// 这类描边按产品决定不做吸附。
	circle(Vec2f(cx, cy), L.last_r, last_fill, last_edge, L.last_edge);
}


// 面板底板
inline void draw_panel()
{
	Layout const& L = g_lay;

	rounded_box(Vec2f(L.panel_cx, L.panel_cy), Vec2f(L.panel_w, L.panel_h),
		panel_bg, L.panel_round, panel_edge, L.panel_edge);
}


// 画按钮背景 / 框
inline void draw_button_box(i32 idx, bool primary)
{
	Layout const& L = g_lay;
	RectF r = button_rect(idx);

	Vec2f const m = g_window.mapPixelToCoords(sf::Mouse::getPosition(g_window));
	cf32 radius = L.btn_round;

	Vec2f c = button_center(idx);

	// 与 html 的 button:disabled 一致：思考中 / 对局结束时 AI 按钮变暗
	bool const off = primary && (g_ai_busy || winner != 0);

	if (!r.contains(m) || off)
	{
		rounded_box(c, r.size,
			primary ? (off ? btn_hot_off_bg : btn_hot_bg) : btn_bg,
			radius,
			primary ? (off ? btn_hot_off_edge : btn_hot_edge) : btn_edge, L.btn_edge);
		return;
	}

	// 悬停
	rounded_box(c, r.size, primary ? btn_hot_hover : btn_hover_bg,
		radius, primary ? btn_hot_edge : btn_hover_edge, L.btn_edge);
}


// 标题
inline void draw_title()
{
	Layout const& L = g_lay;

	String head_s = U8("五子棋 ");
	text(g_font, head_s, Vec2f(L.panel_l, L.title_y), L.title_fs, ink);

	cf32 w = text_size(g_font, head_s, L.title_fs).x;
	text(g_font, U8("SFML"), Vec2f(L.panel_l + w, L.title_y), L.title_fs, accent);
}


// 轮到谁
inline void draw_turn()
{
	Layout const& L = g_lay;

	text(g_font, U8("轮到"), Vec2f(L.panel_l, L.turn_label_cy), L.turn_label_fs, dim);

	cui8 side = g_turn_side;
	cf32 d = L.turn_r * 2.f;

	// 黑 / 白首字墨迹不同, 放一起「棋」会动
	text(g_font, U8(side == 0 ? "黑" : "白"),
		Vec2f(L.turn_text_x, L.turn_cy), L.turn_fs, ink);
	text(g_font, U8("棋"),
		Vec2f(L.turn_text_x + L.turn_text_step, L.turn_cy), L.turn_fs, ink);

	// 棋子预览
	sprite(ball_tex(side == 0),
		Vec2f(L.panel_l, L.turn_cy - L.turn_r), Vec2f(d, d));
}


// 思考时间滑条
inline void draw_slider()
{
	Layout const& L = g_lay;

	// 文字
	text(g_font, U8("AI 思考预算"), Vec2f(L.panel_l, L.slider_label_y), L.slider_fs, dim);

	i8 buf[24];
	std::snprintf(buf, sizeof(buf), "%u ms", cast_<ui32>(g_think_ms));

	text(g_font, U8("快"), Vec2f(L.panel_l, L.slider_head_y), L.slider_fs, dim);
	text(g_font, U8("深"),
		Vec2f(L.panel_r - text_size(g_font, U8("深"), L.slider_fs).x, L.slider_head_y), L.slider_fs, dim);
	text_center(g_font, buf, Vec2f(L.slider_cx, L.slider_head_y),
		L.slider_fs, ink);

	// 滑条轨道 + 已选段 + 圆钮：位置按 140 个刻度反算，不再线性映射。
	// 轨道视觉长度 = 内容宽 (track_x0..track_x1)；圆钮中心只在 slider_x0..slider_x1 之间走
	// （两端各内缩一个半径，与 html 原生拇指一致），已选段从轨道左端画到圆钮。
	rectangle(Vec2f(L.slider_cx, L.slider_cy),
		Vec2f(L.slider_w, L.slider_h), track);

	cf32 t = cast_<f32>(tick_from_think(g_think_ms)) / cast_<f32>(THINK_TICK_MAX);
	cf32 kx = L.slider_x0 + (L.slider_x1 - L.slider_x0) * t;

	rectangle(Vec2f(L.track_x0 + (kx - L.track_x0) / 2.f, L.slider_cy),
		Vec2f(kx - L.track_x0, L.slider_h), track_fill);

	circle(Vec2f(kx, L.slider_cy), L.slider_r, track_fill);
}


// 深度 / 局面分 / 用时 / 手数
inline void draw_stats()
{
	Layout const& L = g_lay;

	static constexpr ci8* const KEYS[4] = { "深度", "局面分", "用时", "手数" };

	static i8 vals[4][24];
	std::snprintf(vals[0], sizeof(vals[0]), "%d",    cast_<i32>(g_last_depth));
	std::snprintf(vals[1], sizeof(vals[1]), "%lld",  g_last_score);
	std::snprintf(vals[2], sizeof(vals[2]), "%u ms", g_last_ms);
	std::snprintf(vals[3], sizeof(vals[3]), "%d",    cast_<i32>(g_step_count));

	// 局面分最多 20 字符，超过数值列就逐级缩小字号（两端同规则）。两段：
	// ① 设计区：从 stats_fs 逐级收到 Layout::stats_score_fs_min = max(1, floor(10 × k))。
	//    这个下限按「宽度是线性量」推出来（20 字符 @10px = 118.0 ≤ 122.8 数值列宽），
	//    比例缩放后任意 k 都装得下。
	// ② 安全网：SFML 的逐字形步进是**整数**，小字号下每个字多进半像素，20 字符的 em 比
	//    会从 11.80em（10px）升到 13.17em（6px）。所以 k < 0.85 的极窄窗里设计下限自己
	//    可能就放不下（700×400：fs_min=6 → 79.0px > 76.99px 数值列），此时必须能越过
	//    设计下限继续收，物理下限是 1px（SFML 的 setCharacterSize 最小值）。
	f32 score_fs = L.stats_fs;
	cf32 score_w  = L.stats_val_w;
	while (score_fs > L.stats_score_fs_min
		&& text_size(g_font, U8(vals[1]), score_fs).x > score_w)
	{
		score_fs = std::max(L.stats_score_fs_min, score_fs - 1.f);
	}
	while (score_fs > 1.f
		&& text_size(g_font, U8(vals[1]), score_fs).x > score_w)
	{
		score_fs = std::max(1.f, score_fs - 1.f);
	}

	for (ui8 i = 0; i < 4; ++i)
	{
		cf32 y = L.stats_cy + cast_<f32>(i) * L.stats_row;
		f32 fs = i == 1 ? score_fs : L.stats_fs;

		text(g_font, U8(KEYS[i]), Vec2f(L.panel_l, y), L.stats_fs, dim);
		text(g_font, U8(vals[i]), Vec2f(L.stats_val_x, y), fs,
			i == 1 ? accent : ink);
	}
}


// 按钮
inline void draw_buttons()
{
	Layout const& L = g_lay;

	draw_button_box(BTN_UNDO, false);
	text_center(g_font, U8("撤销"), button_center(BTN_UNDO), L.btn_fs, ink);

	draw_button_box(BTN_RESET, false);
	text_center(g_font, U8("重开"), button_center(BTN_RESET), L.btn_fs, ink);

	bool const ai_off = g_ai_busy || winner != 0;
	draw_button_box(BTN_AI, true);
	text_center(g_font, U8("AI GO! GO!"), button_center(BTN_AI), L.btn_fs,
		ai_off ? btn_hot_off_text : btn_hot_text);
}


// 底部提示
inline void draw_hint()
{
	Layout const& L = g_lay;

	ci8 const* hint = g_ai_busy ? "AI 思考中…"
		: (winner ? "结束了……" : "7777777");
	text(g_font, U8(hint), Vec2f(L.panel_l, L.hint_y), L.hint_fs, dim);
}


// 生成棋盘木纹折线顶点（逻辑坐标）。**纯函数**：不画、不碰窗口，只往 va 里写，
// 所以验证 harness 能和渲染走同一条代码路径去检查线距 / 圆角裁剪。
// va 容量必须是 GRAIN_VERTS；返回实际写入的顶点数（偶数，两两成段）。
inline ui32 grain_lines(VertexArr& va, Layout const& L)
{
	cf32 side = L.board_side;
	if (side <= 0.f) { return 0; }

	cf32 R = std::min(L.board_round, side / 2.f);
	cf32 amp = GRAIN_AMP * L.board_k;

	ui32 v = 0;
	for (ui32 i = 0; i < GRAIN_LINES; ++i)
	{
		// p = 该条木纹在设计基准像素下的 y（与旧 602 纹理逐条对应：i = 0, 7, 14 … 595）
		cf32 p = cast_<f32>(i) * cast_<f32>(GRAIN_STEP);
		cf32 ya = p * L.board_k + std::sin(p * GRAIN_FREQ) * amp;					// 左端
		cf32 yb = p * L.board_k + std::sin((p + GRAIN_PHASE) * GRAIN_FREQ) * amp;	// 右端

		f32 last_x = 0.f;
		f32 last_y = 0.f;
		for (ui32 j = 0; j < GRAIN_SEG; ++j)
		{
			cf32 t = cast_<f32>(j) / cast_<f32>(GRAIN_SEG - 1);
			f32 x = side * t;
			f32 y = ya + (yb - ya) * t;

			// 圆角裁剪：y 落在上/下 R 带内时，x 收窄到该高度的圆弧内
			if (y < R || y > side - R)
			{
				cf32 d = (y < R) ? (R - y) : (y - (side - R));
				cf32 dx = std::sqrt(std::max(0.f, R * R - d * d));
				x = std::clamp(x, R - dx, side - R + dx);
			}
			x += L.board_x;
			y += L.board_y;

			if (j > 0)
			{
				va[v++] = Vertex(Vec2f(last_x, last_y), board_grain);
				va[v++] = Vertex(Vec2f(x, y), board_grain);
			}
			last_x = x;
			last_y = y;
		}
	}
	return v;
}


// 棋盘底：矢量圆角矩形 + 矢量木纹。
// 棋盘**不吃纹理缩放**（旧实现是 602² 纹理 blit 到任意尺寸，放大就糊）：
//   底色 = rounded_box，圆角半径 BOARD_ROUND × board_k；
//   木纹 = GRAIN_LINES 条折线，行距 GRAIN_STEP × board_k、振幅 GRAIN_AMP × board_k，
//          两端相位扰动的相位与 k 无关 → 任意 board_k 下木纹相对棋盘的密度与形状恒定；
//          落在上下圆角带内的采样点按圆弧 x 范围解析裁剪，线不会越出四角。
// 全部折线塞进**一个** VertexArray（1 个 draw call）：86 × 23 = 1978 段 / 3956 顶点。
inline void draw_board_bg()
{
	Layout const& L = g_lay;
	if (L.board_side <= 0.f) { return; }

	rounded_box(Vec2f(L.board_cx, L.board_cy), Vec2f(L.board_side, L.board_side),
		board_bg, L.board_round);

	VertexArr va(sf::PrimitiveType::Lines, GRAIN_VERTS);
	ui32 const n = grain_lines(va, L);
	va.resize(n);
	g_window.draw(va);
}


// 画整个屏幕
inline void draw_screen()
{
	Layout const& L = g_lay;

	clear(window_bg);

	draw_board_bg();

	board_grid(Vec2f(L.board_x, L.board_y), L.board_offset, L.board_cell,
		cast_<ui16>(SIZE), L.board_star_r, L.board_line_w, grid, grid);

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

	// 压暗整个棋盘
	rectangle(Vec2f(L.board_cx, L.board_cy), Vec2f(L.board_side, L.board_side), mask);

	String title_s = U8(s);
	Vec2f tb = text_size(g_font, title_s, L.card_fs);

	cf32 w = std::min(L.card_w, tb.x + L.card_pad * 2.f);

	rounded_box(Vec2f(L.card_cx, L.card_cy), Vec2f(w, L.card_h),
		card_bg, L.card_round, card_edge, L.card_edge);

	text(g_font, title_s,
		Vec2f(L.card_cx - tb.x / 2.f, L.card_text_y), L.card_fs, accent);
}

}	// namespace ui
