#pragma once

#include "core/DEF.hpp"
#include "core/TYPE.hpp"
#include "ui/ui_type.hpp"

#include <algorithm>


// html 的设计像素量, 版面计算见 ui/layout.hpp。
// 只手改两个基准：左边棋盘 602、右边面板 190（html 全屏实测像素）。
// 其余 PAD / 字号 / 按钮 / 间距全按 html 的像素比例从这两个数推出来，
// 所以改基准就能整版跟着走，不要再逐个调数字。
namespace ui
{

// ---------------------------------------------------------------- 两个手改基准
inline constexpr f32 BOARD_BASE = 602.f;	// 棋盘设计边长 (html canvas: 35 + 38×14 + 35)
inline constexpr f32 PANEL_BASE = 190.f;	// 面板设计宽度 (html .panel width)

inline constexpr f32 px(f32 v) { return v * PANEL_BASE / 190.f; }	// html 像素 → 当前基准

inline constexpr f32 CELL   = BOARD_BASE * 38.f / 602.f;	// 相邻两条线的距离
inline constexpr f32 OFFSET = BOARD_BASE * 35.f / 602.f;	// 棋盘边框到第一条线的留白
inline constexpr f32 SIDE   = BOARD_BASE;					// 棋盘边长 (设计基准)

inline constexpr f32 STAGE_GAP = px(16.f);	// 棋盘与面板之间的缝
inline constexpr f32 OUTER     = px(18.f);	// 窗口四周留白 (.wrap padding)

// html 的 @media 断点 880（602+16+190+36 再留 36 余量）只用来定初始窗口宽度；
// exe 实际横竖切换改成比较两种版面的棋盘大小，见 layout.hpp 的 make_layout。
inline constexpr f32 CONTENT_W = OUTER * 2 + SIDE + STAGE_GAP + PANEL_BASE;	// 横版内容宽
inline constexpr f32 COLUMN_MAX = CONTENT_W + px(36.f);						// 横版的窗口最小宽

// 初始窗口比断点稍宽，保证以横版启动；棋盘 602 / 面板 190 的实际尺寸不变，
// 只是左右留白多一点，等同于 html 在大屏里居中的效果。
inline constexpr f32 WINDOW_W = COLUMN_MAX + px(40.f);	// 初始窗口宽
inline constexpr f32 WINDOW_H = OUTER * 2 + SIDE;		// 初始窗口高


// ---------------------------------------------------------------- 由基准推算的量
inline constexpr f32 PAD      = px(16.f);	// 面板内边距 (.panel padding)
inline constexpr f32 GAP      = px(14.f);	// 面板内大段间距 (.panel gap)
inline constexpr f32 ROW_GAP  = px(6.f);	// 段内小行距 (.row gap)
inline constexpr f32 BTN_GAP  = px(8.f);	// 按钮之间的缝 (.btns gap)
inline constexpr f32 BTN_H    = px(40.f);	// 按钮高 (13px 字 + 9px 上下 padding + 边框)

inline constexpr f32 KNOB_R   = px(8.f);	// 滑条圆钮半径
inline constexpr f32 TRACK_H  = px(4.f);	// 滑条轨道高
inline constexpr f32 STAR_R   = px(3.4f);	// 棋盘星位半径
inline constexpr f32 PIECE_GAP = px(2.f);	// 棋子边到格线交点的空隙
inline constexpr f32 DOT_R    = px(9.f);	// 「轮到」圆点半径 (.dot 18px 直径)

// 面板高：内部从上到下按 padding/gap/字号逐项相加 ≈386；再加 8 给字号取整和字形下沿留余量，
// 实测 392 时小窗下「手数」下沿仍会被按钮边框切掉，400 才有真正的间隙。
inline constexpr f32 PANEL_H  = px(400.f);		// 面板最小高, 横版还要撑到与棋盘等高
inline constexpr f32 CARD_H   = px(64.f);		// 终局卡片高 (.toast: 19px 字 + 18px 上下 padding)
inline constexpr f32 PAD_CARD_X = px(34.f);		// 终局卡片左右内边距

inline constexpr ui16 FS_S     = cast_<ui16>(px(12.f) + 0.5f);	// 小字: 标签 / 统计 / 提示
inline constexpr ui16 FS_M     = cast_<ui16>(px(14.f) + 0.5f);	// 中字: 轮到谁
inline constexpr ui16 FS_L     = cast_<ui16>(px(13.f) + 0.5f);	// 按钮字
inline constexpr ui16 FS_TITLE = cast_<ui16>(px(17.f) + 0.5f);	// 标题字 (.title)
inline constexpr ui16 FS_XL    = cast_<ui16>(px(19.f) + 0.5f);	// 终局卡片字 (.toast)

}	// namespace ui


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
inline constexpr Color stone_b_fill(12, 14, 12);	// 黑棋子填充
inline constexpr Color stone_w_fill(238, 244, 238);	// 白棋子填充
inline constexpr Color stone_b_edge(90, 120, 100);	// 黑棋子描边
inline constexpr Color stone_w_edge(150, 190, 165);	// 白棋子描边

