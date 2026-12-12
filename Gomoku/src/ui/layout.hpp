#pragma once

#include "core/DEF.hpp"
#include "core/TYPE.hpp"
#include "ui/ui_def.hpp"
#include "ui/ui_type.hpp"

#include <algorithm>
#include <cmath>


namespace ui
{

// 一次窗口尺寸解出来的全部版面量（随窗口缩放重算）。
//
// 纯线性约定（横版）：存在唯一的 k = h / WINDOW_H，**所有** f32 字段都是
//   field(h) = field(k = 1) × k
// 一个不漏——包括描边（panel_edge / btn_edge / card_edge / board_line_w）和字号标称值。
// 所以「相对关系」在任意窗口尺寸下与 k = 1 的参考画面（初始启动窗口 = html 最大化窗口）
// 逐项相等，只有整体尺寸变。唯一的例外是 stats_score_fs_min：它是 floor 出来的
// 整数字形下限（差 ≤ 1px），5 档实测 k = 0.5/1/1.5/2/2.5 时恰好也整比。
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
	f32 board_line_w = 0.f;			// 棋盘网格线宽 (1 × board_k)
	// 棋子
	f32 stone_r  = 0.f;				// 棋子半径
	f32 shadow_x = 0.f;				// 棋子投影偏移
	f32 shadow_y = 0.f;
	// 最后一手小圆点
	f32 last_r	  = 0.f;			// 最后一手小圆点半径
	f32 last_edge = 0.f;			// 最后一手小圆点描边宽

	// 面板
	// 总体
	f32 panel_k	= 0.f;				// 面板相对设计基准的缩放 (= k)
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
	f32 panel_edge  = 0.f;			// 面版描边 (1 × panel_k)
	// 标题
	f32 title_y	  = 0.f;			// 标题行中线
	f32 title_fs = 0.f;				// 标题字号 (标称值，不取整)
	// 轮到
	f32 turn_label_cy  = 0.f;		// 「轮到」标签行中线
	f32 turn_cy		   = 0.f;		// 棋子预览 + 棋色 行中线
	f32 turn_r		   = 0.f;		// 棋子预览半径
	f32 turn_text_x	   = 0.f;		// 棋色文字左边 x
	f32 turn_text_step = 0.f;		// 棋色文字固定字距
	f32 turn_label_fs = 0.f;		// 标签字号 (标称值)
	f32 turn_fs	   = 0.f;			// 棋色字号 (标称值)
	// 滑条
	f32 slider_label_y = 0.f;		// 「AI 思考预算」标签行中线
	f32 slider_head_y  = 0.f;		// 「快 / 值 / 深」行中线
	f32 slider_r	   = 0.f;		// 滑条圆钮半径
	f32 slider_w	   = 0.f;		// 滑条轨道宽
	f32 slider_h	   = 0.f;		// 滑条轨道高
	f32 slider_box_h   = 0.f;		// 滑条行盒高 (html range 控件 16px, 轨道在盒内居中)
	f32 slider_x0	   = 0.f;		// 圆钮中心行程左端 (= track_x0 + slider_r)
	f32 slider_x1	   = 0.f;		// 圆钮中心行程右端 (= track_x1 - slider_r)
	f32 track_x0	   = 0.f;		// 轨道视觉左端 (= panel_l, 与 html range 盒同宽)
	f32 track_x1	   = 0.f;		// 轨道视觉右端 (= panel_r)
	f32 slider_cx	   = 0.f;		// 滑条中线 x
	f32 slider_cy	   = 0.f;		// 滑条中线 y
	f32 slider_hit	   = 0.f;		// 滑条点击判定的半高
	f32 slider_fs	   = 0.f;		// 滑条标签字号 (标称值)
	// 统计
	f32 stats_cy    = 0.f;			// 统计第一行中线
	f32 stats_row   = 0.f;			// 统计每行行高
	f32 stats_val_x = 0.f;			// 统计数值列左边 x
	f32 stats_val_w = 0.f;			// 统计数值列可用宽 (= panel_r - stats_val_x)
	f32 stats_fs   = 0.f;			// 统计字号 (标称值)
	f32 stats_score_fs_min = 0.f;	// 局面分缩字的下限 = max(1, floor(FS_SCORE_MIN × k))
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
	f32 btn_edge  = 0.f;			// 按钮描边 (1 × panel_k)
	f32 btn_fs   = 0.f;				// 按钮字号 (标称值)
	// 提示
	f32 hint_y   = 0.f;				// 底部提示行中线
	f32 hint_fs = 0.f;				// 底部提示字号 (标称值)
	// 终局
	f32 card_cx	    = 0.f;			// 终局卡片中心 x
	f32 card_cy	    = 0.f;			// 终局卡片中心 y
	f32 card_w	    = 0.f;			// 终局卡片宽
	f32 card_h	    = 0.f;			// 终局卡片高
	f32 card_pad    = 0.f;			// 终局卡片左右内边距
	f32 card_round  = 0.f;			// 终局卡片圆角
	f32 card_edge   = 0.f;			// 终局卡片描边 (2 × panel_k)
	f32 card_text_y = 0.f;			// 终局卡片文字中线
	f32 card_fs    = 0.f;			// 终局卡片字号 (标称值)
};


