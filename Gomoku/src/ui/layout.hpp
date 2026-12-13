#pragma once

#include "core/DEF.hpp"
#include "core/TYPE.hpp"
#include "ui/ui_def.hpp"
#include "ui/ui_type.hpp"

#include <algorithm>
#include <cmath>


namespace ui
{

// 一次窗口尺寸解出来的全部版面量 (随窗口缩放重算)
struct Layout
{
	f32 w = 0.f, h = 0.f;			// 逻辑窗口尺寸

	// 棋盘
	// 总体
	f32 board_k	= 0.f;				// 棋盘相对设计基准的缩放
	f32 board_x = 0.f;				// 棋盘左上角 x
	f32 board_y = 0.f;				// 棋盘左上角 y
	f32 board_cx	 = 0.f;			// 棋盘中心 x
	f32 board_cy	 = 0.f;			// 棋盘中心 y
	f32 board_side	 = 0.f;			// 棋盘边长
	f32 board_cell	 = 0.f;			// 相邻两条线的距离
	f32 board_offset = 0.f;			// 棋盘边框留白
	f32 board_star_r = 0.f;			// 星位半径
	f32 board_round  = 0.f;			// 棋盘四角圆角半径
	f32 board_line_w = 0.f;			// 棋盘网格线宽
	// 棋子
	f32 stone_r  = 0.f;				// 棋子半径
	f32 shadow_x = 0.f;				// 棋子投影偏移
	f32 shadow_y = 0.f;
	// 最后一手小圆点
	f32 last_r	  = 0.f;			// 最后一手小圆点半径
	f32 last_edge = 0.f;			// 最后一手小圆点描边宽

