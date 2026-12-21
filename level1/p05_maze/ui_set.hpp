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

inline void draw_maze();
inline void end_screen();
inline void run_game();
inline void set_screen();


inline constexpr ci8* COLOR_NAMES[16] = // 颜色模版
{"黑色","深蓝","深绿","青色","深红","紫色","暗黄","浅灰","深灰","亮蓝","亮绿","亮青","亮红","亮紫","黄色","白色"};
// 0      1      2      3     4      5      6      7     8      9     10     11     12     13    14     15  //

inline i32 OX, OY; // 偏移量

inline i8 player = '7';
inline i32 player_A = 10, wall_A = 7, BG_A = 0;

inline f64 MS; // 计时


// 选角
inline void pick_symbol()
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
inline void show_color_table()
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
inline void pick_color(i32 & A, const std::string& T, i32 Def)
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
		i8* end = nullptr;
		i64 n = std::strtol(s.c_str(), &end, 10); // 转换成数字
		if (*end == '\0' && n >= 0 && n <= 15) { A = cast_<i32>(n); return; }
		con::put_line( 2,10, 7,  L"你瞎吗? ");
		con::put_line(10,10,12,          L"0-15");
		con::put_line(14,10, 7,              L"看不见?");
		con::erase_line(8);
	}
}


// 设置迷宫大小
inline void set_maze_size()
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

	if (maze_W < 5 || maze_H < 5)
	{
		system("cls");
		con::put_line( 2, 1,12,   L"这么小的迷宫你玩啥呢");
		con::put_line( 0, 2, 7, L"按任意键继续...");
		_getch();
		goto BACK;
	}

	COORD C_W_max = GetLargestConsoleWindowSize(con::H_out);

	if (maze_H + 1 > C_W_max.Y)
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

}	// namespace ui

}	// namespace maze
