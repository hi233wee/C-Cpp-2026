#pragma once

#include "core/TYPE.hpp"

#include <SFML/Graphics.hpp>


// UI 里用到的 SFML 类型统一在这里起别名
using Color     = sf::Color;
using Vec2i     = sf::Vector2i;
using Vec2u     = sf::Vector2u;
using Vec2f     = sf::Vector2f;
using RectF     = sf::FloatRect;

using Vertex    = sf::Vertex;
using Circle    = sf::CircleShape;
using Rectangle = sf::RectangleShape;
using Convex    = sf::ConvexShape;

using Window    = sf::RenderWindow;
using Image     = sf::Image;
using Texture   = sf::Texture;
using Sprite    = sf::Sprite;
using Font      = sf::Font;
using Text      = sf::Text;
using String    = sf::String;


// 一次窗口尺寸解出来的全部版面量（随窗口缩放重算）
struct Layout
{
	f32 w = 0.f, h = 0.f;			// 窗口像素

	// 棋盘：永远是正方形，边长 side；在左区里居中
	f32 side = 0.f;
	f32 board_x = 0.f, board_y = 0.f;
	f32 cell = 0.f;					// 一格
	f32 offset = 0.f;				// 棋盘到左区边的留白
	f32 star_r = 0.f;
	f32 piece_r = 0.f;				// 棋子半径

	// 面板：右侧固定宽；竖版时挪到棋盘下面
	f32 panel = 0.f, panel_h = 0.f;
	f32 panel_x = 0.f, panel_y = 0.f;
	f32 kl = 1.f;					// 左半（棋盘）缩放：相对设计基准边长
	f32 kr = 1.f;					// 右半（面板）缩放：相对设计基准边长

	f32 pad = 0.f, gap = 0.f, row = 0.f, btn_h = 0.f;
	f32 knob_r = 0.f, track_h = 0.f;
	f32 px = 0.f, pr = 0.f;			// 面板左右边界

	f32 title_y = 0.f, turn_label_y = 0.f, turn_y = 0.f;
	f32 slider_label_y = 0.f, slider_y = 0.f;
	f32 stats_y = 0.f, stats_row = 0.f;
	f32 btn_row1_y = 0.f, btn_row2_y = 0.f, btn_w = 0.f;
	f32 hint_y = 0.f;

	f32 slider_x0 = 0.f, slider_x1 = 0.f, slider_hit = 0.f;

	f32 dot_r = 0.f;
	f32 card_h = 0.f, card_pad_x = 0.f;

	ui16 fs_s = 0, fs_m = 0, fs_l = 0, fs_title = 0, fs_xl = 0;
};
