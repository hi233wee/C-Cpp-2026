#pragma once

#include "../common/console.hpp"
#include "../common/tools.hpp"

#include <cstdio>
#include <iostream>
#include <string>

#include <conio.h>
#include <windows.h>


namespace running_letter
{

namespace ui
{

inline std::wstring s;
inline i32 w;		// 字符

// 初始化
inline void init()
{
	con::init_cp();
	con::set_console_font();
	con::clear_screen();
}


// 设置窗口大小
inline void set_window(i32 &W, i32 &H)
{
	// 自由拖
	con::get_size(con::C_col, con::C_row);
	std::printf("  现在你可以随便改控制台大小\n");
	con::then();

	// 确定
	con::lock_window();
	con::get_size(con::C_col, con::C_row);
	con::set_size(con::C_col, con::C_row);
	W = con::C_col - 1;
	H = con::C_row - 1;	// 最大坐标
	// H = 0;	// H = 0 即可左右动
}


// 设字符串
inline bool set_string(i32 &w, i32 max)
{
	con::clear_screen();
	std::printf("  请输入要跑的字符串(不要太长)\n");

	// 先正常输入转换得字符数, 再存入 s, 同时防止空串下标越界
	std::string u;	// 按字节读入的 UTF-8
	std::getline(std::cin, u);
	s = to_wide(u);

	// 别输太长
	w = con::disp_width(s);
	if (max <= w) { std::printf("你输的比你窗口还大, 还想不想活了?\n"); con::unlock_window(); return false; }
	if (w <= 0) { std::printf("奇了怪了, 字符宽度怎么不大于 0?\n"); con::unlock_window(); return false; }

	return true;
}


// 开始前
inline void note()
{
	con::clear_screen();
	std::printf("  当程序运行时, 你可以按'ESC'退出\n");
	con::then();
	con::hide_cursor();
	con::clear_screen();
}


// 绕控制台跑的字符串
inline void put_string(i32 x, i32 y)
{
	// 前置空格 + 字符串 + 清除末尾与上下
	con::put_line(0, y - 1, 7, std::wstring(con::C_col, L' ')             );
	con::put_line(0, y    , 7, std::wstring(         x, L' ') + s + L"   ");
	con::put_line(0, y + 1, 7, std::wstring(con::C_col, L' ')             );
}


// 退出否
inline bool is_esc()
{
	static i32 key;
	if (_kbhit())
	{
		key = _getch();
		if (key == 27) { con::show_cursor(); con::unlock_window(); return true; }
	}
	return false;
}

}	// namespace ui

}	// namespace running_letter
