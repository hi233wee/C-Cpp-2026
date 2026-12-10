#pragma once

#include "core/DEF.hpp"
#include "core/TYPE.hpp"
#include "ui/ui_def.hpp"
#include "ui/ui_type.hpp"

#include <algorithm>


namespace ui
{

// 一次窗口尺寸解出来的全部版面量（随窗口缩放重算）
struct Layout
{
	f32 w = 0.f, h = 0.f;			// 逻辑窗口尺寸

	// 棋盘
	f32 side = 0.f;					// 棋盘边长
	f32 board_x = 0.f;				// 棋盘左上角 x
	f32 board_y = 0.f;				// 棋盘左上角 y
	f32 cell = 0.f;					// 相邻两条线的距离
	f32 offset = 0.f;				// 棋盘边框到第一条线的留白
	f32 star_r = 0.f;				// 星位半径
	f32 piece_r = 0.f;				// 棋子半径

	// 面板
	f32 panel = 0.f;				// 面板宽
	f32 panel_h = 0.f;				// 面板高
	f32 panel_x = 0.f;				// 面板左上角 x
	f32 panel_y = 0.f;				// 面板左上角 y
	f32 kl = 1.f;					// 棋盘相对设计基准的缩放
	f32 kr = 1.f;					// 面板相对设计基准的缩放

	f32 pad = 0.f;					// 面板内边距
	f32 gap = 0.f;					// 面板内大段间距
	f32 row = 0.f;					// 段内小行距
	f32 btn_h = 0.f;				// 按钮高
	f32 knob_r = 0.f;				// 滑条圆钮半径
	f32 track_h = 0.f;				// 滑条轨道高
	f32 px = 0.f;					// 面板内容左边界
	f32 pr = 0.f;					// 面板内容右边界

	f32 title_y = 0.f;				// 标题行顶
	f32 turn_label_y = 0.f;			// 「轮到」标签行顶
	f32 turn_y = 0.f;				// 轮到谁（圆点 + 棋色）行顶
	f32 slider_label_y = 0.f;		// 「AI 思考预算」标签行顶
	f32 slider_y = 0.f;				// 滑条中线
	f32 stats_y = 0.f;				// 统计第一行行顶
	f32 stats_row = 0.f;			// 统计每行行高
	f32 btn_row1_y = 0.f;			// 第一排按钮（撤销 / 重开）行顶
	f32 btn_row2_y = 0.f;			// 第二排按钮（让 AI 走）行顶
	f32 btn_w = 0.f;				// 第一排单个按钮的宽
	f32 hint_y = 0.f;				// 底部提示行顶

	f32 slider_x0 = 0.f;			// 滑条左端
	f32 slider_x1 = 0.f;			// 滑条右端
	f32 slider_hit = 0.f;			// 滑条点击判定的半高

	f32 dot_r = 0.f;				// 「轮到」小圆点半径
	f32 card_h = 0.f;				// 终局卡片高
	f32 card_pad_x = 0.f;			// 终局卡片左右内边距

	ui16 fs_s = 0;					// 小字字号: 标签 / 统计 / 提示
	ui16 fs_m = 0;					// 中字字号: 轮到谁
	ui16 fs_l = 0;					// 按钮字号
	ui16 fs_title = 0;				// 标题字号
	ui16 fs_xl = 0;					// 终局卡片字号
};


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

	// 面板内部从上到下的行位，全部由上一行的字号推
	L.title_y        = L.panel_y + L.pad;
	L.turn_label_y   = L.title_y + cast_<f32>(L.fs_title) * 1.5f + L.gap;
	L.turn_y         = L.turn_label_y + cast_<f32>(L.fs_s) * 1.5f + L.row;
	L.slider_label_y = L.turn_y + cast_<f32>(L.fs_m) * 1.5f + L.gap;
	L.slider_y       = L.slider_label_y + cast_<f32>(L.fs_s) * 1.5f + L.row + L.track_h;
	L.stats_y        = L.slider_y + px(18.f) * L.kr + L.gap;
	L.stats_row      = cast_<f32>(L.fs_s) * 1.75f;

	// 底部三行从面板下沿往上反推，保证提示和按钮永远贴着底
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

}	// namespace ui
