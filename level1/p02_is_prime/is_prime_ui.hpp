#pragma once

#include "../common/console.hpp"
#include "../common/tools.hpp"

#include <cctype>
#include <cstdio>

#include <conio.h>


namespace _is_prime_
{

namespace _ui_
{

// 初始化
inline void init()
{
	_con_::init_cp();
	_con_::get_size(_con_::C_col, _con_::C_row);
	_con_::clear_screen();
}


// 输入数字
inline void input(i64 &n)
{
	// 输入 //
	std::printf("请输入一个数并让我判断它是不是质数\n");
	n = readi64();

	_con_::erase_line(_con_::cursor_row() - 1);
	_con_::erase_line(_con_::cursor_row() - 2);
	_con_::gotoxy(0, _con_::cursor_row() - 2);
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
		if (c == 27) { _con_::erase_line(_con_::cursor_row()); return true; }
		if (c == 13) { break; }
	}

	_con_::erase_line(_con_::cursor_row());
	_con_::gotoxy(0, _con_::cursor_row());

	return false;
}

}	// namespace _ui_

}	// namespace _is_prime_
