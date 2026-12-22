#pragma once

#include "../common/console.hpp"
#include "push_boxes.hpp"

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

inline void draw_cell(i32 x, i32 y);
inline void draw_map();
inline bool end_screen();
inline void level_screen();
inline bool run_game();
inline void skin_screen();


inline constexpr ci8* COLOR_NAMES[16] = // 颜色模版
{"黑色","深蓝","深绿","青色","深红","紫色","暗黄","浅灰","深灰","亮蓝","亮绿","亮青","亮红","亮紫","黄色","白色"};
// 0      1      2      3     4      5      6      7     8      9     10     11     12     13    14     15  //

// 存取 //

// 扫描关卡文件夹
inline void find_level()
{
	LEVELS.clear();

	WIN32_FIND_DATAA data;
	HANDLE HFFF = FindFirstFileA((DIR + NAME + EXTENSION).c_str(), &data); // 超级拼装

	if (HFFF != INVALID_HANDLE_VALUE)
	{
		do { LEVELS.push_back(base_name(data.cFileName)); } // 存
		while (FindNextFileA(HFFF, &data));

		// 搜完了 //
		FindClose(HFFF);
	}

	for (ui64 i = 0; i < LEVELS.size(); i++)
		for (ui64 j = i + 1; j < LEVELS.size(); j++)
		{
			if (level_num(LEVELS[i]) > level_num(LEVELS[j])) { std::swap(LEVELS[i], LEVELS[j]); } // 排序
		}
}


// 读历史最佳
inline void load_scores()
{
	BESTS.clear();

	std::ifstream in(SCORE);

	if (!in.is_open())
	{
		_con_::put_line( 3, 0,12,   L"出了点小问题, 成绩读取失败了");
		_con_::put_line( 3, 1,14,   L"但是并不影响你玩, 对吗?");
		_con_::put_line( 0, 2, 7, L"按任意键继续...");
		_getch();
		return;
	}

	std::string name;
	i32 step, ms;

	while (in >> name >> step >> ms)
	{
		BESTS[name].first  = step;
		BESTS[name].second = ms  ;
	}
}


// 保存, 返回是否新纪录
inline bool save_score()
{
	std::map<std::string, std::pair<i32, i32>>::iterator it = BESTS.find(CHOSEN);

	if (it != BESTS.end())
	{
		if (it->second.first < STEP) { return false; } // 步数更差
		if (it->second.first == STEP && it->second.second <= MS) { return false; } // 秒数不小
	}

	BESTS[CHOSEN].first  = STEP;
	BESTS[CHOSEN].second = MS  ;
	std::ofstream out(SCORE + ".tmp"); // 临时文件, 防止写到一半停了

	for (it = BESTS.begin(); it != BESTS.end(); ++it)
	{
		out << it->first         << " "
			<< it->second.first  << " "
			<< it->second.second << "\n";
	}

	if (!out.good())	// 写到一半出错 (磁盘满 / 无权限)
	{
		out.close();
		_con_::put_line( 3, 0,12,   L"emmm, 坏了, 保存失败了");
		_con_::put_line( 3, 1,14,   L"哎呀不管了, 先祝贺你再说");
		_con_::put_line( 0, 2, 7, L"按任意键继续...");
		_getch();
		return true;
	}

	out.close(); // 防止阻碍合并
	std::error_code ec;
	std::filesystem::rename(SCORE + ".tmp", SCORE, ec); // 合并

	if (ec)	// 有错误信息
	{
		_con_::put_line( 3, 0,12,   L"emmm, 坏了, 保存失败了");
		_con_::put_line( 3, 1,14,   L"哎呀不管了, 先祝贺你再说");
		_con_::put_line( 0, 2, 7, L"按任意键继续...");
		_getch();
	}

	return true;
}


