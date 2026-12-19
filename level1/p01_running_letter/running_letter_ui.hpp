#pragma once

#include "../common/console.hpp"
#include "running_letter.hpp"

#include <cstdio>
#include <iostream>
#include <string>

#include <conio.h>
#include <windows.h>


namespace running_letter
{

namespace ui
{

#define sleeptime 50

// 绕控制台跑的字符串
inline i32 run()
{
	// 初始化 //
	con::init_cp();
	con::set_console_font();
	con::clear_screen();

	// 自由改窗口 //
	con::get_size(con::C_col, con::C_row);
	std::printf("  现在你可以随便改控制台大小\n");
	con::then();

	// 固定窗口 //
	con::lock_window();
	con::get_size(con::C_col, con::C_row);
	con::set_size(con::C_col, con::C_row);
	i32 W = con::C_col - 1;
	i32 H = con::C_row - 1;	// 最大坐标
	H = 0;	// 题目让我这么干的

	// 设字符串 //
	con::clear_screen();
	std::printf("  请输入要跑的字符串(不要太长)\n");

	// 先正常输入转换得字符数, 再存入 s, 同时防止空串下标越界 //
	std::string u;	// 按字节读入的 UTF-8
	std::getline(std::cin, u);
	std::wstring s = to_wide(u);

	// 别输太长 //
	i32 w = con::disp_width(s);
	if (W <= w) { std::printf("你输的比你窗口还大, 还想不想活了?\n"); con::unlock_window(); return 0; }
	if (w <= 0) { std::printf("奇了怪了, 字符宽度怎么不大于 0?\n"); con::unlock_window(); return 0; }

	// 小提示 //
	con::clear_screen();
	std::printf("  当程序运行时, 你可以按'ESC'退出\n");
	con::then();
	con::hide_cursor();
	con::clear_screen();

	// 运动 //
	i32 o = 0, x = 0, y = 0, key;	// 状态, 开头位置, 按键

	for (;;)
	{
		step(x, y, o, w, W, H);

		// 前置空格 + 字符串 + 清除末尾与上下 //
		con::put_line(0, y - 1, 7, std::wstring(con::C_col, L' ')             );
		con::put_line(0, y    , 7, std::wstring(         x, L' ') + s + L"   ");
		con::put_line(0, y + 1, 7, std::wstring(con::C_col, L' ')             );

		if (_kbhit())
		{
			key = _getch();
			if (key == 27) { con::show_cursor(); con::unlock_window(); return 0; }
		}

		Sleep(sleeptime);
	}

	return 0;
}

#undef sleeptime

}	// namespace ui

}	// namespace running_letter
