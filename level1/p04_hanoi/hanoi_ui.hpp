#pragma once

#include "../common/console.hpp"
#include "../common/tools.hpp"

#include <cstdio>


namespace _hanoi_
{

namespace _ui_
{

// 初始化
inline void init()
{
	_con_::init_cp();
	_con_::clear_screen();
}


// 数量
inline i64 set_num()
{
	std::printf("请输入盘子的数量: ");
	
	i64 n = readi64();
	if (n < 1) { return 0; }
	if (n > 27) { std::printf("\n这么多你就等着吧\n"); }

	return n;
}

}	// namespace _ui_

}	// namespace _hanoi_