// floor，但避免 <cmath> 的 std::floor 在 constexpr 上下文里不可用
inline constexpr f32 floor0(cf32 v)
{
	return cast_<f32>(cast_<ui32>(v > 0.f ? v : 0.f));
}


// 一个版面先只定棋盘 / 面板的位置和比例，剩下的内部尺寸统一由 finish_layout 算。
//
// 面板高度由调用方给定（横版铺满可用高 / 竖版按自然内容高），这里只负责在给定高度内排版：
// 上半部分从上沿顺序排，按钮和提示区从下沿反推贴底（等价 html .actions 的 margin-top:auto）。
// 调用方的 k 已保证内容高 ≤ panel_h，所以不会出现文字被裁。
inline constexpr Layout finish_layout(Layout L)
{
	// ---- 棋盘内部：全部按 board_k 等比（含圆角与线宽）----
	L.board_round  = cast_<f32>(BOARD_ROUND) * L.board_k;
	L.board_cell   = CELL * L.board_k;
	L.board_offset = OFFSET * L.board_k;
	L.board_line_w = px(1.f) * L.board_k;				// 网格线宽 1 × board_k
	L.board_star_r = board_px(STAR_R, L.board_cell);	// 星位半径随格距走
	L.stone_r = L.board_cell / 2.f - board_px(PIECE_GAP, L.board_cell);
	L.shadow_x = board_px(SHADOW_X, L.board_cell);
	L.shadow_y = board_px(SHADOW_Y, L.board_cell);
	L.last_r   = board_px(LAST_R, L.board_cell);
	L.last_edge = board_px(LAST_EDGE_W, L.board_cell);
	L.board_cx = L.board_x + L.board_side / 2.f;
	L.board_cy = L.board_y + L.board_side / 2.f;

	// ---- 面板内部：全部按 panel_k 等比，描边也乘 k（写死 1px 是旧版比例漂移的元凶）----
	L.panel_pad	 = PAD * L.panel_k;
	L.panel_gap	 = GAP * L.panel_k;
	L.panel_row	 = ROW_GAP * L.panel_k;
	L.btn_h		 = BTN_H * L.panel_k;
	L.btn_gap	 = BTN_GAP * L.panel_k;
	L.btn_round	 = px(7.f) * L.panel_k;
	L.btn_edge	 = px(1.f) * L.panel_k;
	L.slider_r	 = KNOB_R * L.panel_k;
	L.slider_h	 = TRACK_H * L.panel_k;
	L.slider_box_h = SLIDER_BOX_H * L.panel_k;
	L.turn_r	 = DOT_R * L.panel_k;
	L.panel_round = px(10.f) * L.panel_k;
	L.panel_edge  = px(1.f) * L.panel_k;

	// 字号一律存**标称值**，不取整：行高 / 行距 / 字距都用标称值算，几何严格线性。
	// 取整只发生在 gui.hpp 把字号交给 SFML 的一瞬间（并按 size / characterSize 补偿回来）。
	L.title_fs      = FS_TITLE * L.panel_k;
	L.turn_label_fs = FS_S * L.panel_k;
	L.turn_fs       = FS_M * L.panel_k;
	L.slider_fs     = FS_S * L.panel_k;
	L.stats_fs      = FS_S * L.panel_k;
	L.btn_fs        = FS_L * L.panel_k;
	L.hint_fs       = FS_S * L.panel_k;
	L.card_fs       = FS_XL * L.panel_k;

	// 内容左右边界还要让开面板描边 (html 是 border-box)，描边宽同样乘 k
	L.panel_l = L.panel_x + L.panel_pad + L.panel_edge;
	L.panel_r = L.panel_x + L.panel_w - L.panel_pad - L.panel_edge;
	L.panel_cx = L.panel_x + L.panel_w / 2.f;
	L.panel_cy = L.panel_y + L.panel_h / 2.f;

	L.turn_text_x = L.panel_l + L.turn_r * 2.f + px(9.f) * L.panel_k;
	L.turn_text_step = L.turn_fs;	// 黑 / 白 / 棋 都按一格算 (1em)

	// 统计两列：标签列 3.6em（与 html 同比例，CJK 1em/字 → 3 字标签永远塞得下），
	// 数值列吃掉剩下的宽：
	//   stats_val_x = panel_l + stats_fs × 3.6
	//   stats_val_w = panel_r − stats_val_x = (200 − 2×16 − 2×1 − 3.6×12) × k = 122.8k
	L.stats_val_x = L.panel_l + L.stats_fs * 3.6f;
	L.stats_val_w = L.panel_r - L.stats_val_x;

	// 局面分缩字下限，纯比例式：fs_min = max(1, floor(FS_SCORE_MIN × k))。
	// 不量字、不用解析 em 估算，理由（比例不变性已把「装得下」这件事证完）：
	//   k = 1 时数值列 122.8px、20 字符 @10px 实测 118.0px → 余量 4.8px；
	//   两者都是线性量，所以任意 k 下余量 ≥ 4.8k，floor 只会让 fs_min ≤ 10k，仍然装得下。
	// ui.hpp 里保留按实测宽度逐级缩字的循环作为安全网（正常情况下第一个字节就通过）。
	L.stats_score_fs_min = floor0(FS_SCORE_MIN * L.panel_k);
	if (L.stats_score_fs_min < 1.f) { L.stats_score_fs_min = 1.f; }

	// 面板内部从上往下排行，记的是每行的中线 (行高 1.5 倍字号, 同 html line-height)
	cf32 lh_title  = L.title_fs * 1.5f;
	cf32 lh_label  = L.turn_label_fs * 1.5f;
	cf32 lh_turn   = L.turn_fs * 1.5f;
	cf32 lh_slider = L.slider_fs * 1.5f;
	cf32 lh_hint   = L.hint_fs * 1.5f;

	f32 y = L.panel_y + L.panel_pad + L.panel_edge;		// 上沿也让开描边
	L.title_y = y + lh_title / 2.f;

	y += lh_title + L.panel_gap;
	L.turn_label_cy = y + lh_label / 2.f;

	y += lh_label + L.panel_row;
	L.turn_cy = y + lh_turn / 2.f;

	y += lh_turn + L.panel_gap;
	L.slider_label_y = y + lh_slider / 2.f;

	y += lh_slider + L.panel_row;
	L.slider_head_y = y + lh_slider / 2.f;

	// 滑条行：html 的 range 控件是 16px 高的行盒，4px 轨道在盒内垂直居中，
	// 所以轨道中线 = 行盒顶 + 8px（不是 + 轨道高 4）。行盒整高再加一个 .panel gap
	// 才到统计段，见 ui_def.hpp 的 SLIDER_BOX_H 说明。
	y += lh_slider + L.panel_row;
	L.slider_cy = y + L.slider_box_h / 2.f;

	y += L.slider_box_h + L.panel_gap;
	L.stats_row = L.stats_fs * 1.75f;
	L.stats_cy  = y + L.stats_row / 2.f;

	// 底部三行从面板下沿往上反推，保证提示和按钮永远贴着底
	L.hint_y     = L.panel_y + L.panel_h - L.panel_pad - L.panel_edge - lh_hint / 2.f;
	L.btn_cy2   = L.hint_y - lh_hint / 2.f - L.panel_gap - L.btn_h / 2.f;
	L.btn_cy1   = L.btn_cy2 - L.btn_gap - L.btn_h;
	L.btn_w1	  = (L.panel_r - L.panel_l - L.btn_gap) / 2.f;
	L.btn_w2	  = L.panel_r - L.panel_l;
	L.btn_lx1	  = L.panel_l + L.btn_w1 / 2.f;
	L.btn_rx1	  = L.panel_l + L.btn_w1 + L.btn_gap + L.btn_w1 / 2.f;
	L.btn_cx2	  = L.panel_l + L.btn_w2 / 2.f;

	// 滑条：轨道视觉长度 = 内容宽（html 里 input[type=range] 的盒宽），
	// 圆钮中心行程两端各内缩一个半径（html 原生拇指中心 = 轨道左+8 .. 轨道右−8，
	// 8 就是拇指半径）。事件换算与 hit 判定都用 slider_x0/x1，绘制用 track_x0/x1。
	L.track_x0   = L.panel_l;
	L.track_x1   = L.panel_r;
	L.slider_w   = L.track_x1 - L.track_x0;
	L.slider_x0  = L.track_x0 + L.slider_r;
	L.slider_x1  = L.track_x1 - L.slider_r;
	L.slider_cx  = (L.track_x0 + L.track_x1) / 2.f;
	L.slider_hit = px(14.f) * L.panel_k;

	L.card_cx	  = L.board_cx;
	L.card_cy	  = L.board_cy;
	L.card_w	  = L.board_side - px(36.f) * L.board_k;	// 运行时文字按这个上限裁
	L.card_h	  = CARD_H * L.panel_k;
	L.card_pad    = PAD_CARD_X * L.panel_k;
	L.card_round  = px(12.f) * L.panel_k;
	L.card_edge   = px(2.f) * L.panel_k;
	L.card_text_y = L.card_cy + CARD_TEXT_DY * L.panel_k;

	return L;
}