	// 面板
	// 总体
	f32 panel_k	= 0.f;				// 面板相对设计基准的缩放
	f32 panel_w = 0.f;				// 面板宽
	f32 panel_h = 0.f;				// 面板高
	f32 panel_x = 0.f;				// 面板左上角 x
	f32 panel_y = 0.f;				// 面板左上角 y
	f32 panel_cx	= 0.f;			// 面板中心 x
	f32 panel_cy	= 0.f;			// 面板中心 y
	f32 panel_pad	= 0.f;			// 面板内边距
	f32 panel_l		= 0.f;			// 面板内容左边界
	f32 panel_r		= 0.f;			// 面板内容右边界
	f32 panel_gap	= 0.f;			// 面板内大段间距
	f32 panel_row	= 0.f;			// 面板段内小行距
	f32 panel_round = 0.f;			// 面板圆角
	f32 panel_edge  = 0.f;			// 面版描边
	// 标题
	f32 title_cy = 0.f;				// 标题行中线
	f32 title_fs = 0.f;				// 标题字号 (标称值)
	// 轮到
	f32 turn_label_cy  = 0.f;		// 「轮到」标签行中线
	f32 turn_cy		   = 0.f;		// 棋子预览 + 棋色 行中线
	f32 turn_r		   = 0.f;		// 棋子预览半径
	f32 turn_text_x	   = 0.f;		// 棋色文字左边 x
	f32 turn_text_step = 0.f;		// 棋色文字固定字距
	f32 turn_label_fs  = 0.f;		// 标签字号 (标称值)
	f32 turn_fs		   = 0.f;		// 棋色字号 (标称值)
	// 滑条
	f32 slider_label_y = 0.f;		// 「AI 思考预算」标签行中线
	f32 slider_head_y  = 0.f;		// 「快 / 值 / 深」行中线
	f32 slider_cx	   = 0.f;		// 滑条中线 x
	f32 slider_cy	   = 0.f;		// 滑条中线 y
	f32 track_w		   = 0.f;		// 滑条轨道宽
	f32 track_h		   = 0.f;		// 滑条轨道高
	f32 track_x0	   = 0.f;		// 轨道视觉左端
	f32 track_x1	   = 0.f;		// 轨道视觉右端
	f32 slider_r	   = 0.f;		// 滑条圆钮半径
	f32 slider_box_h   = 0.f;		// 滑条行盒高
	f32 slider_x0	   = 0.f;		// 圆钮中心行程左端
	f32 slider_x1	   = 0.f;		// 圆钮中心行程右端
	f32 slider_hit	   = 0.f;		// 滑条点击判定的半高
	f32 slider_fs	   = 0.f;		// 滑条标签字号 (标称值)
	// 统计
	f32 stats_cy    = 0.f;			// 统计第一行中线
	f32 stats_row   = 0.f;			// 统计每行行高
	f32 stats_val_x = 0.f;			// 统计数值列左边 x
	f32 stats_val_w = 0.f;			// 统计数值列可用宽
	f32 stats_fs    = 0.f;			// 统计字号 (标称值)
	f32 stats_score_fs_min = 0.f;	// 局面分缩字的下限
	// 按钮
	f32 btn_cy1   = 0.f;			// 第一排按钮行中线 (撤销 / 重开)
	f32 btn_cy2   = 0.f;			// 第二排按钮行中线 (让 AI 走)
	f32 btn_lx1   = 0.f;			// 第一排左按钮中心 x
	f32 btn_rx1   = 0.f;			// 第一排右按钮中心 x
	f32 btn_cx2   = 0.f;			// 第二排按钮中心 x
	f32 btn_h	  = 0.f;			// 按钮高
	f32 btn_w1	  = 0.f;			// 第一排按钮的宽
	f32 btn_w2	  = 0.f;			// 第二排按钮的宽
	f32 btn_gap	  = 0.f;			// 按钮之间的缝
	f32 btn_round = 0.f;			// 按钮圆角
	f32 btn_edge  = 0.f;			// 按钮描边
	f32 btn_fs    = 0.f;			// 按钮字号 (标称值)
	// 提示
	f32 hint_cy = 0.f;				// 底部提示行中线
	f32 hint_fs = 0.f;				// 底部提示字号 (标称值)
	// 终局
	f32 card_cx	    = 0.f;			// 终局卡片中心 x
	f32 card_cy	    = 0.f;			// 终局卡片中心 y
	f32 card_w	    = 0.f;			// 终局卡片宽
	f32 card_h	    = 0.f;			// 终局卡片高
	f32 card_pad    = 0.f;			// 终局卡片左右内边距
	f32 card_round  = 0.f;			// 终局卡片圆角
	f32 card_edge   = 0.f;			// 终局卡片描边
	f32 card_text_y = 0.f;			// 终局卡片文字中线
	f32 card_fs     = 0.f;			// 终局卡片字号 (标称值)
};


inline constexpr f32 floor32(cf32 v)
{
	return cast_<f32>(cast_<ui32>(v > 0.f ? v : 0.f));
}


// 由已知棋盘 / 面板的位置和比例算剩下的
// 调用方的 k 要保证内容高 ≤ panel_h
inline constexpr Layout finish_layout(Layout L)
{
	// 棋盘内部
	L.board_round  = BOARD_ROUND	* L.board_k;
	L.board_cell   = CELL			* L.board_k;
	L.board_offset = OFFSET			* L.board_k;
	L.board_line_w = STROKE_W		* L.board_k;	// 网格线宽 1 × board_k
	L.board_star_r = board_px(STAR_R, L.board_cell);	// 星位半径随格距走
	L.stone_r	   = L.board_cell / 2.f - board_px(PIECE_GAP, L.board_cell);
	L.shadow_x  = board_px(SHADOW_X,	L.board_cell);
	L.shadow_y  = board_px(SHADOW_Y,	L.board_cell);
	L.last_r    = board_px(LAST_R,		L.board_cell);
	L.last_edge = board_px(STROKE_W, L.board_cell);
	L.board_cx = L.board_x + L.board_side / 2.f;
	L.board_cy = L.board_y + L.board_side / 2.f;

	// 面板总体
	L.panel_round	= PANEL_ROUND	* L.panel_k;
	L.panel_edge	= STROKE_W		* L.panel_k;
	L.panel_pad		= PAD			* L.panel_k;
	L.panel_gap		= GAP			* L.panel_k;
	L.panel_row		= ROW_GAP		* L.panel_k;
	L.panel_l  = L.panel_x + L.panel_pad + L.panel_edge;
	L.panel_r  = L.panel_x + L.panel_w - L.panel_pad - L.panel_edge;
	L.panel_cx = L.panel_x + L.panel_w / 2.f;
	L.panel_cy = L.panel_y + L.panel_h / 2.f;

	// 面板内部
	L.btn_h			= BTN_H			* L.panel_k;
	L.btn_gap		= BTN_GAP		* L.panel_k;
	L.btn_round		= BTN_ROUND		* L.panel_k;
	L.btn_edge		= STROKE_W		* L.panel_k;
	L.slider_r		= KNOB_R		* L.panel_k;
	L.track_h		= TRACK_H		* L.panel_k;
	L.slider_box_h	= SLIDER_BOX_H	* L.panel_k;
	L.turn_r		= DOT_R			* L.panel_k;

	// 字号 (标称值)
	L.title_fs      = FS_TITLE	* L.panel_k;
	L.turn_label_fs = FS_S		* L.panel_k;
	L.turn_fs       = FS_M		* L.panel_k;
	L.slider_fs     = FS_S		* L.panel_k;
	L.stats_fs      = FS_S		* L.panel_k;
	L.btn_fs        = FS_L		* L.panel_k;
	L.hint_fs       = FS_S		* L.panel_k;
	L.card_fs       = FS_XL		* L.panel_k;

	L.turn_text_x	 = L.panel_l + L.turn_r * 2.f + TURN_TEXT_GAP * L.panel_k;
	L.turn_text_step = L.turn_fs;	// 黑 / 白 / 棋 都按一格算 (1em)

	// 统计
	L.stats_val_x = L.panel_l + L.stats_fs * 3.6f;
	L.stats_val_w = L.panel_r - L.stats_val_x;

	// 局面分缩字下限
	// ui.hpp 里保留按实测宽度逐级缩字的循环作为安全网 (正常情况下第一个字节就通过)
	L.stats_score_fs_min = floor32(FS_SCORE_MIN * L.panel_k);
	if (L.stats_score_fs_min < 1.f) { L.stats_score_fs_min = 1.f; }

	// 上面从上往下排
	cf32 lh_title  = L.title_fs		 * 1.5f;
	cf32 lh_label  = L.turn_label_fs * 1.5f;
	cf32 lh_turn   = L.turn_fs		 * 1.5f;
	cf32 lh_slider = L.slider_fs	 * 1.5f;
	cf32 lh_hint   = L.hint_fs		 * 1.5f;

	f32 y = L.panel_y + L.panel_pad + L.panel_edge;	// 上沿也让开描边
	L.title_cy = y + lh_title / 2.f;

	y += lh_title + L.panel_gap;
	L.turn_label_cy = y + lh_label / 2.f;

	y += lh_label + L.panel_row;
	L.turn_cy = y + lh_turn / 2.f;

	y += lh_turn + L.panel_gap;
	L.slider_label_y = y + lh_slider / 2.f;

	y += lh_slider + L.panel_row;
	L.slider_head_y = y + lh_slider / 2.f;

	y += lh_slider + L.panel_row;
	L.slider_cy = y + L.slider_box_h / 2.f;

	y += L.slider_box_h + L.panel_gap;
	L.stats_row = L.stats_fs * 1.75f;
	L.stats_cy  = y + L.stats_row / 2.f;

	// 底部三行从下往上排
	L.hint_cy = L.panel_y + L.panel_h - L.panel_pad - L.panel_edge - lh_hint / 2.f;
	L.btn_cy2 = L.hint_cy - lh_hint / 2.f - L.panel_gap - L.btn_h / 2.f;
	L.btn_cy1 = L.btn_cy2 - L.btn_gap - L.btn_h;
	L.btn_w1  = (L.panel_r - L.panel_l - L.btn_gap) / 2.f;
	L.btn_w2  = L.panel_r - L.panel_l;
	L.btn_lx1 = L.panel_l + L.btn_w1 / 2.f;
	L.btn_rx1 = L.panel_l + L.btn_w1 + L.btn_gap + L.btn_w1 / 2.f;
	L.btn_cx2 = L.panel_l + L.btn_w2 / 2.f;

	// 滑条
	L.track_x0   = L.panel_l;
	L.track_x1   = L.panel_r;
	L.track_w    = L.track_x1 - L.track_x0;
	L.slider_x0  = L.track_x0 + L.slider_r;
	L.slider_x1  = L.track_x1 - L.slider_r;
	L.slider_cx  = (L.track_x0 + L.track_x1) / 2.f;
	L.slider_hit = SLIDER_HIT * L.panel_k;

	L.card_cx	  = L.board_cx;
	L.card_cy	  = L.board_cy;
	L.card_w	  = L.board_side - CARD_INSET * L.board_k;	// 运行时文字按这个上限裁
	L.card_h	  = CARD_H		* L.panel_k;
	L.card_pad    = PAD_CARD_X	* L.panel_k;
	L.card_round  = CARD_ROUND	* L.panel_k;
	L.card_edge   = CARD_EDGE_W * L.panel_k;
	L.card_text_y = L.card_cy + CARD_TEXT_DY * L.panel_k;

	return L;
}


// 横版
inline constexpr Layout make_horizontal(cf32 w, cf32 h)
{
	Layout L;
	L.w = w;
	L.h = h;

	// 按高缩放
	cf32 k = h / WINDOW_H;
	cf32 outer = OUTER   * k;
	cf32 gap = STAGE_GAP * k;

	cf32 avail_w = std::max(0.f, w - outer * 2.f);
	cf32 avail_h = std::max(0.f, h - outer * 2.f);

	// 面板
	cf32 panel_w = PANEL_BASE * k;
	cf32 panel_h = avail_h;

	// 棋盘
	cf32 side = std::min(avail_h, std::max(0.f, avail_w - panel_w - gap));

	// 整体水平居中
	cf32 stage_x = outer + std::max(0.f, (avail_w - (side + gap + panel_w)) / 2.f);

	// 面板顶天立地
	L.panel_w = panel_w;
	L.panel_h = panel_h;
	L.panel_x = stage_x + side + gap;
	L.panel_y = outer;

	// 棋盘在可用高内垂直居中
	L.board_side = side;
	L.board_x = stage_x;
	L.board_y = outer + std::max(0.f, (panel_h - side) / 2.f);

	L.board_k = side / BOARD_BASE;
	L.panel_k = k;
	return finish_layout(L);
}


// 竖版
inline constexpr Layout make_vertical(cf32 w, cf32 h)
{
	Layout L;
	L.w = w;
	L.h = h;

	// 按宽缩放
	f32 k = w / (OUTER * 2 + PANEL_W);
	cf32 outer = OUTER * k;
	cf32 gap = STAGE_GAP * k;

	cf32 avail_w = std::max(0.f, w - outer * 2.f);
	cf32 avail_h = std::max(0.f, h - outer * 2.f);

	// 面板
	cf32 panel_w = avail_w;
	cf32 panel_h = PANEL_H * k;

	// 棋盘
	f32 side = std::min(avail_w, std::max(0.f, avail_h - gap - panel_h));

	// 整体垂直居中
	cf32 stage_y = outer + std::max(0.f, (avail_h - (side + gap + panel_h)) / 2.f);

	// 面板横跨窗口
	L.panel_w = panel_w;
	L.panel_h = panel_h;
	L.panel_x = outer;
	L.panel_y = stage_y + side + gap;

	// 棋盘在可用宽内水平居中
	L.board_side = side;
	L.board_x = outer + std::max(0.f, (panel_w - side) / 2.f);
	L.board_y = stage_y;

	L.board_k = side / BOARD_BASE;
	L.panel_k = k;
	return finish_layout(L);
}


// 哪种棋盘更大就用哪种 (物理比较)
inline constexpr Layout make_layout(cf32 w, cf32 h)
{
	Layout horizontal = make_horizontal(w, h);
	Layout vertical   = make_vertical(w, h);
	return vertical.board_side > horizontal.board_side ? vertical : horizontal;
}

}	// namespace ui
