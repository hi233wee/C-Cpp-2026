#pragma once

#include "../common/console.hpp"
#include "linked_list.hpp"

#include <cctype>
#include <cstdio>
#include <random>

#include <conio.h>


namespace linked_list
{

namespace ui
{

#define Rand() RAND(RNG)

// 小插件 //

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

	if (c == EOF) { return 0; }	// ai说有神秘原因会输入这个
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
	con::clear_screen();
	std::printf("先提醒一句, 你别乱输\n我直接选最近的连续数字\n并且不管大小放任它溢出\n\n");

	std::printf("请输入链表的长度\n  ");
	n = rd();
	if (n <= 0) { std::printf("长度小于等于零?"); return 0; }

	std::printf("请输入链表中元素的取值范围\n");
	std::printf("   下界: ");
	L = rd();
	std::printf("   上界: ");
	R = rd();

	if (L > R) { std::printf("我真服了, 你输的啥?"); return 0; }
	else { std::printf("你真棒! 我将会输出随机生成的链表\n"); }

	// 随机数 //
	std::random_device RD;
	std::mt19937 RNG(RD());
	std::uniform_int_distribution<i64> RAND(L, R);

	// 我的链表头存值 //
	linked_list* head = nullptr;

	// 创建, 输出, 翻转 //
	for (ui64 i = n + 1; --i;)
	{
		if(add(head, Rand())) { continue; }
		std::printf("  天哪, 系统开不了更大的链表了\n");
		std::printf("  只能开 %lld 个节点\n", n - i + 1);
		break;
	}
	putn(head);

	std::printf("  然后把链表反转\n");
	reverse(head);
	putn(head);

	// 找 5 //
	std::printf("然后我会尝试找第一个5\n");
	std::printf("  并返回它的位置\n");
	linked_list* it = head;	// 记录找到哪了
	ui64 id = 1;
	i8 c;

	for (;;)
	{
		ui64 pos = find_5(it, id);
		if (pos) { std::printf("%llu\n", pos); }
		else { std::fputs("-1\n", stdout); }
		std::printf("请按'ENTER'继续找下一个5, 或按'ESC'退出");

		for (;;)
		{
			c = _getch();

			if (c == 27)
			{
				con::erase_line(con::cursor_row());
				Free(head);	// 释放
				return 0;
			}
			else if (c == 13) { break; }
		}

		con::erase_line(con::cursor_row());
		con::gotoxy(0, con::cursor_row());
	}

	return 0;
}

#undef Rand

}	// namespace ui

}	// namespace linked_list
