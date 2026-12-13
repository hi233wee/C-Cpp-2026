#pragma once

#include "core/DEF.hpp"
#include "core/TYPE.hpp"
#include "ui/ui_type.hpp"

#include <algorithm>
#include <cmath>


// 只手改两个BASE (我大概不会改了)
namespace ui
{
inline constexpr f32 BOARD_BASE = 602.f;	// 棋盘设计边长
inline constexpr f32 PANEL_BASE = 200.f;	// 面板设计宽度


// 局面分缩字的基准字号 (不是下限)
inline constexpr f32 FS_SCORE_MIN = 10.f;

inline constexpr f32 px(f32 v) { return v * PANEL_BASE / 200.f; }	// html 像素 → 当前基准

inline constexpr f32 OFFSET  = BOARD_BASE * 35.f / 602.f;					// 棋盘边框到第一条线的留白
inline constexpr f32 CELL    = (BOARD_BASE - 2.f * OFFSET) / (SIZE - 1);	// 相邻两条线的距离, 随 SIZE 重算
inline constexpr f32 CELL_15 = BOARD_BASE * 38.f / 602.f;					// 15 路格距, 棋盘细节的比例基准

// html 在 15 路格距下标的尺寸 → 当前格距下的尺寸 (星位 / 棋子缝隙 / 最后一手点等)
inline constexpr f32 board_px(f32 v, cf32 cell) { return v * cell / CELL_15; }


inline constexpr f32 STAGE_GAP		= px(16.f);		// 棋盘与面板之间的缝
inline constexpr f32 OUTER			= px(18.f);		// 窗口四周留白

inline constexpr f32 STROKE_W		= px(1.f);		// 1px 线宽 (网格线 / 各描边共用)

inline constexpr f32 STAR_R			= px(3.4f);		// 棋盘星位半径
inline constexpr f32 PIECE_GAP		= px(2.f);		// 棋子边到格线交点的空隙
inline constexpr f32 SHADOW_X		= px(1.2f);		// 棋子投影偏移 x
inline constexpr f32 SHADOW_Y		= px(1.8f);		// 棋子投影偏移 y
inline constexpr f32 LAST_R			= px(4.2f);		// 最后一手小圆点半径

inline constexpr f32 PANEL_W		= px(570.f);	// 竖版自然内容宽
inline constexpr f32 PANEL_H		= px(431.5f);	// 竖版自然内容高
inline constexpr f32 PAD			= px(16.f);		// 面板内边距
inline constexpr f32 GAP			= px(14.f);		// 面板内大段间距
inline constexpr f32 ROW_GAP		= px(6.f);		// 段内小行距
inline constexpr f32 PANEL_ROUND	= px(10.f);		// 面板圆角
inline constexpr f32 DOT_R			= px(9.f);		// 「轮到」预览半径
inline constexpr f32 TURN_TEXT_GAP	= px(9.f);		// 棋子预览到棋色文字的缝
inline constexpr f32 KNOB_R			= px(8.f);		// 滑条圆钮半径
inline constexpr f32 TRACK_H		= px(4.f);		// 滑条轨道高
inline constexpr f32 SLIDER_BOX_H	= px(16.f);		// 滑条行盒高
inline constexpr f32 SLIDER_HIT		= px(14.f);		// 滑条点击判定的半高
inline constexpr f32 BTN_GAP		= px(8.f);		// 按钮之间的缝
inline constexpr f32 BTN_H			= px(39.5f);	// 按钮高
inline constexpr f32 BTN_ROUND		= px(7.f);		// 按钮圆角
inline constexpr f32 FS_S			= px(12.f);		// 小字: 标签 / 统计 / 提示
inline constexpr f32 FS_M			= px(14.f);		// 中字: 轮到谁
inline constexpr f32 FS_L			= px(13.f);		// 按钮字
inline constexpr f32 FS_TITLE		= px(17.f);		// 标题字

inline constexpr f32 CARD_H			= px(66.5f);	// 终局卡片高
inline constexpr f32 CARD_INSET		= px(36.f);		// 终局卡片两侧相对棋盘的内缩
inline constexpr f32 CARD_ROUND		= px(12.f);		// 终局卡片圆角
inline constexpr f32 CARD_EDGE_W	= px(2.f);		// 终局卡片描边宽
inline constexpr f32 PAD_CARD_X		= px(34.f);		// 终局卡片左右内边距
inline constexpr f32 CARD_TEXT_DY	= px(0.f);		// 终局文字相对卡片中心的纵向偏移
inline constexpr f32 FS_XL			= px(19.f);		// 终局卡片字


inline constexpr f32 CONTENT_W  = OUTER * 2 + BOARD_BASE + STAGE_GAP + PANEL_BASE;	// 横版内容宽
inline constexpr f32 COLUMN_MAX = CONTENT_W + px(36.f);								// 横版的窗口最小宽

inline constexpr f32 WINDOW_W = COLUMN_MAX + px(40.f);	// 初始窗口宽 930
inline constexpr f32 WINDOW_H = OUTER * 2 + BOARD_BASE;	// 初始窗口高 638

inline constexpr f32 WINDOW_MIN_W = px(77.f);	// 窗口最小宽
inline constexpr f32 WINDOW_MIN_H = px(77.f);	// 窗口最小高


inline constexpr ui16 THINK_TICK_SPLIT = 69;	// 7000 ms 对应的刻度
inline constexpr ui16 THINK_TICK_MAX   = 139;	// 77000 ms 对应的刻度
inline constexpr ui32 THINK_MID        = 7000;	// 两段的分界值
inline constexpr ui16 THINK_HI_STEP    = 1000;	// 高段步长


inline constexpr ui32 think_from_tick(ui16 tick)
{
	ui16 const t = std::min(tick, THINK_TICK_MAX);
	if (t <= THINK_TICK_SPLIT) { return THINK_MIN + cast_<ui32>(t) * THINK_STEP; }
	return THINK_MID + cast_<ui32>(t - THINK_TICK_SPLIT) * THINK_HI_STEP;
}

inline constexpr ui16 tick_from_think(ui32 ms)
{
	if (ms <= THINK_MID)
	{
		ui32 const rel = ms > THINK_MIN ? ms - THINK_MIN : 0u;
		ui32 const t = (rel + THINK_STEP / 2) / THINK_STEP;
		return cast_<ui16>(std::min(t, cast_<ui32>(THINK_TICK_SPLIT)));
	}

	ui32 const t = THINK_TICK_SPLIT + (ms - THINK_MID + THINK_HI_STEP / 2) / THINK_HI_STEP;
	return cast_<ui16>(std::min(t, cast_<ui32>(THINK_TICK_MAX)));
}


inline constexpr f32  GRAIN_STEP  = 7;		// 木纹每 7px 一条
inline constexpr f32  GRAIN_FREQ  = 0.07f;	// 木纹正弦扰动频率
inline constexpr f32  GRAIN_AMP   = 3.f;	// 木纹正弦扰动幅度
inline constexpr f32  GRAIN_PHASE = 40.f;	// 木纹右端相位偏移
inline constexpr ui32 GRAIN_LINES = cast_<ui32>(BOARD_BASE / GRAIN_STEP);	// 86 条
inline constexpr ui32 GRAIN_SEG   = 24;		// 每条木纹折线的采样点数
inline constexpr ui32 GRAIN_VERTS = GRAIN_LINES * (GRAIN_SEG - 1) * 2;	// 一条 VertexArray 装下的顶点数
inline constexpr f32  BOARD_ROUND = 10;		// 棋盘四角圆角半径

inline constexpr ui32 BALL_TEX_N	= 128;		// 棋子纹理边长
inline constexpr f32 BALL_RADIUS_K	= 0.46f;	// 棋子半径 / 纹理边长
inline constexpr f32 BALL_CENTER_K	= 0.5f;		// 棋子圆心 / 纹理边长
inline constexpr f32 BALL_FX_K		= 0.35f;	// 高光偏移 x / 棋子半径
inline constexpr f32 BALL_FY_K		= 0.38f;	// 高光偏移 y / 棋子半径
inline constexpr f32 BALL_STROKE_K	= 0.019f;	// 描边宽 / 纹理边长
inline constexpr f32 RAMP_DARK_MID	= 0.45f;	// 黑棋渐变中段位置
inline constexpr f32 RAMP_LIGHT_MID = 0.55f;	// 白棋渐变中段位置
inline constexpr f32 RAMP_AA		= 1.f;		// 棋子边缘抗锯齿过渡宽
inline constexpr f32 ALPHA_OPAQUE	= 255.f;	// 不透明 alpha

}	// namespace ui


