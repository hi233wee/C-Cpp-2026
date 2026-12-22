#pragma once

#include "../common/console.hpp"
#include "warehouse.hpp"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <cerrno>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

#include <conio.h>
#include <windows.h>


namespace _warehouse_
{

namespace _ui_
{

inline void check_screen();
inline void in_screen();
inline void out_screen();
inline void reset_screen();
inline void search_screen(std::string & name);


inline constexpr ci8* COLOR_NAMES[16] = // 颜色模版
{"黑色","深蓝","深绿","青色","深红","紫色","暗黄","浅灰","深灰","亮蓝","亮绿","亮青","亮红","亮紫","黄色","白色"};
// 0      1      2      3     4      5      6      7     8      9     10     11     12     13    14     15  //

// 存取 //

// 读取库存
inline bool load()
{
	std::ifstream S(STOCK);
	if (!S.is_open()) { return false; }
	stock.clear(); // 不清等死

	std::string line;
	bool bad = false;

	while (std::getline(S, line))	// 逐行解析, 坏行跳过继续
	{
		std::istringstream L(line);
		things A;

		if (!(L >> A.name >> A.n) || (L >> std::ws).peek() != std::char_traits<char>::eof())
		{
			bad = true;
			continue;
		}
		A.lower = tolower(A.name);
		stock.push_back(A);
	}

	if (bad)
	{
		_con_::put_line(2, 2, 14, L"库存文件, 你不对劲");
		_con_::put_line(2, 3, 12, L"有坏行!");
		_con_::put_line(2, 4, 15, L"但是我帮你跳过了哈");
		_con_::then();
	}
	std::sort(stock.begin(), stock.end(), cmp);

	return true;
}


// 保存
inline bool save()
{
	std::ofstream S(STOCK + ".tmp");
	if (!S.is_open()) { return false; }
	for (const things& i : stock)
		S << i.name << ' ' << i.n << '\n';
	if (!S.good())
	{
		S.close();
		return false;
	}

	S.close(); // 防止阻碍合并
	std::error_code ec;
	std::filesystem::rename(STOCK + ".tmp", STOCK, ec); // 合并
	if (ec) { return false; } // 有错误信息

	return true;
}


// 界面 //

// 主界面
inline void main_screen()
{
	for (;;)
	{
		BACK: // 标签, 又让我学到了
		tmp = stock; // 为check准备
		_con_::clear_screen();
		_con_::put_line(11, 7, 7, L"╔════════════════════════╗");
		_con_::put_line(11, 8, 7, L"║     ┌────────────┐     ║");
		_con_::put_line(11, 9, 7, L"║     │ 进销存菜单 │     ║");
		_con_::put_line(11,10, 7, L"║     └────────────┘     ║");
		_con_::put_line(11,11, 7, L"║        1. 查看         ║");
		_con_::put_line(11,12, 7, L"║        2. 入库         ║");
		_con_::put_line(11,13, 7, L"║        3. 出库         ║");
		_con_::put_line(11,14, 7, L"║        4. 重置         ║");
		_con_::put_line(11,15, 7, L"╟──────────┬──┬──────────╢");
		_con_::put_line(11,16, 7, L"║ 123 选择 │77│ esc 退出 ║");
		_con_::put_line(11,17, 7, L"╚══════════╧══╧══════════╝");
		_con_::put_line(17, 8,10,       L"┌────────────┐");
		_con_::put_line(17, 9,10,       L"│ 进销存菜单 │");
		_con_::put_line(17,10,10,       L"└────────────┘");
		_con_::put_line(20,11,14,          L"1. ");
		_con_::put_line(20,12,14,          L"2. ");
		_con_::put_line(20,13,14,          L"3. ");
		_con_::put_line(23,11,11,             L"查看");
		_con_::put_line(23,12,11,             L"入库");
		_con_::put_line(23,13,11,             L"出库");
		_con_::put_line(20,14, 0,          L"4. 重置"); // 看不见我!
		_con_::put_line(13,16,10,   L"123 选择");
		_con_::put_line(27,16,10,                 L"esc 退出");

		i32 key;

		for (;;)
		{
			key = _getch();

			switch (key)
			{
			case 49: check_screen(); goto BACK; // '1'
			case 50:    in_screen(); goto BACK; // '2'
			case 51:   out_screen(); goto BACK; // '3'
			case 52: reset_screen(); goto BACK; // '4'
			case 27 :                return;
			}
		}
	}
}


// 查看
inline void check_screen()
{
	i32 key;
	ui64 page = 1, id, i; // 页码, 本页最大下标+1, 循环下标
	std::string name = ""; // 搜索名
	BACKBACK:
	_con_::clear_screen();
	_con_::put_line( 7, 1, 7, L"╔══════════════════════════════════╗");
	_con_::put_line( 7, 2, 7, L"║           ┌──────────┐           ║");
	_con_::put_line( 7, 3, 7, L"║           │ 你的仓库 │           ║");
	_con_::put_line( 7, 4, 7, L"║           └──────────┘           ║");
	_con_::put_line( 7, 5, 7, L"║  7                               ║");
	_con_::put_line( 7, 6, 7, L"║  数量 7                          ║");
	_con_::put_line( 7, 7, 7, L"║  77                              ║");
	_con_::put_line( 7, 8, 7, L"║  数量 77                         ║");
	_con_::put_line( 7, 9, 7, L"║  777                             ║");
	_con_::put_line( 7,10, 7, L"║  数量 777                        ║");
	_con_::put_line( 7,11, 7, L"║  7777                            ║");
	_con_::put_line( 7,12, 7, L"║  数量 7777                       ║");
	_con_::put_line( 7,13, 7, L"║  77777                           ║");
	_con_::put_line( 7,14, 7, L"║  数量 77777                      ║");
	_con_::put_line( 7,15, 7, L"║  777777                          ║");
	_con_::put_line( 7,16, 7, L"║  数量 777777                     ║");
	_con_::put_line( 7,17, 7, L"║  7777777                         ║");
	_con_::put_line( 7,18, 7, L"║  数量 7777777                    ║");
	_con_::put_line( 7,19, 7, L"║                                  ║"); // 这一行可别加
	_con_::put_line( 7,20, 7, L"║ ←↑上一页   第 7777 页   下一页↓→ ║");
	_con_::put_line( 7,21, 7, L"╟──────────┬────────────┬──────────╢");
	_con_::put_line( 7,22, 7, L"║ 方向换页 │ s 进入搜索 │ esc 返回 ║");
	_con_::put_line( 7,23, 7, L"╚══════════╧════════════╧══════════╝");
	_con_::put_line(19, 2,10,            L"┌──────────┐");
	_con_::put_line(19, 3,10,            L"│ 你的仓库 │");
	_con_::put_line(19, 4,10,            L"└──────────┘");
	_con_::put_line( 9,22,10,  L"方向换页");
	_con_::put_line(20,22,10,             L"s 进入搜索");
	_con_::put_line(33,22,10,                          L"esc 返回");
	BACK:

	// 打印搜索 //
	if (!name.empty())
	{
		_con_::gotoxy( 9,19); _con_::set_color( 0, 8);
		std::fputs(("搜索 " + name).c_str(), stdout);
	}

	// 页码 //
	if (page == 0) { page = (tmp.size() + 6) / 7; }	// 越下界
	if (tmp.size() < page * 7 - 6) { page = 1; } 	// 越上界
	_con_::gotoxy(23,20); _con_::set_color( 0, 7);
	std::printf("%4zu", page);

	// 打印物品 //
	id = page * 7 > tmp.size() ? tmp.size() : page * 7; // 上界 + 1

	for (i = page * 7 - 7; i < id; ++i)
	{
		_con_::erase_line(i % 7 * 2 + 5); // 万一你输了很长的呢
		_con_::put_line( 7, i % 7 * 2 + 5, 7, L"║                                  ║");
		_con_::put_line(10, i % 7 * 2 + 6, 8,    L"数量");

		_con_::gotoxy(10, i % 7 * 2 + 5); _con_::set_color( 0,14);
		std::fputs(tmp[i].name.c_str(), stdout);
		_con_::gotoxy(15, i % 7 * 2 + 6); _con_::set_color( 0,11);
		std::printf("%-27lld", tmp[i].n);
	}

	for (i = id; i < page * 7; ++i)	// 没满
	{
		_con_::erase_line(i % 7 * 2 + 5); // 万一你输了很长的呢
		_con_::put_line( 7, i % 7 * 2 + 5, 7, L"║                                  ║");
		_con_::put_line( 7, i % 7 * 2 + 6, 7, L"║                                  ║"); // 把"数量"去掉
	}

	// 按键 //
	for (;;)
	{
		key = _getch();

		switch (key)
		{
		case 0: case 224: // 方向键
			key = _getch();
			switch (key)
			{
			case 72: case 75: page--; break;
			case 77: case 80: page++; break;
			}
			goto BACK;
		case 115: case 83: // 's' 'S'
			search_screen(name);
			page = 1;
			goto BACKBACK;
		case 27: return;
		}
	}
}


// 搜索 (不区分大小写)
inline void search_screen(std::string & name)
{
	_con_::clear_screen();
	_con_::put_line( 8, 8, 7, L"┌──────────────┬──────────────┐");
	_con_::put_line( 8, 9, 7, L"│  enter 确认  │ 输入空白返回 │");
	_con_::put_line( 8,10, 7, L"└──────────────┴──────────────┘");
	_con_::put_line(15,11, 7,        L"┌────────────────┐");
	_con_::put_line(15,12, 7,        L"│ 你的名字是啥呢 │");
	_con_::put_line(15,13, 7,        L"└────────────────┘");
	_con_::put_line(11, 9,10,    L"enter 确认");
	_con_::put_line(25, 9,10,                  L"输入空白返回"); // 懒得写清除搜索了
	_con_::put_line(17,12,11,          L"你的名字是啥呢");

	// 输入 //
	_con_::show_cursor();
	_con_::gotoxy( 3,14); _con_::set_color( 0, 7); // 改输入时的位置颜色
	std::getline(std::cin, name);
	_con_::hide_cursor();
	search(name);
}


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
		if (isspace(cast_<ui8>(name[i]))) { name[i] = '_'; } // 所有cin会停的都改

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


// 重置
inline void reset_screen()
{
	_con_::clear_screen();
	_con_::put_line( 2, 1, 7, L"你按了4, 对吧? ");
	_con_::put_line( 8, 1,12,       L"4");
	_con_::put_line( 2, 2, 7, L"接下来会进行一个很危险的操作, ");
	_con_::put_line( 2, 3, 7, L"那就是会把你的仓库重置, ");
	_con_::put_line(22, 3,12,                   L"重置");
	_con_::put_line( 2, 4, 7, L"并且无法挽回. ");
	_con_::put_line( 8, 4,12,     L"无法挽回");
	_con_::put_line( 2, 5, 7, L"你考虑清楚. ");
	_con_::put_line( 2, 7,14, L"按 esc 返回, 按 enter 确认进行. ");
	_con_::put_line( 5, 7,12,    L"esc");
	_con_::put_line(18, 7,12,                 L"enter");

	i32 key;

	for (;;)
	{
		key = _getch();
		if (key == 13) { break; } // enter
		if (key == 27) { return; } // esc
	}

	_con_::erase_line(7);

	if (CopyFileA((STOCK + ".copy").c_str(), STOCK.c_str(), false))
	{
		_con_::put_line( 0, 7,11, L"  OK啊, 也是完成了. ");
	}
	else
	{
		_con_::put_line( 0, 7,11, L"  我去, 居然失败了. ");
	}

	load();

	_con_::gotoxy( 0, 8); _con_::set_color( 0, 7);
	_con_::then();
}


// 仓库进销存
// 初始设置 //
inline i32 run()
{
	// 初始设置 //
	_con_::init_cp();
	_con_::set_console_font();
	_con_::lock_window();
	_con_::set_size(0, 0, min_W, min_H);
	_con_::get_size(_con_::C_col, _con_::C_row);
	_con_::hide_cursor();
	_con_::clear_screen();

	// 读仓库 //
	if (!load())
	{
		_con_::set_color( 0,11);
		std::printf("\n\t我很不幸地告诉你,\n");					_con_::then();
		std::printf("\t仓库打开失败了. \n");					_con_::then();
		std::printf("\t不知道是什么杀毒软件把钥匙夺走了, \n");	_con_::then();
		std::printf("\t还是你没给我钥匙. \n");					_con_::then();
		std::printf("\t建议你把我加入信任名单. \n");			_con_::then();
		std::printf("\t不过如果你连仓库都没有, \n");			_con_::then();
		std::printf("\t别来找我. \n");
		_con_::set_color( 0, 7);
		_con_::show_cursor();
		_con_::unlock_window();
		return 0;
	}

	check_stock();

	main_screen();

	// 写仓库 //
	if (!save())
	{
		_con_::set_color( 0,11);
		std::printf("\n\t要是你看见这句话了, 说明你很幸运, \n");	_con_::then();
		std::printf("\t因为你保存失败了. \n");						_con_::then();
		std::printf("\t你之前的操作全白费了. \n");					_con_::then();
		std::printf("\t这就像你的文档没有保存, 突然就停电了. \n");	_con_::then();
		std::printf("\t当然如果你不是台式机就没有事. \n");			_con_::then();
		std::printf("\t至于为什么不是每次操作完就保存, \n");		_con_::then();
		std::printf("\t你问老师去. \n");
		_con_::set_color( 0, 7);
	}

	_con_::show_cursor();
	_con_::unlock_window();
	_con_::set_color( 0, 7);
	return 0;
}

}	// namespace _ui_

}	// namespace _warehouse_