// 横版：左右排。**唯一基准**是 k = h / WINDOW_H（638 = 18 + 602 + 18）：
// 启动窗口下 k = 1，画面逐项等于 html 最大化窗口（棋盘 602、面板 200×602、面板内全 CSS px）。
// 之后任意窗口尺寸都是「全部线性量 × k」，一个不漏：没有上限、没有下限、没有 clamp，
// 所以相对关系（棋盘 : 缝 : 面板宽 = 602 : 16 : 200，面板内全部行距 / 字号比例）永远不变。
//
// 唯一保留的是**物理保护**（不是设计下限）：
//   · std::max(0.f, …) 防负数尺寸（窗口小于边距时退化成 0，不产生 NaN）
//   · 绘制层 setCharacterSize ≥ 1（SFML 硬要求）与尺寸 ≤ 0 时不画
//   · 版面二选一仍按棋盘大小比较（make_layout）
inline constexpr Layout make_horizontal(cf32 w, cf32 h)
{
	Layout L;
	L.w = w;
	L.h = h;

	cf32 k = h / SCALE_H;					// 唯一缩放基准
	cf32 outer = OUTER * k;
	cf32 gap = STAGE_GAP * k;

	cf32 avail_w = std::max(0.f, w - outer * 2.f);
	cf32 avail_h = std::max(0.f, h - outer * 2.f);	// = 602k

	// ---- 面板：宽 = PANEL_BASE × k，高 = 可用高（铺满，= 602k）----
	cf32 panel_w = PANEL_BASE * k;
	cf32 panel_h = avail_h;

	// ---- 棋盘：左区最大正方形，无上限无下限 ----
	// 只受「左区宽」（avail_w − 面板宽 − 缝）与「可用高」两个物理约束，
	// 两者都是线性量，所以 min 的结果也严格线性。
	cf32 area = std::max(0.f, avail_w - panel_w - gap);
	cf32 side = std::min(area, panel_h);

	// ---- 横向：棋盘 + 缝 + 面板作为整体水平居中（对齐 html .wrap 的 justify-content:center）----
	cf32 stage_x = outer + std::max(0.f, (avail_w - (side + gap + panel_w)) / 2.f);

	// ---- 纵向：面板顶天立地，棋盘在可用高内垂直居中 ----
	// 面板是「铺满整列的容器」(panel_y = outer, panel_h = avail_h)，棋盘是左列里的正方形：
	// 让它在这列高度里居中才是正的。side == avail_h（棋盘吃满高度）时居中量为 0。
	L.board_side = side;
	L.panel_w = panel_w;
	L.panel_h = panel_h;
	L.board_x = stage_x;
	L.board_y = outer + std::max(0.f, (panel_h - side) / 2.f);
	L.panel_x = stage_x + side + gap;
	L.panel_y = outer;

	L.board_k = side / SIDE;
	L.panel_k = k;
	return finish_layout(L);
}