inline void load_skins()
{
	SKINS.clear();
	skin.clear();

	std::ifstream in(SKIN);

	if (!in.is_open())
	{
		_con_::put_line( 3, 0,12,   L"噢, 我的上帝, 皮肤文件开不了");
		_con_::put_line( 3, 1,14,   L"所以, 我将以原始皮肤启动!");
		_con_::put_line( 0, 2, 7, L"按任意键继续...");
		_getch();
		return;
	}

	std::vector<std::string> tmp;
	std::string tmps;
	i32 c = in.get(); // 一个合法的多字节 UTF-8, 中间没有 ASCLL

	while (c != ';' && c != EOF)
	{
		tmp.clear();

		while (c != '\n' && c != EOF)
		{
			tmps.clear();

			do	// 完整读多字节, 同时防止跳过第一个 ' '
			{
				tmps += c;
				c = in.get();
			} while (c != ' ' && c != '\n' && c != EOF);
			tmp.push_back(tmps);

			while (c == ' ') { c = in.get(); } // 去中间空
		}

		if (!tmp.empty())
		{
			SKINS.push_back(tmp);
			skin.push_back(tmp.size() >= 2 ? 1 : 0); // 默认第二个
		}

		// 先去空格后去换行, 防止第一个空格被去 //
		while (c == ' ' ) { c = in.get(); }  // 去末尾空格
		while (c == '\n') { c = in.get(); }  // 去末尾换行
	}

	if (SKINS.empty())
	{
		_con_::put_line( 3, 0,12,   L"哈? 为什么读不出皮肤?");
		_con_::put_line( 3, 1,14,   L"我将以默认形态出击");
		_con_::put_line( 0, 2, 7, L"按任意键继续...");
		_getch();
		return;
	}
	// 检查格式并对空格特殊照顾 //
	for (ui64 i = 0; i < SKINS.size(); ++i)
	{
		if (SKINS[i][0].size() != 1)	// 先判大小再取 [0], 防止越界
		{
			_con_::put_line( 3, 0,12,   L"嘿, 这有皮肤不对劲");
			_con_::put_line( 3, 1,14,   L"虽然但是你应该只有在选皮肤时才能发现");
			_con_::put_line( 0, 2, 7, L"按任意键继续...");
			_getch();
			continue;
		}
		if (skin[i] >= SKINS[i].size()) { skin[i] = 0; }
		if (SKINS[i][0][0] == ' ') { skin[i] = 0; }
	}
}


// 读关卡文件
inline bool load_level()
{
	MAP.clear();
	map_W = 0;

	std::ifstream in(DIR + CHOSEN + EXTENSION); // 选的关卡路径
	if (!in.is_open()) { return false; }

	// 读地图 //
	std::string line;

	while (std::getline(in, line))
	{
		if (!line.empty() && line[line.size() - 1] == 13) { line.erase(line.size() - 1); } // 去\r
		if ( line.empty()) { break; } // 空行
		MAP.push_back(line);
		map_W = map_W < line.size() ? line.size() : map_W;
	}

	// 找箱子 / 玩家 / 目标 //
	px = py = -1;
	ON = TARGET = 0;
	i32 BOX = 0, PLAYER = 0;

	for (ui64 y = 0; y < MAP.size(); y++) for (ui64 x = 0; x < MAP[y].size(); x++)
	{
		switch (MAP[y][x])
		{
			case 36: BOX++;                              break; // '$'
			case 64: px = x; py = y; PLAYER++;           break; // '@'
			case 46:                       	   TARGET++; break; // '.'
			case 42: BOX++; ON++;  			   TARGET++; break; // '*' // 箱子在目标点上
			case 43: px = x; py = y; PLAYER++; TARGET++; break; // '+' // 玩家在目标点上
			case 35: case 55: case 32: break; // '#' '7' ' '
			default: return false; // 非法字符
		}
	}
	if (MAP.empty() || px < 0 || TARGET > BOX || !TARGET || PLAYER != 1) { return false; }

	return true;
}


// 游戏 //

