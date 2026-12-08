#pragma once

#include "core/DEF.hpp"
#include "core/TYPE.hpp"
#include "ui/UI_TYPE.hpp"


// UI 参数：只放常量。版面尺寸全部由下面几个基础量推出来
namespace ui::def
{

// ---------------------------------------------------------------- 基础量
inline constexpr f32 CELL     = 77.f;	// 一格像素
inline constexpr f32 OFFSET   = 37.f;	// 棋盘到窗口边的留白
inline constexpr f32 PANEL_W  = 277.f;	// 右侧面板宽

inline constexpr f32 PAD      = 16.f;	// 面板内边距，也是通用留白
inline constexpr f32 GAP      = 10.f;	// 控件之间的间隙
inline constexpr f32 ROW      = 34.f;	// 一行的高度
inline constexpr f32 BTN_H    = 44.f;	// 按钮高
inline constexpr f32 KNOB_R   = 8.f;	// 滑条圆点半径
inline constexpr f32 TRACK_H  = 4.f;	// 滑条轨道高

inline constexpr ui16 FS_S    = 16;		// 小字
inline constexpr ui16 FS_M    = 18;		// 正文字
inline constexpr ui16 FS_L    = 20;		// 按钮 / 棋色
inline constexpr ui16 FS_XL   = 60;		// 终局大字


// ---------------------------------------------------------------- 版面
inline constexpr f32 SIDE     = OFFSET * 2 + CELL * (SIZE - 1);	// 棋盘像素边长
inline constexpr f32 WINDOW_W = SIDE + PANEL_W;
inline constexpr f32 WINDOW_H = SIDE;

inline constexpr f32 PX = SIDE + PAD;				// 面板文字左边界
inline constexpr f32 PR = SIDE + PANEL_W - PAD;		// 面板文字右边界

// 面板从上往下的四块：标题 / 轮次 / 滑条 / 统计
inline constexpr f32 TITLE_Y        = PAD;
inline constexpr f32 TURN_Y         = TITLE_Y + PAD + FS_M + 8.f;
inline constexpr f32 SLIDER_LABEL_Y = TURN_Y + FS_M + ROW + 12.f;
inline constexpr f32 SLIDER_Y       = SLIDER_LABEL_Y + ROW;
inline constexpr f32 STATS_Y        = SLIDER_Y + FS_M + 22.f;
inline constexpr f32 STATS_ROW      = ROW;

// 底部两个按钮一行（撤销 / 重开），让 AI 走独占一行
inline constexpr f32 BTN_ROW2_Y = WINDOW_H - PAD - BTN_H + 2.f;
inline constexpr f32 BTN_ROW1_Y = BTN_ROW2_Y - BTN_H - GAP;
inline constexpr f32 BTN_W      = (PR - PX - GAP) / 2.f;

// 滑条
inline constexpr f32 SLIDER_X0  = PX;
inline constexpr f32 SLIDER_X1  = PR;
inline constexpr f32 SLIDER_HIT = 14.f;		// 纵向命中范围，方便点

inline constexpr ui16 THINK_MIN  = 100;
inline constexpr ui16 THINK_MAX  = 7000;
inline constexpr ui16 THINK_STEP = 100;

inline constexpr f32 PAD_CARD_X = 42.f;		// 终局卡片左右留白
inline constexpr f32 CARD_H     = 96.f;


// ---------------------------------------------------------------- 配色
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

}
