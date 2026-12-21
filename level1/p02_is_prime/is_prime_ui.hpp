#pragma once

#include "../common/console.hpp"
#include "../common/tools.hpp"

#include <cctype>
#include <cstdio>

#include <conio.h>


namespace is_prime
{

namespace ui
{

// 初始化
inline void init()
{
	con::init_cp();
	con::get_size(con::C_col, con::C_row);
	con::clear_screen();
}


// 输入数字
inline void input(i64 &n)
{
	// 输入 //
	std::printf("请输入一个数并让我判断它是不是质数\n");
	n = rd();

	con::erase_line(con::cursor_row() - 1);
	con::erase_line(con::cursor_row() - 2);
	con::gotoxy(0, con::cursor_row() - 2);
}


// 退出否
inline bool is_esc()
{
	static i32 c;
	// 请求 //
	std::printf("请按'ENTER'继续或'ESC'退出");

	for (;;)
	{
		c = _getch();
		if (c == 27) { con::erase_line(con::cursor_row()); return true; }
		if (c == 13) { break; }
	}

	con::erase_line(con::cursor_row());
	con::gotoxy(0, con::cursor_row());

	return false;
}

}	// namespace ui

}	// namespace is_prime
