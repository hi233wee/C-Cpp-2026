#pragma once

#include "core/DEF.hpp"
#include "core/TYPE.hpp"
#include "ui/UI_TYPE.hpp"

#include <algorithm>


// UI 参数：只放常量。下面这些是「设计基准」（棋盘 1152 px 高时）的取值，
// 实际版面由 make_layout(w, h) 按窗口尺寸算出来。
// 这些数字是版面推导的中间量, 界面以外一律不该碰, 所以沉两层；make_layout 同级零前缀。
namespace ui::def
{

// ---------------------------------------------------------------- 基础量
inline constexpr f32 CELL     = 77.f;	// 一格像素
inline constexpr f32 OFFSET   = 37.f;	// 棋盘到窗口边的留白
inline constexpr f32 PANEL_W  = 277.f;	// 右侧面板基准宽

inline constexpr f32 PAD      = 16.f;	// 面板内边距，也是通用留白
inline constexpr f32 GAP      = 10.f;	// 控件之间的间隙
inline constexpr f32 ROW      = 34.f;	// 一行的高度
inline constexpr f32 BTN_H    = 44.f;	// 按钮高
inline constexpr f32 KNOB_R   = 8.f;	// 滑条圆点半径
inline constexpr f32 TRACK_H  = 4.f;	// 滑条轨道高

inline constexpr f32 STAR_R    = 2.2f;	// 星位半径
inline constexpr f32 PIECE_GAP = 2.f;	// 棋子半径相对格子的一半再内缩
inline constexpr f32 DOT_R     = 9.f;	// 轮次小棋子半径

inline constexpr ui16 FS_S    = 16;		// 小字
inline constexpr ui16 FS_M    = 18;		// 正文字
inline constexpr ui16 FS_L    = 20;		// 按钮 / 棋色
inline constexpr ui16 FS_XL   = 60;		// 终局大字

inline constexpr f32 PAD_CARD_X = 42.f;	// 终局卡片左右留白
inline constexpr f32 CARD_H     = 96.f;


// ---------------------------------------------------------------- 设计基准版面
inline constexpr f32 SIDE     = OFFSET * 2 + CELL * (SIZE - 1);	// 棋盘像素边长
inline constexpr f32 WINDOW_W = SIDE + PANEL_W;					// 初始窗口宽
inline constexpr f32 WINDOW_H = SIDE;							// 初始窗口高

// 缩放边界：面板宽下限 / 面板缩放系数上下限（只挡极端窗口）
inline constexpr f32 MIN_PANEL = 240.f;
inline constexpr f32 K_MIN     = 0.25f;
inline constexpr f32 K_MAX      = 4.00f;


// ---------------------------------------------------------------- 滑条范围
inline constexpr ui16 THINK_MIN  = 100;
inline constexpr ui16 THINK_MAX  = 7000;
inline constexpr ui16 THINK_STEP = 100;


// ---------------------------------------------------------------- 版面计算
// 一个基准（SIDE / PANEL_W / 下面这堆 PAD~FS_XL），加两个缩放参数：
//   kl = 左半棋盘边长 / 基准边长
//   kr = 右半面板可用宽高 / 基准，取两者较小值，保证字和控件塞得进去
inline constexpr Layout make_layout(cf32 w, cf32 h)
{
	Layout L;

	L.w = w;
	L.h = h;

	// 左：棋盘恒为正方形，边长 = min(窗口高, 窗口宽 - 面板下限)，窄窗兜底给 40%
	f32 side = std::min(h, w - MIN_PANEL);
	if (side < w * 0.4f) { side = w * 0.4f; }
	if (side < 1.f) { side = 1.f; }

	L.side  = side;
	L.panel = w - side;

	L.kl = side / SIDE;
	L.kr = std::clamp(std::min(h / SIDE, L.panel / PANEL_W), K_MIN, K_MAX);

	// 棋盘内部全部按 kl 等比
	L.cell    = CELL * L.kl;
	L.offset  = OFFSET * L.kl;
	L.star_r  = STAR_R * L.kl;
	L.piece_r = L.cell / 2.f - PIECE_GAP * L.kl;

	// 面板内部全部按 kr 等比
	L.pad     = PAD * L.kr;
	L.gap     = GAP * L.kr;
	L.row     = ROW * L.kr;
	L.btn_h   = BTN_H * L.kr;
	L.knob_r  = KNOB_R * L.kr;
	L.track_h = TRACK_H * L.kr;
	L.dot_r   = DOT_R * L.kr;

	L.fs_s  = cast_<ui16>(FS_S * L.kr + 0.5f);
	L.fs_m  = cast_<ui16>(FS_M * L.kr + 0.5f);
	L.fs_l  = cast_<ui16>(FS_L * L.kr + 0.5f);
	L.fs_xl = cast_<ui16>(FS_XL * L.kr + 0.5f);

	L.px = L.side + L.pad;
	L.pr = L.w - L.pad;

	L.title_y        = L.pad;
	L.turn_y         = L.title_y + L.pad + cast_<f32>(L.fs_m) + 8.f * L.kr;
	L.slider_label_y = L.turn_y + cast_<f32>(L.fs_m) + L.row + 12.f * L.kr;
	L.slider_y       = L.slider_label_y + L.row;
	L.stats_y        = L.slider_y + cast_<f32>(L.fs_m) + 22.f * L.kr;
	L.stats_row      = L.row;

	L.btn_row2_y = L.h - L.pad - L.btn_h + 2.f * L.kr;
	L.btn_row1_y = L.btn_row2_y - L.btn_h - L.gap;
	L.btn_w      = (L.pr - L.px - L.gap) / 2.f;

	L.slider_x0  = L.px;
	L.slider_x1  = L.pr;
	L.slider_hit = 14.f * L.kr;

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
