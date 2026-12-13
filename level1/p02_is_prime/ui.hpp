#pragma once

#include "../common/console.hpp"
#include "is_prime.hpp"

#include <cctype>
#include <cstdio>

#include <conio.h>


namespace is_prime
{

namespace ui
{

// 小插件 //

// 读数字
inline ui64 rd()
{
	i32 c = std::getchar();
	ui64 x = 0;
	while (c != EOF && !std::isdigit(c)) { c = std::getchar(); }
	if (c == EOF) { return 0; }	// ai 说有神秘原因会输入这个
	while (std::isdigit(c))
	{
		x = x * 10 + c - 48;
		c = std::getchar();
	}

	return x;
}


inline i32 run()
{
	// 初始化 //
	con::init_cp();
	con::get_size(con::C_col, con::C_row);
	con::clear_screen();

	// 循环 //
	ui64 n;
	i8 c;

	for (;;)
	{
		// 输入 //
		std::printf("请输入一个数并让我判断它是不是质数\n");
		n = rd();
		con::erase_line(con::cursor_row() - 1);
		con::erase_line(con::cursor_row() - 2);
		con::gotoxy(0, con::cursor_row() - 2);

		// 判断 //
		if (is_prime(n)) { std::printf("  %llu 是质数  \n", n); }
		else { std::printf("  %llu 不是质数\n", n); }

		// 请求 //
		std::printf("请按'ENTER'继续或'ESC'退出");

		for (;;)
		{
			c = _getch();
			if (c == 27) { con::erase_line(con::cursor_row()); return 0; }
			if (c == 13) { break; }
		}

		con::erase_line(con::cursor_row());
		con::gotoxy(0, con::cursor_row());
	}

	return 0;
}

}	// namespace ui

}	// namespace is_prime
