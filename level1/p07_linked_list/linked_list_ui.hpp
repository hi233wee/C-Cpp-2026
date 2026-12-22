#pragma once

#include "../common/console.hpp"
#include "../common/tools.hpp"

#include <cstdio>

#include <conio.h>


namespace _linked_list_
{

namespace _ui_
{

// 初始化
inline void init()
{
	_con_::init_cp();
	_con_::clear_screen();
	std::printf("先提醒一句, 你别乱输\n我直接选最近的连续数字\n并且不管大小放任它溢出\n\n");
}


// 设置参数
inline bool set(i64 &n, i64 &L, i64 &R)
{
	std::printf("请输入链表的长度\n  ");
	n = readi64();
	if (n <= 0) { std::printf("长度小于等于零?"); return false; }

	std::printf("请输入链表中元素的取值范围\n");
	std::printf("   下界: ");
	L = readi64();
	std::printf("   上界: ");
	R = readi64();

	if (L > R) { std::printf("我真服了, 你输的啥?"); return false; }

	std::printf("你真棒! 我将会输出随机生成的链表\n");
	return true;
}


// 开不了了
inline void bad_alloc(i64 n)
{
	std::printf("  天哪, 系统开不了更大的链表了\n");
	std::printf("  只能开 %lld 个节点\n", n);
}


// 注释
inline void note(ui8 i)
{
	switch (i)
	{
	case 0:
		std::printf("  然后把链表反转\n");
		break;
	case 1:
		std::printf("然后我会尝试找第一个5\n");
		std::printf("  并返回它的位置\n");
		break;
	}
}


// 是否退出
inline bool is_esc()
{
	static i8 c;

	std::printf("请按'ENTER'继续找下一个5, 或按'ESC'退出");

	for (;;)
	{
		c = _getch();
			
		if (c == 27)
		{
			_con_::erase_line(_con_::cursor_row());
			return false;
		}
		else if (c == 13) { break; }
	}

	_con_::erase_line(_con_::cursor_row());
	_con_::gotoxy(0, _con_::cursor_row());

	return true;
}

}	// namespace _ui_

}	// namespace _linked_list_
