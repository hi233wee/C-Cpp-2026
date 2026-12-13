#pragma once

#include "../common/console.hpp"
#include "maze.hpp"

#include <iostream>
#include <string>
#include <vector>

#include <conio.h>
#include <windows.h>


namespace maze
{

namespace ui
{

inline void start();
inline void run_game();
inline void draw_maze();
inline void pick_symbol();
inline void show_color_table();
inline void pick_color(i32& A, const std::string& T, i32 Def);
inline void set_maze_size();
inline void main_screen();
inline void set_screen();
inline void end_screen();
inline i32 run();


ci8* COLOR_NAMES[16] = // 颜色模版
{"黑色","深蓝","深绿","青色","深红","紫色","暗黄","浅灰","深灰","亮蓝","亮绿","亮青","亮红","亮紫","黄色","白色"};

// 0      1      2      3     4      5      6      7     8      9     10     11     12     13    14     15  //


i32 OX, OY; // 偏移量
void main_screen();


i8 player = '7';
i32 player_A = 10, wall_A = 7, BG_A = 0;


f64 MS; // 计时
void start();


// 控制台工具 //

// 设窗口和缓冲区大小
// 擦除指定行
// 解除窗口锁定
// 游戏 //

// 开始
void start()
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
void run_game()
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
void draw_maze()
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


// 设置 //

// 选角
void pick_symbol()
{
	system("cls");
	con::put_line( 2, 1, 7,  L"请输入一个常见字符作为玩家符号 (回车默认'7'):");
	std::string s;

	for (;;)
	{
		con::gotoxy( 0, 3); con::set_color( 0, 7); // 改输入时的位置颜色
		std::getline(std::cin, s);

		// 判断 //
		if (  s.empty()  ) { player = '7' ; return; }
		if (s.size() == 1) { player = s[0]; return; }
		con::put_line( 2, 5, 7,  L"你...我...叫你输");
		con::put_line(19, 5,12,                   L"一个! 常见的! ");
		con::erase_line(3);
	}
}


// 展示颜色选择
void show_color_table()
{
	for (i32 i = 0; i < 16; i++)
	{
		con::set_color( 0, 7); std::printf("  %2d:", i);
		con::set_color( 0, i); std::printf("%s", COLOR_NAMES[i]);
		if (i % 4 == 3) { std::putchar(10); } // '\n'
		else std::printf("     ");
	}
}


// 选颜色
void pick_color(i32 & A, const std::string& T, i32 Def)
{
	system("cls");
	con::set_color( 0,   7); std::printf("\n-------请选择%s(0-15,回车默认%d:", T.c_str(), Def);
	con::set_color( 0, Def); std::printf("%s", COLOR_NAMES[Def]);
	con::set_color( 0,   7); std::printf(")-------\n");
	con::gotoxy( 0, 3);
	show_color_table();
	std::string s;

	for (;;)
	{
		con::put_line( 0, 8, 7, L"请输入编号: ");
		con::gotoxy(12, 8); con::set_color( 0, 7); // 改输入时的位置颜色
		std::getline(std::cin, s);

		// 判断 //
		if ( s.empty() )   { A = Def; return; }
		i32 n = std::atoi(s.c_str()); // 转换成数字
		if (n >= 0 && n <= 15) { A = n ; return; }
		con::put_line( 2,10, 7,  L"你瞎吗? ");
		con::put_line(10,10,12,          L"0-15");
		con::put_line(14,10, 7,              L"看不见?");
		con::erase_line(8);
	}
}


// 设置迷宫大小
void set_maze_size()
{
	BACK:
	system("cls");
	con::unlock_window();
	con::put_line( 2, 1, 7,   L"请调整你的窗口大小以决定迷宫大小");
	con::put_line( 0, 2, 8, L"按'enter'结束调整");
	for (;;) if (_getch() == 13) { break; }

	// 读取调整 //
	con::lock_window();
	con::get_size(maze_W, maze_H);

	if (maze_W<5 || maze_H<5)
	{
		system("cls");
		con::put_line( 2, 1,12,   L"这么小的迷宫你玩啥呢");
		con::put_line( 0, 2, 7, L"按任意键继续...");
		_getch();
		goto BACK;
	}

	COORD C_W_max = GetLargestConsoleWindowSize(con::H_out);

	if (maze_H+1 > C_W_max.Y)
	{
		maze_H = C_W_max.Y - 2; // 偷偷改小

		if (maze_H < 5)
		{
			con::put_line( 2, 1,12,   L"你的控制台怎么这么小");
			con::put_line( 0, 2, 7, L"按任意键继续...");
			_getch();
			goto BACK;
		}
	}

	// 复原 //
	con::set_size(0, 0, min_W, min_H);
}


// 界面 //

// 主界面
void main_screen()
{
	for (;;)
	{
		BACK:
		system("cls");
		con::put_line(13, 2, 7, L"╔════════════════════════╗");
		con::put_line(13, 3, 7, L"║        ┌──────┐        ║");
		con::put_line(13, 4, 7, L"║        │ 菜单 │        ║");
		con::put_line(13, 5, 7, L"║        └──────┘        ║");
		con::put_line(13, 6, 7, L"║        1. 开始         ║");
		con::put_line(13, 7, 7, L"║        2. 设置         ║");
		con::put_line(13, 8, 7, L"╟──────────┬──┬──────────╢");
		con::put_line(13, 9, 7, L"║ 数字选择 │77│ esc 退出 ║");
		con::put_line(13,10, 7, L"╚══════════╧══╧══════════╝");
		con::put_line(22, 3,10,          L"┌──────┐");
		con::put_line(22, 4,10,          L"│ 菜单 │");
		con::put_line(22, 5,10,          L"└──────┘");
		con::put_line(22, 6,14,          L"1.");
		con::put_line(22, 7,14,          L"2.");
		con::put_line(25, 6,11,             L"开始");
		con::put_line(25, 7,11,             L"设置");
		con::put_line(15, 9,10,   L"数字选择");
		con::put_line(29, 9,10,                 L"esc 退出");
		i32 key;

		for (;;)
		{
			key = _getch();

			switch (key)
			{
			case 27: return;
			case 49:      start(); goto BACK; // '1'
			case 50: set_screen(); goto BACK; // '2'
			}
		}
	}
}


// 设置界面
void set_screen()
{
	for (;;)
	{
		BACK:
		system("cls");
		con::put_line(13, 1, 7, L"╔════════════════════════╗");
		con::put_line(13, 2, 7, L"║        ┌──────┐        ║");
		con::put_line(13, 3, 7, L"║        │ 设置 │        ║");
		con::put_line(13, 4, 7, L"║        └──────┘        ║");
		con::put_line(13, 5, 7, L"║      1. 角色符号       ║");
		con::put_line(13, 6, 7, L"║      2. 角色颜色       ║");
		con::put_line(13, 7, 7, L"║      3. 墙壁颜色       ║");
		con::put_line(13, 8, 7, L"║      4. 背景颜色       ║");
		con::put_line(13, 9, 7, L"║      5. 地图大小       ║");
		con::put_line(13,10, 7, L"╟──────────┬──┬──────────╢");
		con::put_line(13,11, 7, L"║ 数字选择 │77│ esc 退出 ║");
		con::put_line(13,12, 7, L"╚══════════╧══╧══════════╝");
		con::put_line(22, 2,10,          L"┌──────┐");
		con::put_line(22, 3,10,          L"│ 设置 │");
		con::put_line(22, 4,10,          L"└──────┘");
		con::put_line(20, 5,14,        L"1.");
		con::put_line(20, 6,14,        L"2.");
		con::put_line(20, 7,14,        L"3.");
		con::put_line(20, 8,14,        L"4.");
		con::put_line(20, 9,14,        L"5.");
		con::put_line(23, 5,11,           L"角色符号");
		con::put_line(23, 6,11,           L"角色颜色");
		con::put_line(23, 7,11,           L"墙壁颜色");
		con::put_line(23, 8,11,           L"背景颜色");
		con::put_line(23, 9,11,           L"地图大小");
		con::put_line(15,11,10,   L"数字选择");
		con::put_line(29,11,10,                 L"esc 退出");
		i32 key;

		for (;;)
		{
			key = _getch();

			switch (key)
			{
			case 27: return;
			case 49: pick_symbol();                         goto BACK; // '1'
			case 50: pick_color(player_A, "角色的颜色",10); goto BACK; // '2'
			case 51: pick_color(  wall_A, "墙壁的颜色", 7); goto BACK; // '3'
			case 52: pick_color(    BG_A, "背景的颜色", 0); goto BACK; // '4'
			case 53: set_maze_size();                       goto BACK; // '5'
			}
		}
	}
}


// 通关画面
void end_screen()
{
	system("cls");

	// 计算时间 //
	i32    m = MS / 60000;
	f64 s = (MS - m * 60000) / 1000.0;

	con::put_line( 2, 2,10, L"================================================");
	con::put_line( 5, 3,14,    L"* * *                                * * *");
	con::put_line(12, 3,12,           L"恭 喜 你 成 功 走 出 迷 宫 !");
	con::put_line( 2, 4,10, L"================================================");
	con::put_line(13, 5,14,            L"*    *    *    *    *    *");
	con::put_line(11, 6,14,          L"*     Y O U    W I N ! !     *");
	con::put_line(13, 7,14,            L"*    *    *    *    *    *");
	con::put_line(13, 8,14,            L"通关总耗时: ");
	con::gotoxy(25, 8); con::set_color( 0,11);
	if (m > 0) { std::printf("%d 分 %.3lf 秒\n", m, s); }
	else       { std::printf(      "%.3lf 秒\n",    s); }
	con::put_line( 1, 9, 7, L"按'esc'退出");

	// 闪烁 + 退出 //
	for (;;)
	{
		con::put_line(17, 6, Rand_color(), L"Y O U   W I N ! !");
		Sleep(100);
		if (_kbhit()) if (_getch() == 27) { return; }
	}
}


// 随机迷宫 + 一堆功能
inline i32 run()
{
	// 初始化 //
	con::init_cp();
	con::set_console_font();
	con::set_size(0, 0, min_W, min_H);
	con::get_size(con::C_col, con::C_row);
	con::lock_window();
	con::hide_cursor();

	main_screen();

	con::set_color(0, 7);

	return 0;
}

}	// namespace ui

}	// namespace maze
