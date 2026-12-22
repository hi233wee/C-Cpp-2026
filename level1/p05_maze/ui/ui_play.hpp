#pragma once

#include "../../common/console.hpp"
#include "../maze_common.hpp"
#include "maze_ui.hpp"

#include <cstdio>
#include <cstdlib>

#include <conio.h>
#include <windows.h>


namespace _maze_
{

namespace _ui_
{

// 绘制迷宫
inline void draw_maze()
{
	for (i32 y = 0; y < maze_H; y++)
	{
		_con_::gotoxy(0 + OX, y + OY);

		for (i32 x = 0; x < maze_W; x++)
			switch (maze[y][x])
			{
			case 35: _con_::set_color(BG_A, wall_A); std::fputs("█", stdout); break; // '#'
			case 55: _con_::set_color(BG_A, wall_A); std::fputs("▒", stdout); break; // '7'
			case 32: _con_::set_color(BG_A,   BG_A); std::putchar(32);        break; // ' '
			case 83: _con_::set_color(BG_A,     10); std::putchar(83);        break; // 'S'
			case 69: _con_::set_color(BG_A,     12); std::putchar(69);        break; // 'E'
			}
	}
}


// 开始
inline void start_play()
{
	_con_::clear_screen();

	// 放大缓冲区 //
	_con_::set_size(maze_W, maze_H + 2, min_W, min_H);
	_con_::get_size(_con_::C_col, _con_::C_row);

	// 计算偏移 //
	OX = (_con_::C_col - maze_W) / 2;
	OY = (_con_::C_row - maze_H) / 2 - 1;

	// 底部导航 //
	_con_::gotoxy((_con_::C_col - 45) / 2, _con_::C_row - 2);
	_con_::set_color(BG_A, wall_A);
	std::printf("↑↓←→ w/s/a/d 移动 | esc 退出 | S 入口  E 出口 "); // 45 格

	// 迷宫, 开! //
	draw_maze();
}


// 打印玩家
inline void put_player(i32 px, i32 py)
{
	_con_::gotoxy(px + OX, py + OY); _con_::set_color(BG_A, player_A);
	std::putchar(player);
}


// 打印一格地图
inline void put_cell(i32 px, i32 py)
{
	_con_::gotoxy(px + OX, py + OY);

	switch (maze[py][px])
	{
	case 83: _con_::set_color(BG_A,     10); std::putchar(83);        break; // 'S'
	case 55: _con_::set_color(BG_A, wall_A); std::fputs("▒", stdout); break; // '7'
	case 32: _con_::set_color(BG_A,   BG_A); std::putchar(32);        break; // ' '
	}
}


// 接收方向	// 返回是否退出
inline bool get_dir(i32 &dx, i32 &dy)
{
	i32 key = _getch();
	if (key == 27) { return false; }

	// 方向 //
	dx = 0, dy = 0;

	switch (key)
	{
	case 119: case 87: dy = -1; break; // 'w' 'W'
	case 115: case 83: dy =  1; break; // 's' 'S'
	case  97: case 65: dx = -1; break; // 'a' 'A'
	case 100: case 68: dx =  1; break; // 'd' 'D'
	case 0: case 224:
		key = _getch();
		switch (key)
		{
		case 72: dy = -1; break; // ↑
		case 80: dy =  1; break; // ↓
		case 75: dx = -1; break; // ←
		case 77: dx =  1; break; // →
		}
	}
	return true;
}

}	// namespace _ui_

}	// namespace _maze_
