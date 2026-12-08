#pragma once

#include "core/DEF.hpp"
#include "core/TYPE.hpp"
#include "ui/UI_TYPE.hpp"

#include <algorithm>


// 只手改两个基准：左边棋盘 602、右边面板 190（html 全屏实测像素）。
// 其余 PAD / 字号 / 按钮 / 间距全按 html 的像素比例从这两个数推出来，
// 所以改基准就能整版跟着走，不要再逐个调数字。
// 这些数字是版面推导的中间量, 界面以外一律不该碰, 所以沉两层；make_layout 同级零前缀。
namespace ui::def
{

// ---------------------------------------------------------------- 两个手改基准
inline constexpr f32 BOARD_BASE = 602.f;	// html canvas: 35 + 38×14 + 35
inline constexpr f32 PANEL_BASE = 190.f;	// html .panel width

inline constexpr f32 px(f32 v) { return v * PANEL_BASE / 190.f; }	// html 像素 → 当前基准

inline constexpr f32 CELL   = BOARD_BASE * 38.f / 602.f;
inline constexpr f32 OFFSET = BOARD_BASE * 35.f / 602.f;
inline constexpr f32 SIDE   = BOARD_BASE;

inline constexpr f32 STAGE_GAP = px(16.f);	// canvas 与面板之间
inline constexpr f32 OUTER     = px(18.f);	// .wrap padding

inline constexpr f32 WINDOW_W = OUTER * 2 + SIDE + STAGE_GAP + PANEL_BASE;
inline constexpr f32 WINDOW_H = OUTER * 2 + SIDE;


// ---------------------------------------------------------------- 由基准推算的量
inline constexpr f32 PAD      = px(16.f);	// .panel padding
inline constexpr f32 GAP      = px(14.f);	// .panel gap
inline constexpr f32 ROW_GAP  = px(6.f);	// .row gap
inline constexpr f32 BTN_GAP  = px(8.f);	// .btns gap
inline constexpr f32 BTN_H    = px(40.f);	// 13px 字 + 9px 上下 padding + 边框

inline constexpr f32 KNOB_R   = px(8.f);
inline constexpr f32 TRACK_H  = px(4.f);
inline constexpr f32 STAR_R   = px(3.4f);
inline constexpr f32 PIECE_GAP = px(2.f);
inline constexpr f32 DOT_R    = px(9.f);	// .dot 18px 直径

inline constexpr f32 PANEL_H  = px(386.f);	// 竖版 .panel 的自高（按内容算出来）
inline constexpr f32 CARD_H   = px(64.f);	// .toast: 19px 字 + 18px 上下 padding
inline constexpr f32 PAD_CARD_X = px(34.f);

inline constexpr ui16 FS_S     = cast_<ui16>(px(12.f) + 0.5f);	// label / stat / hint
inline constexpr ui16 FS_M     = cast_<ui16>(px(14.f) + 0.5f);	// turn
inline constexpr ui16 FS_L     = cast_<ui16>(px(13.f) + 0.5f);	// button
inline constexpr ui16 FS_TITLE = cast_<ui16>(px(17.f) + 0.5f);	// .title
inline constexpr ui16 FS_XL    = cast_<ui16>(px(19.f) + 0.5f);	// .toast


// ---------------------------------------------------------------- 滑条范围
inline constexpr ui16 THINK_MIN  = 100;
inline constexpr ui16 THINK_MAX  = 7000;
inline constexpr ui16 THINK_STEP = 100;


// ---------------------------------------------------------------- 版面计算
// 横版：面板宽固定, 棋盘取左区能塞下的最大正方形并在左区居中。
// 竖版（窗口宽 < 4×面板基准, 对齐 html 的 760px 断点）：面板挪到棋盘下面。
inline constexpr Layout make_layout(cf32 w, cf32 h)
{
	Layout L;

	L.w = w;
	L.h = h;

	f32 avail_w = std::max(1.f, w - OUTER * 2.f);
	f32 avail_h = std::max(1.f, h - OUTER * 2.f);
	bool column = w < PANEL_BASE * 4.f && w < h;	// 760px 断点 + 真正竖屏

	// 右栏大小会变：横版小窗按可用高度等比缩，全屏/大窗仍是 190（与 html 一致）；
	// 竖版按可用宽高里更紧的那个缩，保证棋盘还有地方。内部所有量都乘 kr，比例始终不变。
	f32 kh, panel_w, panel_h, board_area;
	if (column)
	{
		kh = std::clamp(std::min(avail_w / PANEL_BASE, avail_h / (SIDE + PANEL_H + STAGE_GAP)), 0.25f, 1.5f);
		panel_w = PANEL_BASE * kh;
		panel_h = PANEL_H * kh;
		board_area = avail_w;
	}
	else
	{
		kh = std::min(1.f, avail_h / SIDE);
		panel_w = PANEL_BASE * kh;
		panel_h = 0.f;	// 棋盘边长定下来后再取
		board_area = std::max(1.f, avail_w - panel_w - STAGE_GAP);
	}

	f32 side = std::min({ board_area, avail_h, SIDE });
	if (column) { side = std::min(side, std::max(1.f, avail_h - panel_h - STAGE_GAP)); }
	if (side < 1.f) { side = 1.f; }
	if (!column) { panel_h = side; }	// html .stage align-items: stretch

	L.side   = side;
	L.panel  = panel_w;
	L.panel_h = panel_h;

	L.board_x = OUTER + (board_area - side) / 2.f;
	L.board_y = column ? OUTER : OUTER + (avail_h - side) / 2.f;
	L.panel_x = column ? (w - panel_w) / 2.f : w - OUTER - panel_w;
	L.panel_y = column ? L.board_y + side + STAGE_GAP : L.board_y;

	L.kl = side / SIDE;
	L.kr = panel_w / PANEL_BASE;

	// 棋盘内部全部按 kl 等比
	L.cell    = CELL * L.kl;
	L.offset  = OFFSET * L.kl;
	L.star_r  = STAR_R * L.kl;
	L.piece_r = L.cell / 2.f - PIECE_GAP * L.kl;

	// 面板内部全部按 kr 等比
	L.pad     = PAD * L.kr;
	L.gap     = GAP * L.kr;
	L.row     = ROW_GAP * L.kr;
	L.btn_h   = BTN_H * L.kr;
	L.knob_r  = KNOB_R * L.kr;
	L.track_h = TRACK_H * L.kr;
	L.dot_r   = DOT_R * L.kr;

	L.fs_s     = cast_<ui16>(FS_S * L.kr + 0.5f);
	L.fs_m     = cast_<ui16>(FS_M * L.kr + 0.5f);
	L.fs_l     = cast_<ui16>(FS_L * L.kr + 0.5f);
	L.fs_title = cast_<ui16>(FS_TITLE * L.kr + 0.5f);
	L.fs_xl    = cast_<ui16>(FS_XL * L.kr + 0.5f);

	L.px = L.panel_x + L.pad;
	L.pr = L.panel_x + L.panel - L.pad;

	L.title_y        = L.panel_y + L.pad;
	L.turn_label_y   = L.title_y + cast_<f32>(L.fs_title) * 1.5f + L.gap;
	L.turn_y         = L.turn_label_y + cast_<f32>(L.fs_s) * 1.5f + L.row;
	L.slider_label_y = L.turn_y + cast_<f32>(L.fs_m) * 1.5f + L.gap;
	L.slider_y       = L.slider_label_y + cast_<f32>(L.fs_s) * 1.5f + L.row + L.track_h;
	L.stats_y        = L.slider_y + px(18.f) * L.kr + L.gap;
	L.stats_row      = cast_<f32>(L.fs_s) * 1.75f;

	L.hint_y     = L.panel_y + L.panel_h - L.pad - cast_<f32>(L.fs_s) * 1.5f;
	L.btn_row2_y = L.hint_y - L.gap - L.btn_h;
	L.btn_row1_y = L.btn_row2_y - BTN_GAP * L.kr - L.btn_h;
	L.btn_w      = (L.pr - L.px - BTN_GAP * L.kr) / 2.f;

	L.slider_x0  = L.px;
	L.slider_x1  = L.pr;
	L.slider_hit = px(14.f) * L.kr;

	L.card_h     = CARD_H * L.kr;
	L.card_pad_x = PAD_CARD_X * L.kr;

	return L;
}

}	// namespace ui::def


