#pragma once

#include "../../common/console.hpp"

#include <conio.h>
#include <windows.h>

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>


namespace _warehouse_
{

namespace _ui_
{

// 进出库输入
inline bool input_screen(std::string & name, i64 & n)
{
	BACK:
	_con_::clear_screen();
	_con_::put_line( 8, 8, 7, L"┌──────────────┬──────────────┐");
	_con_::put_line( 8, 9, 7, L"│  enter 确认  │ 输入空白返回 │");
	_con_::put_line( 8,10, 7, L"└──────────────┴──────────────┘");
	_con_::put_line( 8,11, 7, L"┌──────┐");
	_con_::put_line( 8,12, 7, L"│ ———— │");
	_con_::put_line( 8,13, 7, L"└──────┘");
	_con_::put_line(11, 9,10,    L"enter 确认");
	_con_::put_line(25, 9,10,                  L"输入空白返回"); // 你知道写输入中返回有多难吗
	_con_::put_line(10,12,11,   L"数量");

	// 输入数量 //
	_con_::show_cursor();
	_con_::gotoxy( 3,14); _con_::set_color( 0, 7); // 改输入时的位置颜色
	std::getline(std::cin, name); // 不想再开一个

	if (name.empty()) { _con_::hide_cursor(); return false; }
	i8* end = nullptr;
	errno = 0;
	n = strtoll(name.c_str(), &end, 10);

	if (n <= 0 || *end != '\0' || errno == ERANGE)	// 非正数 / 输入神秘
	{
		_con_::put_line( 8,15,12, L"不是, 你输的啥? 重来!");
		_con_::gotoxy( 0,16); _con_::set_color( 0, 7);
		_con_::then();
		goto BACK;
	}

	_con_::erase_line(14);

	_con_::put_line(10,12,11,   L"名字");
	_con_::put_line( 6,15,14, L"注: 别输太长, 后果自负; 区分大小写;");
	_con_::put_line(10,16,14,     L"我会把你的空改为'_'");

	// 输入名字 //
	_con_::gotoxy( 3,14); _con_::set_color( 0, 7); // 同上
	std::getline(std::cin, name);

	if (name.empty()) { _con_::hide_cursor(); goto BACK; }
	for (ui64 i = name.size(); i--;) // 改成'_'
		if (isspace(cast_<ui8>(name[i]))) { name[i] = '_'; } // 所有 cin 会停的都改

	_con_::hide_cursor();

	return true;
}


// 确认进出库
inline bool confirm_screen(const std::string & name, const i64 n)
{
	_con_::clear_screen();
	_con_::put_line(11, 7, 7, L"╔═════════════════════════╗");
	_con_::put_line(11, 8, 7, L"║ 你的名字:               ║");
	_con_::put_line(11, 9, 7, L"║ 77                      ║"); // 太长就冲出去了
	_con_::put_line(11,10, 7, L"║ 你的数量:               ║");
	_con_::put_line(11,11, 7, L"║ 77                      ║");
	_con_::put_line(11,12, 7, L"║ 已有数量:               ║");
	_con_::put_line(11,13, 7, L"║ 77                      ║");
	_con_::put_line(11,14, 7, L"╟────────────┬────────────╢");
	_con_::put_line(11,15, 7, L"║ enter 确认 │  esc 返回  ║");
	_con_::put_line(11,16, 7, L"╚════════════╧════════════╝");
	_con_::put_line(13, 8,11,   L"你的名字: ");
	_con_::put_line(13,10,11,   L"你的数量: ");
	_con_::put_line(13,12,11,   L"已有数量: ");
	_con_::put_line(13,15,10,   L"enter 确认");
	_con_::put_line(27,15,10,                 L"esc 返回");

	std::vector<things>::iterator it = find_if(stock.begin(), stock.end(), [&name](const things & a){return a.name == name; });
	_con_::gotoxy(13, 9); _con_::set_color( 0,14); std::fputs(name.c_str(), stdout);
	_con_::gotoxy(13,11); _con_::set_color( 0, 3); std::printf("%-23lld", n);
	_con_::gotoxy(13,13); _con_::set_color( 0, 3); std::printf("%-23lld", it == stock.end() ? 0 : it->n);

	FlushConsoleInputBuffer(GetStdHandle(STD_INPUT_HANDLE)); // 清空输入缓冲'\n'
	i32 key;

	for (;;)
	{
		key = _getch();
		if (key == 27) { return false; }
		if (key == 13) { break; }
	}

	return true;
}


// 入库
inline void in_screen()
{
	_con_::clear_screen();
	_con_::put_line( 6, 8,10, L"=====================================");
	_con_::put_line( 6, 9,10, L"                入 库                ");
	_con_::put_line( 6,10,10, L"=====================================");
	_con_::set_color( 0, 7); _con_::gotoxy( 6,11);
	_con_::then();

	std::string name; i64 n;

	for (;;)
	{
		if (! input_screen(name, n)) { return; }  // 空输入退出
		if (confirm_screen(name, n)) { break ; }  // 确认了继续
	}

	if (n > MAX_NUM)
	{
		_con_::put_line(15,17,12, L"你这天文数字呢?"); // 接着确认界面
		_con_::gotoxy( 0,18); _con_::set_color( 0, 7);
		_con_::then();
		return;
	}

	// 判断仓库爆没爆 //
	std::vector<things>::iterator it = find_if(stock.begin(), stock.end(), [&name](const things & a){ return a.name == name; });

	if (it != stock.end() && it->n > MAX_NUM - n)
	{
		_con_::put_line(15,17,12, L"爆仓了!"); // 接着确认界面
		_con_::gotoxy( 0,18); _con_::set_color( 0, 7);
		_con_::then();
		return;
	}

	update(name, n);

	_con_::clear_screen();
	_con_::put_line( 6, 8,10, L"=====================================");
	_con_::put_line( 6, 9,10, L"             入 库 成 功             ");
	_con_::put_line( 6,10,10, L"=====================================");
	_con_::set_color( 0, 7); _con_::gotoxy( 6,11);
	_con_::then();
}


// 出库
inline void out_screen()
{
	_con_::clear_screen();
	_con_::put_line( 6, 8,10, L"=====================================");
	_con_::put_line( 6, 9,10, L"                出 库                ");
	_con_::put_line( 6,10,10, L"=====================================");
	_con_::put_line( 6,11,12, L"若你出库的数量大于库存, 将自动全部出库");
	_con_::set_color( 0, 7); _con_::gotoxy( 6,12);
	_con_::then();

	std::string name; i64 n;

	for (;;)
	{
		if (! input_screen(name, n)) { return; }  // 空输入退出
		if (confirm_screen(name, n)) { break ; }  // 确认了继续
	}

	// 判断仓库有没有 //
	std::vector<things>::iterator it = find_if(stock.begin(), stock.end(), [&name](const things & a){ return a.name == name; });

	if (it == stock.end())
	{
		_con_::put_line(15,17,12, L"东西都没有你出个蛋"); // 接着确认界面
		_con_::gotoxy( 0,18); _con_::set_color( 0, 7);
		_con_::then();
		return;
	}

	update(name,-n);

	_con_::clear_screen();
	_con_::put_line( 6, 8,10, L"=====================================");
	_con_::put_line( 6, 9,10, L"             出 库 成 功             ");
	_con_::put_line( 6,10,10, L"=====================================");
	_con_::set_color( 0, 7); _con_::gotoxy( 6,11);
	_con_::then();
}

}	// namespace _ui_

}	// namespace _warehouse_
