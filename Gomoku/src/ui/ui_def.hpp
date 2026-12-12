#pragma once

#include "core/DEF.hpp"
#include "core/TYPE.hpp"
#include "ui/ui_type.hpp"

#include <algorithm>
#include <cmath>


// 只手改两个基准：左边棋盘 602、右边面板 200（html 最大化窗口实测像素）。
// 这两个基准只在**初始启动窗口**（WINDOW_W × WINDOW_H）下成立，也就是 k = 1 的参考画面：
// 启动窗口里棋盘 602×602、面板 200×602、面板内全部尺寸等于 html 的 CSS px。
// 任何窗口尺寸下的版面都由 layout.hpp 用 k = h / WINDOW_H 纯线性缩出来，没有上限也没有下限。
namespace ui
{

// ---------------------------------------------------------------- 两个手改基准
inline constexpr f32 BOARD_BASE = 602.f;	// 棋盘设计边长 (15 路时 35 + 38×14 + 35)
inline constexpr f32 PANEL_BASE = 200.f;	// 面板设计宽度 (html .panel width)

// 局面分缩字的**基准**字号（不是硬下限）：k = 1 时的最小字号。
// 实际下限由 layout.hpp 的 finish_layout 算出并存进 Layout::stats_score_fs_min：
//   max(1, floor(FS_SCORE_MIN × k))
// 为什么这个下限一定装得下 20 字符（i64 下限 "-9223372036854775808"）：
//   数值列宽 stats_val_w = (200 − 2×16 − 2×1 − 3.6×12) × k = 122.8k
//   20 字符在 10px 下实测 118.0px（em 比 11.80em），⇒ 122.8 − 118.0 = 4.8px 余量
//   比例缩放后 118.0k ≤ 122.8k 恒成立，余量恒 ≥ 4.8k。floor 只会让 fs_min ≤ 10k，
//   所以任意 k 都不需要再解析估算宽度，也不再需要绝对下限。
inline constexpr f32 FS_SCORE_MIN = 10.f;

inline constexpr f32 px(f32 v) { return v * PANEL_BASE / 200.f; }	// html 像素 → 当前基准

inline constexpr f32 OFFSET = BOARD_BASE * 35.f / 602.f;	// 棋盘边框到第一条线的留白
inline constexpr f32 CELL   = (BOARD_BASE - 2.f * OFFSET) / (SIZE - 1);	// 相邻两条线的距离, 随 SIZE 重算
inline constexpr f32 CELL_15 = BOARD_BASE * 38.f / 602.f;	// 15 路格距, 棋盘细节的比例基准

// html 在 15 路格距下标的尺寸 → 当前格距下的尺寸 (星位 / 棋子缝隙 / 最后一手点等)
inline constexpr f32 board_px(f32 v, cf32 cell) { return v * cell / CELL_15; }
inline constexpr f32 SIDE   = BOARD_BASE;					// 棋盘边长 (设计基准)

inline constexpr f32 STAGE_GAP = px(16.f);	// 棋盘与面板之间的缝
inline constexpr f32 OUTER     = px(18.f);	// 窗口四周留白 (.wrap padding)

// html 的 @media 断点 890（602+16+200+36 再留 36 余量）只用来定初始窗口宽度；
// exe 实际横竖切换改成比较两种版面的棋盘大小，见 layout.hpp 的 make_layout。
inline constexpr f32 CONTENT_W = OUTER * 2 + SIDE + STAGE_GAP + PANEL_BASE;	// 横版内容宽
inline constexpr f32 COLUMN_MAX = CONTENT_W + px(36.f);						// 横版的窗口最小宽

// 初始窗口 = k = 1 的参考画面宽一点点的余量：棋盘 602 / 面板 200 的实际尺寸不变，
// 只是左右留白多一点，等同于 html 在最大化窗口里居中的效果。
inline constexpr f32 WINDOW_W = COLUMN_MAX + px(40.f);	// 初始窗口宽 930
inline constexpr f32 WINDOW_H = OUTER * 2 + SIDE;		// 初始窗口高 638

// 横版唯一的缩放基准：k = h / WINDOW_H。638 是「18 + 602 + 18」，
// 所以 k = 1 时 panel_h = h − 2×OUTER = 602，与 html 最大化窗口逐项相等。
inline constexpr f32 SCALE_H = WINDOW_H;


// ---------------------------------------------------------------- 由基准推算的量
inline constexpr f32 PAD      = px(16.f);	// 面板内边距 (.panel padding)
inline constexpr f32 GAP      = px(14.f);	// 面板内大段间距 (.panel gap)
inline constexpr f32 ROW_GAP  = px(6.f);	// 段内小行距 (.row gap)
inline constexpr f32 BTN_GAP  = px(8.f);	// 按钮之间的缝 (.btns gap)

// 按钮高：html button 实测 39.5 = 13px 字 × line-height 1.5 (19.5) + 9px 上下 padding (18) + 边框 (2)
inline constexpr f32 BTN_H    = px(39.5f);

inline constexpr f32 KNOB_R   = px(8.f);	// 滑条圆钮半径
inline constexpr f32 TRACK_H  = px(4.f);	// 滑条轨道高

// 滑条行盒高：html input[type=range] 的控件盒实测 16px，4px 轨道在盒内垂直居中，
// 即轨道中线 = 行盒顶 + 8px。面板行距一律由这个盒高推出：
//   行盒顶 = 上一行底 + panel_row，滑条中线 = 行盒顶 + SLIDER_BOX_H/2，
//   下一行顶 = 行盒顶 + SLIDER_BOX_H + panel_gap。
// 不要再按「轨道高 + 额外补偿」两段式拼凑，那样会把中线算到行盒顶 +4。
inline constexpr f32 SLIDER_BOX_H = px(16.f);
inline constexpr f32 STAR_R   = px(3.4f);	// 棋盘星位半径
inline constexpr f32 PIECE_GAP = px(2.f);	// 棋子边到格线交点的空隙
inline constexpr f32 DOT_R    = px(9.f);	// 「轮到」圆点半径 (.dot 18px 直径)

// 棋盘细节 (html canvas 在 15 路下的像素值 → 按格距缩放)
inline constexpr f32 SHADOW_X   = px(1.2f);	// 棋子投影偏移 x
inline constexpr f32 SHADOW_Y   = px(1.8f);	// 棋子投影偏移 y
inline constexpr f32 LAST_R     = px(4.2f);	// 最后一手小圆点半径
inline constexpr f32 LAST_EDGE_W = px(1.f);	// 最后一手小圆点描边宽 (原 1.4px，减淡)

// 面板的自然内容高，全部是 headless 浏览器实测 .panel 的 height（CSS px）：
//   6 个子元素（标题 25.5 / 轮到 45 / 滑条 64 / 统计 84 / 按钮区 87~91 / 提示 18）
//   + 5 个 14px gap + 上下 padding 32 + 边框 2。
// 竖版比横版多 4px：@media 里 .btns 多了 margin-top:4px。
// 横版不用它（横版面板高 = 可用高，见 layout.hpp）：它是竖版「面板高 = 自然内容高」的锚点。
// 改动 padding / gap / 行高 / 按钮高任一参数，都要重新实测这个值。
inline constexpr f32 PANEL_H   = px(431.5f);	// 竖版自然内容高 (含 .btns margin-top)

inline constexpr f32 CARD_H   = px(66.5f);	// 终局卡片高 (.toast: 19px 字 ×1.5 + 18px 上下 padding + 边框)
inline constexpr f32 PAD_CARD_X = px(34.f);	// 终局卡片左右内边距
inline constexpr f32 CARD_TEXT_DY = px(0.f);	// 终局文字相对卡片中心的纵向偏移

// 字体标称字号（f32，不取整）。几何（行高 / 行距 / 字距）一律用这里的标称值算，
// 只有真正丢给 SFML 的那一瞬间才取整到 characterSize，再按 size / characterSize
// 反向补偿回标称尺寸（见 gui.hpp 的 text / text_center / text_size）。
// 这样 k < 1 时行高不会因为字号取整而系统性偏大（旧实现 h=200 时行盒交叠 1.18px 的根因）。
inline constexpr f32 FS_S     = px(12.f);	// 小字: 标签 / 统计 / 提示
inline constexpr f32 FS_M     = px(14.f);	// 中字: 轮到谁
inline constexpr f32 FS_L     = px(13.f);	// 按钮字
inline constexpr f32 FS_TITLE = px(17.f);	// 标题字 (.title)
inline constexpr f32 FS_XL    = px(19.f);	// 终局卡片字 (.toast)


// ---------------------------------------------------------------- 思考时间滑条刻度
// 100..7000 每 100 一档 (70 点)，7000..77000 每 1000 一档 (71 点)，
// 7000 共用 → 140 点 / 139 段（刻度 0..139），横竖版和网页都按同一组刻度换算。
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


// ---------------------------------------------------------------- 木纹参数 (ui.hpp 矢量绘制用)
// 这些参数的单位是**设计基准像素**（k = 1 时的棋盘像素），绘制时全部乘 board_k：
//   N_lines = floor(BOARD_BASE / GRAIN_STEP) = 86 条，行距 GRAIN_STEP × board_k，
//   振幅 GRAIN_AMP × board_k，相位扰动用索引 i（不随 k 变），所以任意 k 下木纹的相对
//   密度与原 602 纹理逐条对应（密度一致、不糊）。
inline constexpr ui32 GRAIN_STEP  = 7;		// 木纹每 7px 一条
inline constexpr f32  GRAIN_FREQ  = 0.07f;	// 木纹正弦扰动频率
inline constexpr f32  GRAIN_AMP   = 3.f;	// 木纹正弦扰动幅度
inline constexpr f32  GRAIN_PHASE = 40.f;	// 木纹右端相位偏移
inline constexpr ui32 GRAIN_LINES = cast_<ui32>(BOARD_BASE) / GRAIN_STEP;	// 86 条
inline constexpr ui32 GRAIN_SEG   = 24;		// 每条木纹折线的采样点数
inline constexpr ui32 GRAIN_VERTS = GRAIN_LINES * (GRAIN_SEG - 1) * 2;	// 一条 VertexArray 装下的顶点数
inline constexpr ui32 BOARD_ROUND = 10;		// 棋盘四角圆角半径（设计基准像素，绘制时 × board_k）

inline constexpr ui32 BALL_TEX_N = 128;			// 棋子纹理边长
inline constexpr f32 BALL_RADIUS_K = 0.46f;		// 棋子半径 / 纹理边长
inline constexpr f32 BALL_CENTER_K = 0.5f;		// 棋子圆心 / 纹理边长
inline constexpr f32 BALL_FX_K = 0.35f;			// 高光偏移 x / 棋子半径
inline constexpr f32 BALL_FY_K = 0.38f;			// 高光偏移 y / 棋子半径
inline constexpr f32 BALL_STROKE_K = 0.019f;		// 描边宽 / 纹理边长 (两色同宽，减淡)
inline constexpr f32 RAMP_DARK_MID = 0.45f;		// 黑棋渐变中段位置
inline constexpr f32 RAMP_LIGHT_MID = 0.55f;		// 白棋渐变中段位置
inline constexpr f32 RAMP_AA = 1.f;				// 棋子边缘抗锯齿过渡宽
inline constexpr f32 ALPHA_OPAQUE = 255.f;		// 不透明 alpha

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
inline constexpr Color dark_edge(168, 216, 184);		// 黑棋描边: 与白棋同色同宽，避免黑子上过亮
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
inline constexpr Color last_edge(10, 20, 16);			// 最后一手标记的描边 (html #0a1410)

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
// 对局结束 / AI 思考中：html button:disabled 是 opacity .4 叠在面板底上
inline constexpr Color btn_hot_off_bg(41, 101, 68);		// 禁用态 AI 按钮底
inline constexpr Color btn_hot_off_edge(47, 89, 65);	// 禁用态 AI 按钮描边
inline constexpr Color btn_hot_off_text(131, 154, 136);	// 禁用态 AI 按钮文字

// 终局
inline constexpr Color mask(6, 14, 10, 150);			// 压暗棋盘
inline constexpr Color card_bg(12, 26, 19, 245);		// 卡片底
inline constexpr Color card_edge(79, 208, 138, 200);	// 卡片描边

}	// namespace ui
