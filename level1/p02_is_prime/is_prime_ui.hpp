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

// 读数字
inline i64 rd()
{
	constexpr i64 MAX = 9223372036854775807LL;
	i32 c = std::getchar();
	i64 x = 0;
	bool f = false;

	while (c != EOF && c != '\n' && !std::isdigit(c))
	{
		if (c == '-') { f = true; }
		c = std::getchar();
	}

	if (c == EOF) { return 0; }	// ai 说有神秘原因会输入这个
	while (std::isdigit(c))
	{
		const i64 digit = c - 48;
		if (x > (MAX - digit) / 10)	// 手写溢出检测, i64 边界
		{
			while (std::isdigit(c)) { c = std::getchar(); }	// 吃掉剩余数字
			return f ? -MAX - 1 : MAX;
		}
		x = x * 10 + digit;
		c = std::getchar();
	}

	while (c != EOF && c != '\n') { c = std::getchar(); }	// 清本行剩余
	return f ? -x : x;
}


inline i32 run()
{
	// 初始化 //
	con::init_cp();
	con::get_size(con::C_col, con::C_row);
	con::clear_screen();

	// 循环 //
	i64 n;
	i32 c;

	for (;;)
	{
		// 输入 //
		std::printf("请输入一个数并让我判断它是不是质数\n");
		n = rd();

		con::erase_line(con::cursor_row() - 1);
		con::erase_line(con::cursor_row() - 2);
		con::gotoxy(0, con::cursor_row() - 2);

		// 判断 //
		if (n < 2) { std::printf("  %lld 不是质数\n", n); }
		else if (is_prime(cast_<ui64>(n))) { std::printf("  %lld 是质数  \n", n); }
		else { std::printf("  %lld 不是质数\n", n); }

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