inline void start()
{
	BACK: // 我重生了
	_con_::clear_screen();

	// 读关 //
	if (!load_level())
	{
		_con_::put_line( 2, 1,12,   L"你这关卡不对吧");
		_con_::put_line( 2, 2, 7, L"按任意键继续...");
		_getch();
		return;
	}

	// 皮肤 //
	set_skins();

	// 画图 //
	_con_::set_size(map_W, MAP.size() + 4, min_W, min_H); // 上下留两行
	_con_::get_size(_con_::C_col, _con_::C_row);
	OX = (_con_::C_col - map_W     ) / 2;
	OY = (_con_::C_row - MAP.size()) / 2;
	draw_map();

	// 导航 //
	_con_::gotoxy((_con_::C_col - CHOSEN.size()) / 2, 0); _con_::set_color( 0, 7);
	std::printf("%s", CHOSEN.c_str());
	_con_::put_line((_con_::C_col - 36) / 2, _con_::C_row - 2, 7, L"↑↓←→ w/s/a/d 移动 | esc 退出 | r 重开");

	// 游戏 //
	if (run_game()) { goto BACK; } // 结束放在里面
}


// 进行游戏
inline bool run_game()
{
	STEP = 0; // MS 是直接赋值的

	// 开始计时 //
	LARGE_INTEGER frequency, start, end;
	QueryPerformanceFrequency(&frequency);
	QueryPerformanceCounter(&start);

	// 主循环 //
	i32 key, dx, dy, nx, ny, bx, by; // 方向 前面 前前面
	bool PUSHED;

	for (;;)
	{
		dx = dy = 0;

		key = _getch();

		switch (key)
		{
		case 0: case 224: // 功能键 / 方向键
			key = _getch();
			switch (key)
			{
			case 72:  dy = -1; break; // ↑
			case 80:  dy =  1; break; // ↓
			case 75:  dx = -1; break; // ←
			case 77:  dx =  1; break; // →
			} break;
		case 119: case 87: dy = -1; break; // 'w' 'W'
		case 115: case 83: dy =  1; break; // 's' 'S'
		case  97: case 65: dx = -1; break; // 'a' 'A'
		case 100: case 68: dx =  1; break; // 'd' 'D'
		case 114: case 82: return true; // 'r' 'R'
		case 27:           return false;
		}
		if (dx == 0 && dy == 0) { continue; }

		// 前面 //
		nx = px + dx;
		ny = py + dy;
		if (ny < 0 || ny >= (i32)MAP.size() || nx < 0 || nx >= (i32)MAP[ny].size()) { continue; } // 防止越界
		if (MAP[ny][nx] == 35 || MAP[ny][nx] == 55) { continue; } // 撞墙 / 边界 // '#' '7'

		// 前面箱子 //
		PUSHED = false;

		if (MAP[ny][nx] == 36 || MAP[ny][nx] == 42)	// 前面是箱子 // '$' '*'
		{
			bx = nx + dx;
			by = ny + dy;
			if (by < 0 || by >= (i32)MAP.size() || bx < 0 || bx >= (i32)MAP[by].size()) { continue; } // 防止越界
			if (MAP[by][bx] == 35 || MAP[by][bx] == 55) { continue; }  // 箱子撞墙 / 边界 // '#' '7'
			if (MAP[by][bx] == 36 || MAP[by][bx] == 42) { continue; }  // 箱子顶箱子 // '$' '*'
			PUSHED = true;
		}

		if (PUSHED)
		{
			map_change(nx, ny, bx, by); // 推!
			draw_cell(bx, by);
		}

		// 玩家移动 //
		map_change(px, py, nx, ny); // 走!
		draw_cell(nx, ny); draw_cell(px, py);
		px = nx;
		py = ny;
		STEP++;

		// 判断箱子归位 //
		if (ON == TARGET)
		{
			QueryPerformanceCounter(&end); // 结束计时
			MS = cast_<f64>(end.QuadPart - start.QuadPart) / frequency.QuadPart * 1000;

			_con_::set_color( 0, 7); // 防止背景色
			_con_::set_size(0, 0, min_W, min_H); // 复原
			return end_screen();
		}
	}
}