// 颜色
namespace ui
{

// 窗口
inline constexpr Color window_bg(16, 29, 22);			// 窗口底色

// 文字 (标题 / 统计 / 提示共用)
inline constexpr Color ink(214, 234, 217);				// 主文字
inline constexpr Color dim(123, 154, 133);				// 次要文字
inline constexpr Color accent(79, 208, 138);			// 强调色

// 棋盘
inline constexpr Color board_bg(30, 61, 42);			// 棋盘底
inline constexpr Color grid(85, 148, 107);				// 棋盘线 + 星位
inline constexpr Color board_grain(47, 92, 62, 26);		// 棋盘木纹

// 棋子
inline constexpr Color dark_hi(122, 122, 122);			// 黑棋渐变: 高光
inline constexpr Color dark_mid(43, 43, 43);			// 黑棋渐变: 中段
inline constexpr Color dark_lo(5, 5, 5);				// 黑棋渐变: 边缘
inline constexpr Color dark_edge(168, 216, 184);		// 黑棋描边
inline constexpr Color light_hi(255, 255, 255);			// 白棋渐变: 高光
inline constexpr Color light_mid(240, 240, 240);		// 白棋渐变: 中段
inline constexpr Color light_lo(189, 189, 189);			// 白棋渐变: 边缘
inline constexpr Color light_edge(168, 216, 184);		// 白棋描边

// 棋子投影 + 悬停虚影
inline constexpr Color stone_shadow(0, 0, 0, 71);		// 棋子投影
inline constexpr Color hover_dark(17, 17, 17, 87);		// 黑棋悬停虚影
inline constexpr Color hover_light(255, 255, 255, 87);	// 白棋悬停虚影

// 最后一手标记
inline constexpr Color last_fill(255, 209, 102);		// 最后一手标记的点心
inline constexpr Color last_edge(10, 20, 16);			// 最后一手标记的描边

// 面板
inline constexpr Color panel_bg(16, 29, 22);			// 面板底
inline constexpr Color panel_edge(34, 58, 43);			// 面板描边

// 滑条
inline constexpr Color track(34, 58, 44);				// 轨道底色
inline constexpr Color track_fill(79, 208, 138);		// 已选段与圆钮

// 按钮
inline constexpr Color btn_bg(27, 44, 35);				// 普通按钮底
inline constexpr Color btn_edge(44, 68, 54);			// 普通按钮描边
inline constexpr Color btn_hover_bg(36, 56, 43);		// 普通按钮悬停底
inline constexpr Color btn_hover_edge(58, 92, 71);		// 普通按钮悬停描边
inline constexpr Color btn_hot_bg(79, 208, 138);		// AI 按钮底
inline constexpr Color btn_hot_edge(55, 168, 108);		// AI 按钮描边
inline constexpr Color btn_hot_hover(111, 224, 164);	// AI 按钮悬停底
inline constexpr Color btn_hot_text(6, 33, 15);			// AI 按钮文字
// 对局结束 / AI 思考中
inline constexpr Color btn_hot_off_bg(41, 101, 68);		// 禁用态 AI 按钮底
inline constexpr Color btn_hot_off_edge(47, 89, 65);	// 禁用态 AI 按钮描边
inline constexpr Color btn_hot_off_text(131, 154, 136);	// 禁用态 AI 按钮文字

// 终局
inline constexpr Color mask(6, 14, 10, 150);			// 压暗棋盘
inline constexpr Color card_bg(12, 26, 19, 245);		// 卡片底
inline constexpr Color card_edge(79, 208, 138, 200);	// 卡片描边

}	// namespace ui