// 悬停虚影
inline constexpr Color ghost_b(0, 0, 0, 90);		// 黑棋悬停预览
inline constexpr Color ghost_w(255, 255, 255, 90);	// 白棋悬停预览
inline constexpr Color ghost_edge(0, 0, 0, 90);		// 悬停预览描边

// 按钮
inline constexpr Color btn_bg(27, 44, 35);			// 普通按钮底
inline constexpr Color btn_edge(44, 68, 54);		// 普通按钮描边
inline constexpr Color btn_hot_bg(79, 208, 138);	// 主按钮底 («让 AI 走»)
inline constexpr Color btn_hot_edge(55, 168, 108);	// 主按钮描边
inline constexpr Color btn_hot_text(6, 33, 15);		// 主按钮文字

// 滑条
inline constexpr Color track(34, 58, 44);		// 轨道底色
inline constexpr Color track_fill(79, 208, 138);	// 已选段与圆钮

// 终局遮罩
inline constexpr Color mask(6, 14, 10, 150);		// 压暗棋盘
inline constexpr Color card_bg(12, 26, 19, 245);	// 卡片底
inline constexpr Color card_edge(79, 208, 138, 200);	// 卡片描边
inline constexpr Color card_rule(79, 208, 138, 120);	// 卡片底部细线

// html 画面里取出来的素材色 (ui/art.hpp 用)
inline constexpr Color board_grain(47, 92, 62, 26);	// 棋盘木纹
inline constexpr Color stone_shadow(0, 0, 0, 71);	// 棋子投影

inline constexpr Color dark_hi(122, 122, 122);		// 黑棋渐变: 高光
inline constexpr Color dark_mid(43, 43, 43);		// 黑棋渐变: 中段
inline constexpr Color dark_lo(5, 5, 5);			// 黑棋渐变: 边缘
inline constexpr Color dark_edge(127, 214, 162);	// 黑棋描边
inline constexpr Color light_hi(255, 255, 255);		// 白棋渐变: 高光
inline constexpr Color light_mid(240, 240, 240);	// 白棋渐变: 中段
inline constexpr Color light_lo(189, 189, 189);		// 白棋渐变: 边缘
inline constexpr Color light_edge(168, 216, 184);	// 白棋描边

inline constexpr Color dot_edge(74, 124, 89);		// 「轮到」小圆点描边
inline constexpr Color panel_edge(34, 58, 43);		// 面板圆角描边
inline constexpr Color last_move(255, 209, 102);	// 最后一手的标记点心
inline constexpr Color hover_dark(17, 17, 17, 87);	// 黑棋悬停虚影
inline constexpr Color hover_light(255, 255, 255, 87);	// 白棋悬停虚影

}	// namespace ui
