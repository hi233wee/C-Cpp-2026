#pragma once

#include "../../common/console.hpp"
#include "../maze_common.hpp"
#include "maze_ui.hpp"
#include "ui_set.hpp"

#include <cstdio>
#include <cstdlib>
#include <random>

#include <conio.h>
#include <windows.h>


namespace _maze_
{

namespace _ui_
{

// 1-15 随机颜色, 避开黑色
inline i32 Rand_color()
{
	static std::uniform_int_distribution<i32> RAND_COLOR(1, 15);
	return RAND_COLOR(RNG);
}


// 设置界面
inline void set_screen()
{
	for (;;)
	{
		BACK:
		_con_::clear_screen();
		_con_::put_line(13, 1, 7, L"╔════════════════════════╗");
		_con_::put_line(13, 2, 7, L"║        ┌──────┐        ║");
		_con_::put_line(13, 3, 7, L"║        │ 设置 │        ║");
		_con_::put_line(13, 4, 7, L"║        └──────┘        ║");
		_con_::put_line(13, 5, 7, L"║      1. 角色符号       ║");
		_con_::put_line(13, 6, 7, L"║      2. 角色颜色       ║");
		_con_::put_line(13, 7, 7, L"║      3. 墙壁颜色       ║");
		_con_::put_line(13, 8, 7, L"║      4. 背景颜色       ║");
		_con_::put_line(13, 9, 7, L"║      5. 地图大小       ║");
		_con_::put_line(13,10, 7, L"╟──────────┬──┬──────────╢");
		_con_::put_line(13,11, 7, L"║ 数字选择 │77│ esc 退出 ║");
		_con_::put_line(13,12, 7, L"╚══════════╧══╧══════════╝");
		_con_::put_line(22, 2,10,          L"┌──────┐");
		_con_::put_line(22, 3,10,          L"│ 设置 │");
		_con_::put_line(22, 4,10,          L"└──────┘");
		_con_::put_line(20, 5,14,        L"1.");
		_con_::put_line(20, 6,14,        L"2.");
		_con_::put_line(20, 7,14,        L"3.");
		_con_::put_line(20, 8,14,        L"4.");
		_con_::put_line(20, 9,14,        L"5.");
		_con_::put_line(23, 5,11,           L"角色符号");
		_con_::put_line(23, 6,11,           L"角色颜色");
		_con_::put_line(23, 7,11,           L"墙壁颜色");
		_con_::put_line(23, 8,11,           L"背景颜色");
		_con_::put_line(23, 9,11,           L"地图大小");
		_con_::put_line(15,11,10,   L"数字选择");
		_con_::put_line(29,11,10,                 L"esc 退出");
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


// 主界面 // 返回是否继续
inline bool main_screen()
{
	for (;;)
	{
		BACK:
		_con_::clear_screen();
		_con_::put_line(13, 2, 7, L"╔════════════════════════╗");
		_con_::put_line(13, 3, 7, L"║        ┌──────┐        ║");
		_con_::put_line(13, 4, 7, L"║        │ 菜单 │        ║");
		_con_::put_line(13, 5, 7, L"║        └──────┘        ║");
		_con_::put_line(13, 6, 7, L"║        1. 开始         ║");
		_con_::put_line(13, 7, 7, L"║        2. 设置         ║");
		_con_::put_line(13, 8, 7, L"╟──────────┬──┬──────────╢");
		_con_::put_line(13, 9, 7, L"║ 数字选择 │77│ esc 退出 ║");
		_con_::put_line(13,10, 7, L"╚══════════╧══╧══════════╝");
		_con_::put_line(22, 3,10,          L"┌──────┐");
		_con_::put_line(22, 4,10,          L"│ 菜单 │");
		_con_::put_line(22, 5,10,          L"└──────┘");
		_con_::put_line(22, 6,14,          L"1.");
		_con_::put_line(22, 7,14,          L"2.");
		_con_::put_line(25, 6,11,             L"开始");
		_con_::put_line(25, 7,11,             L"设置");
		_con_::put_line(15, 9,10,   L"数字选择");
		_con_::put_line(29, 9,10,                 L"esc 退出");
		i32 key;

		for (;;)
		{
			key = _getch();

			switch (key)
			{
			case 27: return false;
			case 49: return true;             // '1'
			case 50: set_screen(); goto BACK; // '2'
			}
		}
	}
}


// 通关画面
inline void end_screen()
{
	_con_::set_color( 0, 7); // 防止背景色
	_con_::set_size(0, 0, min_W, min_H); // 复原
	_con_::clear_screen();

	// 计算时间 //
	i32 m = MS / 60000;
	f64 s = (MS - m * 60000) / 1000.0;

	_con_::put_line( 2, 2,10, L"================================================");
	_con_::put_line( 5, 3,14,    L"* * *                                * * *");
	_con_::put_line(12, 3,12,           L"恭 喜 你 成 功 走 出 迷 宫 !");
	_con_::put_line( 2, 4,10, L"================================================");
	_con_::put_line(13, 5,14,            L"*    *    *    *    *    *");
	_con_::put_line(11, 6,14,          L"*     Y O U    W I N ! !     *");
	_con_::put_line(13, 7,14,            L"*    *    *    *    *    *");
	_con_::put_line(13, 8,14,            L"通关总耗时: ");
	_con_::gotoxy(25, 8); _con_::set_color( 0,11);
	if (m > 0) { std::printf("%d 分 %.3lf 秒\n", m, s); }
	else       { std::printf(      "%.3lf 秒\n",    s); }
	_con_::put_line( 1, 9, 7, L"按'esc'退出");

	// 闪烁 + 退出 //
	for (;;)
	{
		_con_::put_line(17, 6, Rand_color(), L"Y O U   W I N ! !");
		Sleep(100);
		if (_kbhit()) if (_getch() == 27) { return; }
	}
}

}	// namespace _ui_

}	// namespace _maze_
