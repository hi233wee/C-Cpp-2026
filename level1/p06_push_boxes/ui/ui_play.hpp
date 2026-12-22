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

// 游戏 //

inline void start()
{
	BACK: // 我重生了
	_con_::clear_screen();

	// 读关 //
	if (!load_level()) { return; }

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




}	// namespace _ui_

}	// namespace _push_boxes_