// 绘制 //

// 画一格
inline void draw_cell(i32 x, i32 y)
{
	_con_::gotoxy(x + OX, y + OY);

	switch (MAP[y][x])
	{
		case 36: _con_::set_color( 0, 6); std::fputs(DISP[36].c_str(), stdout); break; // '$' // 没归位: 暗黄
		case 64: _con_::set_color( 0,11); std::fputs(DISP[64].c_str(), stdout); break; // '@' // 玩家: 青
		case 46: _con_::set_color( 0,12); std::fputs(DISP[46].c_str(), stdout); break; // '.' // 目标: 红
		case 42: _con_::set_color( 0,10); std::fputs(DISP[42].c_str(), stdout); break; // '*' // 归位: 绿
		case 43: _con_::set_color( 0, 3); std::fputs(DISP[43].c_str(), stdout); break; // '+' // 玩家在目标: 暗青
		case 35: _con_::set_color( 0,15); std::fputs(DISP[35].c_str(), stdout); break; // '#' // 墙
		case 55: _con_::set_color( 0, 8); std::fputs(DISP[55].c_str(), stdout); break; // '7' // 边界
		case 32: _con_::set_color( 0, 8); std::fputs(DISP[32].c_str(), stdout); break; // ' ' // 空
	}
}


// 绘制整个地图
inline void draw_map()
{
	for (ui64 y = 0; y < MAP.size(); y++)
		for (ui64 x = 0; x < MAP[y].size(); x++)
		{
			draw_cell(x, y);
		}
}


// 界面 //

// 主界面
inline void main_screen()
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
			case 27: return;
			case 49: level_screen(); goto BACK; // '1'
			case 50:  skin_screen(); goto BACK; // '2'
			}
		}
	}
}


// 选关界面
inline void level_screen()
{
	find_level();

	// 没有关卡 //
	if (LEVELS.empty())
	{
		_con_::clear_screen();
		_con_::put_line( 2, 7,12,   L"我关卡文件呢?");
		_con_::put_line( 2, 8, 7,   L"levels里怎么啥也没有?");
		_con_::put_line( 0, 9, 7, L"按任意键继续...");
		_getch();
		return;
	}

	i32 key;
	ui64 page = 1, id, i; // 页码, 本页最大下标 + 1 , 循环下标
	BACKBACK:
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
		case 27: return;
		}
		if (49 <= key && key <= 55) // '1'-'7'
			if (page * 7 + key - 56 < id)	// 我已化简
			{
				CHOSEN = LEVELS[page * 7 + key - 56];
				start();
				goto BACKBACK;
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
				case 72: i ? --i : i = SKINS.size() - 1;   goto BACK;
				case 80: i + 1 < SKINS.size() ? ++i : i = 0; goto BACK;
				case 75: skin[i] ? --skin[i] : skin[i] = SKINS[i].size() - 1;   goto BACK;
				case 77: skin[i] + 1 < SKINS[i].size() ? ++skin[i] : skin[i] = 0; goto BACK;
				} break;
			case 27: return;
			}
		}
	}
}


// 通关画面
inline bool end_screen()
{
	_con_::clear_screen();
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

	if (save_score())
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


// 推箱子
inline i32 run()
{
	// 初始设置 //
	_con_::init_cp();
	_con_::set_console_font();
	_con_::lock_window();
	_con_::set_size(0, 0, min_W, min_H);
	_con_::hide_cursor();
	for (i32 i = 0; i < 256; ++i) { DISP[i] = i; }  // 怎么=还有重载啊

	load_scores();
	_con_::clear_screen(); // 万一你两个都有问题呢
	load_skins();
	main_screen();

	_con_::show_cursor();
	_con_::unlock_window();
	_con_::set_color(0, 7);

	return 0;
}

}	// namespace _ui_

}	// namespace _push_boxes_