// 竖版：上下排。面板按自然内容高 PANEL_H（html .panel height:auto），棋盘 = min(宽度, 剩余高)。
// 与横版一样**不封顶 602**、面板宽度跟随棋盘（html 竖版 panel 与 canvas 等宽）。
inline constexpr Layout make_vertical(cf32 w, cf32 h)
{
	Layout L;
	L.w = w;
	L.h = h;

	cf32 avail_w = std::max(0.f, w - OUTER * 2.f);
	cf32 avail_h = std::max(0.f, h - OUTER * 2.f);

	// 宽度是竖版棋盘的第一个瓶颈，第二个是「面板按自然高 PANEL_H 排完之后剩下的高」，
	// 取两者小的。**不再封顶 602**：竖版大窗（如 900×1200）棋盘可以比设计基准大，与横版一致。
	f32 side = std::min(avail_w, std::max(0.f, avail_h - STAGE_GAP - PANEL_H));

	// 面板高：优先自然高；窗口矮到「棋盘 + 缝 + 自然高面板」放不下时才等比缩。
	// k 的上限 1 不是「设计下限兜底」，而是 html 的 height:auto 语义——面板不会长过
	// 自然内容高，多出来的高由整体居中吸收。压低方向不设下限（可为 0，不裁字只退化）。
	f32 room = std::max(0.f, avail_h - STAGE_GAP - side);
	f32 k = (room < PANEL_H) ? (room / PANEL_H) : 1.f;

	L.board_side = side;
	L.panel_w = side;			// html 竖版 .panel width:100% —— 与 canvas 等宽
	L.panel_h = PANEL_H * k;

	// 整体在 .wrap 里垂直居中 (html justify-content:center)
	cf32 top = OUTER + std::max(0.f, (avail_h - (side + STAGE_GAP + L.panel_h)) / 2.f);

	L.board_x = OUTER + (avail_w - side) / 2.f;
	L.board_y = top;
	L.panel_x = OUTER + (avail_w - L.panel_w) / 2.f;
	L.panel_y = L.board_y + side + STAGE_GAP;

	L.board_k = side / SIDE;
	L.panel_k = k;
	return finish_layout(L);
}


// 哪种棋盘更大就用哪种（物理比较，不是设计下限）
inline constexpr Layout make_layout(cf32 w, cf32 h)
{
	Layout horizontal = make_horizontal(w, h);
	Layout vertical   = make_vertical(w, h);
	return vertical.board_side > horizontal.board_side ? vertical : horizontal;
}

}	// namespace ui