// ---------------------------------------------------------------- 配色
// 主题色：界面各处直接用；web / rust 端口也照这套对色，算「外面会用」的量，留一层。
namespace ui
{

inline constexpr Color bg_window(16, 29, 22);	// 窗口底色
inline constexpr Color bg_board(30, 61, 42);	// 棋盘底
inline constexpr Color bg_panel(16, 29, 22);	// 面板底（与窗口同色，名字分开）
inline constexpr Color line_panel(44, 68, 54);	// 面板左沿竖线

inline constexpr Color grid(85, 148, 107);		// 棋盘线 + 星位
inline constexpr Color ink(214, 234, 217);		// 主文字
inline constexpr Color dim(123, 154, 133);		// 次要文字
inline constexpr Color accent(79, 208, 138);	// 强调色

// 棋子
inline constexpr Color stone_b_fill(12, 14, 12);
inline constexpr Color stone_w_fill(238, 244, 238);
inline constexpr Color stone_b_edge(90, 120, 100);
inline constexpr Color stone_w_edge(150, 190, 165);

// 悬停虚影
inline constexpr Color ghost_b(0, 0, 0, 90);
inline constexpr Color ghost_w(255, 255, 255, 90);
inline constexpr Color ghost_edge(0, 0, 0, 90);

// 按钮
inline constexpr Color btn_bg(27, 44, 35);
inline constexpr Color btn_edge(44, 68, 54);
inline constexpr Color btn_hot_bg(79, 208, 138);
inline constexpr Color btn_hot_edge(55, 168, 108);
inline constexpr Color btn_hot_text(6, 33, 15);

// 滑条
inline constexpr Color track(34, 58, 44);
inline constexpr Color track_fill(79, 208, 138);

// 终局遮罩
inline constexpr Color mask(6, 14, 10, 150);
inline constexpr Color card_bg(12, 26, 19, 245);
inline constexpr Color card_edge(79, 208, 138, 200);
inline constexpr Color card_rule(79, 208, 138, 120);

}	// namespace ui
