#pragma once

#include "../common/console.hpp"
#include "hanoi.hpp"

#include <cctype>
#include <cstdio>


namespace hanoi
{

namespace ui
{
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


// O(2^n)这一块
inline i32 run()
{
	// 初始化 //
	con::init_cp();
	con::clear_screen();
	std::printf("请输入盘子的数量: ");
	
	N = rd();
	if (N < 1) { return 0; }
	if (N > 27) { std::printf("\n这么多你就等着吧\n"); }

	move(N, 'A', 'C', 'B');
	std::fwrite(s, 1, t + 1, stdout);

	con::then();
	return 0;
}

}	// namespace ui

}	// namespace hanoi
