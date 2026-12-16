#pragma once

#include "../common/console.hpp"
#include "hanoi.hpp"

#include <cctype>
#include <cstdio>


namespace hanoi
{

namespace ui
{

inline i32 rd()
{
	i32 c = std::getchar();
	i32 x = 0;
	while (c != EOF && !std::isdigit(c)) { c = std::getchar(); }
	if (c == EOF) { return 0; }	// ai说有神秘原因会输入这个
	while (std::isdigit(c))
	{
		x = x * 10 + c - 48;
		c = std::getchar();
	}

	return x;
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
