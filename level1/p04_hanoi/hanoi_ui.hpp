#pragma once

#include "../common/console.hpp"
#include "../common/tools.hpp"

#include <cstdio>


namespace hanoi
{

namespace ui
{

// 初始化
inline void init()
{
	con::init_cp();
	con::clear_screen();
}


// 数量
inline i64 set_num()
{
	std::printf("请输入盘子的数量: ");
	
	i64 n = rd();
	if (n < 1) { return 0; }
	if (n > 27) { std::printf("\n这么多你就等着吧\n"); }

	return n;
}

}	// namespace ui

}	// namespace hanoi
