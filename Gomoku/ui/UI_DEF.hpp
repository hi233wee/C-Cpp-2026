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

// html 的 @media 断点 880（602+16+190+36 再留 36 余量）只用来定初始窗口宽度；
// exe 实际横竖切换改成比较两种版面的棋盘大小，见 make_layout。
inline constexpr f32 CONTENT_W = OUTER * 2 + SIDE + STAGE_GAP + PANEL_BASE;
inline constexpr f32 COLUMN_MAX = CONTENT_W + px(36.f);

// 初始窗口比断点稍宽，保证以横版启动；棋盘 602 / 面板 190 的实际尺寸不变，
// 只是左右留白多一点，等同于 html 在大屏里居中的效果。
inline constexpr f32 WINDOW_W = COLUMN_MAX + px(40.f);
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

// 面板内部从上到下按 padding/gap/字号逐项相加 ≈386；再加 8 给字号取整和字形下沿留余量，
// 实测 392 时小窗下“手数”下沿仍会被按钮边框切掉，400 才有真正的间隙。
inline constexpr f32 PANEL_H  = px(400.f);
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
// 一个版面先只定棋盘 / 面板的位置和比例，剩下的内部尺寸统一由 finish_layout 算。
inline constexpr Layout finish_layout(Layout L)
{
	// 面板至少要装得下内部内容，否则最后一行统计会被按钮压住
	L.panel_h = std::max(L.panel_h, PANEL_H * L.kr);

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


// 横版：左右排。右栏按可用高度同比缩放（不封顶），棋盘吃左边剩余空间并垂直居中。
inline constexpr Layout make_horizontal(cf32 w, cf32 h)
{
	Layout L;
	L.w = w;
	L.h = h;

	f32 avail_w = std::max(1.f, w - OUTER * 2.f);
	f32 avail_h = std::max(1.f, h - OUTER * 2.f);

	// 除了按高度定右栏大小，还要保证面板内部内容塞得进 panel_h(=side)：
	// PANEL_BASE*kr + 内容高(PANEL_H*kr) 不能超过左区除外的宽度。
	// 这样小窗下右栏只会等比变小，不会把统计行挤到按钮下面。
	f32 kr = std::min(avail_h / SIDE,
		(avail_w - STAGE_GAP) / (PANEL_BASE + PANEL_H));
	f32 panel_w = PANEL_BASE * kr;
	f32 board_area = std::max(1.f, avail_w - panel_w - STAGE_GAP);
	f32 side = std::max(1.f, std::min(board_area, avail_h));

	L.side   = side;
	L.panel  = panel_w;
	L.panel_h = side;				// html .stage align-items: stretch

	L.board_x = OUTER + (board_area - side) / 2.f;
	L.board_y = OUTER + (avail_h - side) / 2.f;
	L.panel_x = w - OUTER - panel_w;
	L.panel_y = L.board_y;

	L.kl = side / SIDE;
	L.kr = kr;
	return finish_layout(L);
}


// 竖版：上下排。棋盘和面板按 html 的 602:386 比例一起缩到塞得下，
// 面板 width:100% 铺满，内部尺寸跟着整体 k 走；按钮 / 滑条横向拉开。
inline constexpr Layout make_vertical(cf32 w, cf32 h)
{
	Layout L;
	L.w = w;
	L.h = h;

	f32 avail_w = std::max(1.f, w - OUTER * 2.f);
	f32 avail_h = std::max(1.f, h - OUTER * 2.f);

	f32 k = std::max(0.1f, std::min(avail_w / SIDE,
		(avail_h - STAGE_GAP) / (SIDE + PANEL_H)));
	f32 side = SIDE * k;

	L.side   = side;
	L.panel  = avail_w;
	L.panel_h = PANEL_H * k;

	L.board_x = OUTER + (avail_w - side) / 2.f;
	L.board_y = OUTER;
	L.panel_x = OUTER;
	L.panel_y = L.board_y + side + STAGE_GAP;

	L.kl = k;
	L.kr = k;
	return finish_layout(L);
}


// 横竖不再按固定宽度切：把两种版面都算一遍，哪种棋盘更大就用哪种。
// 窄高窗口里横版棋盘会被右栏挤小，一旦小于竖版棋盘就立刻转竖版。
inline constexpr Layout make_layout(cf32 w, cf32 h)
{
	Layout horizontal = make_horizontal(w, h);
	Layout vertical   = make_vertical(w, h);
	return vertical.side > horizontal.side ? vertical : horizontal;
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

// html 画面里取出来的素材色（ui_art.hpp 用）
inline constexpr Color board_grain(47, 92, 62, 26);	// #2f5c3e @ 10%
inline constexpr Color stone_shadow(0, 0, 0, 71);	// rgba(0,0,0,.28)

inline constexpr Color dark_hi(122, 122, 122);		// #7a7a7a
inline constexpr Color dark_mid(43, 43, 43);			// #2b2b2b
inline constexpr Color dark_lo(5, 5, 5);				// #050505
inline constexpr Color dark_edge(127, 214, 162);		// #7fd6a2
inline constexpr Color light_hi(255, 255, 255);		// #ffffff
inline constexpr Color light_mid(240, 240, 240);		// #f0f0f0
inline constexpr Color light_lo(189, 189, 189);		// #bdbdbd
inline constexpr Color light_edge(168, 216, 184);	// #a8d8b8

inline constexpr Color dot_edge(74, 124, 89);		// #4a7c59
inline constexpr Color panel_edge(34, 58, 43);		// #223a2b
inline constexpr Color last_move(255, 209, 102);	// #ffd166
inline constexpr Color hover_dark(17, 17, 17, 87);	// #111 @ 34%
inline constexpr Color hover_light(255, 255, 255, 87);

}	// namespace ui
