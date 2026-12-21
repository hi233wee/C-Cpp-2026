#pragma once

#include "../common/console.hpp"
#include "maze.hpp"

#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>

#include <conio.h>
#include <windows.h>


namespace maze
{

namespace ui
{

inline constexpr ci8* COLOR_NAMES[16] = // 颜色模版
{"黑色","深蓝","深绿","青色","深红","紫色","暗黄","浅灰","深灰","亮蓝","亮绿","亮青","亮红","亮紫","黄色","白色"};
// 0      1      2      3     4      5      6      7     8      9     10     11     12     13    14     15  //

inline i32 OX, OY; // 偏移量

inline i8 player = '7';
inline i32 player_A = 10, wall_A = 7, BG_A = 0;

inline f64 MS; // 计时


// 开始
inline void start()
{
	system("cls");

	// 初始化 //
	// 放大缓冲区 //
	con::set_size(maze_W, maze_H + 2, min_W, min_H);
	con::get_size(con::C_col, con::C_row);

	// 计算偏移 //
	OX = (con::C_col - maze_W) / 2;
	OY = (con::C_row - maze_H) / 2 - 1;

	// 迷宫, 开! //
	generate_maze();
	draw_maze();

	// 底部导航 //
	con::gotoxy((con::C_col - 45) / 2, con::C_row - 2);
	con::set_color(BG_A, wall_A);
	std::printf("↑↓←→ w/s/a/d 移动 | esc 退出 | S 入口  E 出口 "); // 45 格

	run_game(); // 结束放在里面

	con::set_size(0, 0, min_W, min_H);
}


// 运行游戏
inline void run_game()
{
	// 玩家放到入口 //
	i32 px = 2, py = 1;
	con::gotoxy(px + OX, py + OY); con::set_color(BG_A, player_A);
	std::putchar(player);

	// 开始计时 //
	LARGE_INTEGER frequency, start, end;
	QueryPerformanceFrequency(&frequency);
	QueryPerformanceCounter(&start);

	// 辅助 //
	i32 key, dx, dy, nx, ny;

	// 运动和打印 //
	for (;;)
	{
		key = _getch();
		if (key == 27) { return; }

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
		if (dx == 0 && dy == 0) { continue; }

		// 前方 //
		nx = px + dx;
		ny = py + dy;
		if (nx < 0 || ny < 0 || nx >= maze_W || ny >= maze_H) { continue; } // 出界
		if (maze[ny][nx] == 35) { continue; } // 撞墙 //'#'

		// 打印原处 //
		con::gotoxy(px + OX, py + OY);

		switch (maze[py][px])
		{
		case 83: con::set_color(BG_A,     10); std::putchar(83);        break; // 'S'
		case 55: con::set_color(BG_A, wall_A); std::fputs("▒", stdout); break; // '7'
		case 32: con::set_color(BG_A,   BG_A); std::putchar(32);        break; // ' '
		}

		// 打印玩家 //
		px = nx;
		py = ny;
		con::gotoxy(px + OX, py + OY); con::set_color(BG_A, player_A);
		std::putchar(player);

		// 到终点 //
		if (maze[py][px] == 69)	// 'E'
		{
			QueryPerformanceCounter(&end); // 结束计时
			MS = cast_<f64>(end.QuadPart - start.QuadPart) / frequency.QuadPart * 1000;

			con::set_color( 0, 7); // 防止背景色
			con::set_size(0, 0, min_W, min_H); // 复原
			end_screen();
			return;
		}
	}
}


// 绘制迷宫
inline void draw_maze()
{
	for (i32 y = 0; y < maze_H; y++)
	{
		con::gotoxy(0 + OX, y + OY);

		for (i32 x = 0; x < maze_W; x++)
			switch (maze[y][x])
			{
			case 35: con::set_color(BG_A, wall_A); std::fputs("█", stdout); break; // '#'
			case 55: con::set_color(BG_A, wall_A); std::fputs("▒", stdout); break; // '7'
			case 32: con::set_color(BG_A,   BG_A); std::putchar(32);        break; // ' '
			case 83: con::set_color(BG_A,     10); std::putchar(83);        break; // 'S'
			case 69: con::set_color(BG_A,     12); std::putchar(69);        break; // 'E'
			}
	}
}

}	// namespace ui

}	// namespace maze
