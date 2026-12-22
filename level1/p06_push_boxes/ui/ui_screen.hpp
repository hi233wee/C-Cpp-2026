#pragma once

#include "../../common/console.hpp"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <system_error>

#include <conio.h>
#include <windows.h>
#include <utility>
#include <vector>


namespace _push_boxes_
{

namespace _ui_
{

// 1-15 随机颜色, 避开黑色
inline i32 Rand_color()
{
    static std::random_device RD;
    static std::mt19937 RNG(RD());
	static std::uniform_int_distribution<i32> RAND_COLOR(1, 15);
	return RAND_COLOR(RNG);
}


// 设置皮肤
inline void set_skins()
{
	for (ui64 i = 0; i < SKINS.size(); ++i)
	{
		DISP[cast_<ui8>(SKINS[i][0][0])] = SKINS[i][skin[i]]; // 非 ASCLL 首位大于 127
	}
}


// 选关界面 // 返回是否进入
inline bool level_screen()
{
	// 没有关卡 //
	if (LEVELS.empty())
	{
		_con_::clear_screen();
		_con_::put_line( 3, 2,12,   L"我关卡文件呢?");
		_con_::put_line( 3, 3, 7,   L"levels/ 里怎么啥也没有?");
		_con_::put_line( 0, 4, 7, L"按任意键继续...");
		_getch();
		return false;
	}

	i32 key;
	ui64 page = 1, id, i; // 页码, 本页最大下标 + 1 , 循环下标
	
	_con_::clear_screen();
	_con_::put_line( 2, 1, 7, L"╔════════════════════════════════════════════════╗");
	_con_::put_line( 2, 2, 7, L"║                   ┌────────┐                   ║");
	_con_::put_line( 2, 3, 7, L"║                   │ 选关卡 │                   ║");
	_con_::put_line( 2, 4, 7, L"║                   └────────┘                   ║");
	_con_::put_line( 2, 5, 7, L"║ 1. level_1   ————: 7777 ——  ———— 77777.777 ——  ║");
	_con_::put_line( 2, 6, 7, L"║ 2. level_2   ————: 7777 ——  ———— 77777.777 ——  ║");
	_con_::put_line( 2, 7, 7, L"║ 3. level_3   ————: 7777 ——  ———— 77777.777 ——  ║");
	_con_::put_line( 2, 8, 7, L"║ 4. level_4   ————: 7777 ——  ———— 77777.777 ——  ║");
	_con_::put_line( 2, 9, 7, L"║ 5. level_5   ————: 7777 ——  ———— 77777.777 ——  ║");
	_con_::put_line( 2,10, 7, L"║ 6. level_6   ————: 7777 ——  ———— 77777.777 ——  ║");
	_con_::put_line( 2,11, 7, L"║ 7. level_7                     ——————————————  ║");
	_con_::put_line( 2,12, 7, L"║   ←↑上一页        第 7777 页        下一页↓→   ║");
	_con_::put_line( 2,13, 7, L"╟──────────┬───────┬──────────┬───────┬──────────╢");
	_con_::put_line( 2,14, 7, L"║ 数字选关 │ 7 7 7 │ 方向换页 │ 7 7 7 │ esc 退出 ║");
	_con_::put_line( 2,15, 7, L"╚══════════╧═══════╧══════════╧═══════╧══════════╝");
	_con_::put_line(24, 3,10,                       L"选关卡");
	_con_::put_line( 4,14,10,   L"数字选关");
	_con_::put_line(23,14,10,                      L"方向换页");
	_con_::put_line(42,14,10,                                         L"esc 退出");
	BACK:

	// 页码 //
	if (page == 0) { page = (LEVELS.size() + 6) / 7; }	// 越下界
	if (LEVELS.size() < page * 7 - 6) { page = 1; } 	// 越上界
	_con_::gotoxy(25,12); _con_::set_color( 0, 7);
	std::printf("%4zu", page);

	// 本页关卡 //
	id = page * 7 > LEVELS.size() ? LEVELS.size() : page * 7; // 上界 + 1

	for (i = page * 7 - 7; i < id; i++)
	{
		_con_::gotoxy( 4, i % 7 + 5);

		// 编号与名字 //
		_con_::set_color( 0,14); std::printf("%d. ", cast_<i32>(i % 7 + 1));
		_con_::set_color( 0, 7); std::printf("%-9s", LEVELS[i].c_str());

		// 历史最佳 //
		std::map<std::string, std::pair<i32, i32>>::iterator it = BESTS.find(LEVELS[i]);

		if (it != BESTS.end())
		{
			_con_::set_color( 0, 3); std::printf("  最佳: ");
			_con_::set_color( 0,11); std::printf("%4d", it->second.first);
			_con_::set_color( 0, 3); std::printf(" 步  用时 ");
			_con_::set_color( 0,11); std::printf("%9.3lf", it->second.second / 1000.0);
			_con_::set_color( 0, 3); std::printf(" 秒");
		}
		else
		{
			_con_::set_color( 0, 8); std::printf("                   还没有人征服过");
		}
	}

	for (i = id; i < page * 7; ++i) // 没满
	{
		_con_::put_line( 2, i % 7 + 5, 7, L"║                                                ║");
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
		case 27: return false;
		}
		if (49 <= key && key <= 55) // '1'-'7'
			if (page * 7 + key - 56 < id)	// 我已化简
			{
				CHOSEN = LEVELS[page * 7 + key - 56];
				return true;
			}
	}
}


// 选皮肤界面
inline void skin_screen()
{
	// 没皮肤 //
	if (SKINS.empty())
	{
		_con_::put_line( 3, 0,12,   L"没皮肤?");
		_con_::put_line( 3, 1,14,   L"不管怎样, 我这没有, 你只能用原始的");
		_con_::put_line( 0, 2, 7, L"按任意键继续...");
		_getch();
		return;
	}

	_con_::set_size(0, 10 + SKINS.size(), min_W, min_H);
	_con_::clear_screen();
	_con_::put_line(18, 1               , 7, L"╔════════════════╗");
	_con_::put_line(18, 2               , 7, L"║   ┌────────┐   ║");
	_con_::put_line(18, 3               , 7, L"║   │ 选皮肤 │   ║");
	_con_::put_line(18, 4               , 7, L"║   └────────┘   ║");

	for (ui64 i = 0; i < SKINS.size(); ++i)
	{
		_con_::put_line(18, 5 + i       , 7, L"║  [ 7 ]  - 7 -  ║");
	}

	_con_::put_line(18, 5 + SKINS.size(), 7, L"╟────────────────╢");
	_con_::put_line(18, 6 + SKINS.size(), 7, L"║    方向选择    ║");
	_con_::put_line(18, 7 + SKINS.size(), 7, L"║ esc 确认并退出 ║");
	_con_::put_line(18, 8 + SKINS.size(), 7, L"╚════════════════╝");
	_con_::put_line(24, 3               ,10,       L"选皮肤");
	_con_::put_line(23, 6 + SKINS.size(),10,      L"方向选择");
	_con_::put_line(20, 7 + SKINS.size(),10,   L"esc 确认并退出");

	for (ui64 i = 0; i < SKINS.size(); ++i)
	{
		_con_::gotoxy(21, 5 + i); _con_::set_color( 0, 8);
		std::printf("  %s    - %s -", SKINS[i][0].c_str(), SKINS[i][skin[i]].c_str());
	}

	i32 key;
	ui64 i = 0;

	for (;;)
	{
		BACK:

		// 恢复上下 //
		if (i >= 1)
		{
			_con_::gotoxy(21, 4 + i); _con_::set_color( 0, 8);
			std::printf("  %s    - %s -", SKINS[i - 1][0].c_str(), SKINS[i - 1][skin[i - 1]].c_str());
		}
		else	// 选中第一个
		{
			_con_::gotoxy(21, 4 + SKINS.size()); _con_::set_color( 0, 8);
			std::printf("  %s    - %s -", SKINS[SKINS.size() - 1][0].c_str(), SKINS[SKINS.size() - 1][skin[SKINS.size() - 1]].c_str());
		}

		if (i + 1 < SKINS.size())
		{
			_con_::gotoxy(21, 6 + i); _con_::set_color( 0, 8);
			std::printf("  %s    - %s -", SKINS[i + 1][0].c_str(), SKINS[i + 1][skin[i + 1]].c_str());
		}
		else	// 选中最后一个
		{
			_con_::gotoxy(21, 5); _con_::set_color( 0, 8);
			std::printf("  %s    - %s -", SKINS[0][0].c_str(), SKINS[0][skin[0]].c_str());
		}

		// 选中 //
		_con_::put_line(21, 5 + i, 7, L"[   ]  -   -");
		_con_::gotoxy(23, 5 + i); _con_::set_color( 0,14);
		std::printf("%s", SKINS[i][0].c_str());
		_con_::gotoxy(30, 5 + i); _con_::set_color( 0,11);
		std::printf("%s", SKINS[i][skin[i]].c_str());

		for (;;)
		{
			key = _getch();

			switch (key)
			{
			case 0: case 224:
				key = _getch();
				switch (key)	// 下标判断太恶心
				{
				case 72: i ? --i : i = SKINS.size() - 1;     goto BACK;
				case 80: i + 1 < SKINS.size() ? ++i : i = 0; goto BACK;
				case 75: skin[i] ? --skin[i] : skin[i] = SKINS[i].size() - 1;     goto BACK;
				case 77: skin[i] + 1 < SKINS[i].size() ? ++skin[i] : skin[i] = 0; goto BACK;
				}
				break;
			case 27: set_skins(); return;
			}
		}
	}
}


// 主界面 // 返回是否继续
inline bool main_screen()
{
	for (;;)
	{
		BACK:
		_con_::clear_screen();
		_con_::put_line(14, 4, 7, L"╔════════════════════════╗");
		_con_::put_line(14, 5, 7, L"║        ┌──────┐        ║");
		_con_::put_line(14, 6, 7, L"║        │ 菜单 │        ║");
		_con_::put_line(14, 7, 7, L"║        └──────┘        ║");
		_con_::put_line(14, 8, 7, L"║        1. 选关         ║");
		_con_::put_line(14, 9, 7, L"║        2. 皮肤         ║");
		_con_::put_line(14,10, 7, L"╟──────────┬──┬──────────╢");
		_con_::put_line(14,11, 7, L"║ 数字选择 │77│ esc 退出 ║");
		_con_::put_line(14,12, 7, L"╚══════════╧══╧══════════╝");
		_con_::put_line(23, 5,10,          L"┌──────┐");
		_con_::put_line(23, 6,10,          L"│ 菜单 │");
		_con_::put_line(23, 7,10,          L"└──────┘");
		_con_::put_line(23, 8,14,          L"1.");
		_con_::put_line(23, 9,14,          L"2.");
		_con_::put_line(26, 8,11,             L"选关");
		_con_::put_line(26, 9,11,             L"皮肤");
		_con_::put_line(16,11,10,   L"数字选择");
		_con_::put_line(30,11,10,                 L"esc 退出");
		i32 key;

		for (;;)
		{
			key = _getch();

			switch (key)
			{
			case 27: return false;
			case 50: skin_screen(); goto BACK; // '2'
			case 49: // '1'
				if (level_screen()) { return true; }
				goto BACK;
			}
		}
	}
}


// 通关画面 // 返回是否重开
inline bool end_screen(bool is_best)
{
	_con_::set_color( 0, 7); // 防止背景色
	_con_::clear_screen();
	_con_::set_size(0, 0, min_W, min_H); // 复原
	_con_::put_line( 2, 1,10, L"================================================");
	_con_::put_line(14, 2,14,             L"* * *");
	_con_::put_line(21, 2,12,                    L"你 过 关 !");
	_con_::put_line(33, 2,14,                                L"* * *");
	_con_::put_line( 2, 3,10, L"================================================");
	_con_::put_line(12, 5,14,           L"*    *    *    *    *    *");
	_con_::put_line(10, 6,14,         L"*      Y O U   W I N ! !     *");
	_con_::put_line(12, 7,14,           L"*    *    *    *    *    *");
	_con_::put_line( 3, 9, 7,   L"通关总耗时: ");
	_con_::put_line( 5,10, 7,     L"消耗步数: ");
	_con_::put_line( 5,12, 7,     L"历史最佳: ");
	_con_::put_line( 1,14, 7, L"按'esc'返回选关 | 按'r'重开");

	// 耗时 //
	_con_::gotoxy(14, 9); _con_::set_color( 0,11);
	std::printf("        %9.3lf 秒", MS / 1000.0);

	// 步数 //
	_con_::gotoxy(14,10); _con_::set_color( 0,11);
	std::printf("%4d 步", STEP);

	// 最佳 //
	_con_::gotoxy(14,12);

	if (is_best)
	{
		_con_::set_color( 0,10); std::printf("%4d 步 %9.3lf 秒 新纪录! 裱起来!", STEP, MS / 1000.0);
	}
	else
	{
		_con_::set_color( 0,11); std::printf("%4d 步 %9.3lf 秒", BESTS[CHOSEN].first, BESTS[CHOSEN].second / 1000.0);
	}

	// 闪烁 + 退出 //
	i32 key;

	for (;;)
	{
		_con_::put_line(17, 6, Rand_color(), L"Y O U   W I N ! !");
		Sleep(100);

		if (_kbhit())
		{
			key = _getch();

			switch (key)
			{
			case 27:           return false;
			case 82: case 114: return true; // 'R' 'r'
			}
		}
	}
}

}	// namespace _ui_

}	// namespace _push_boxes_
