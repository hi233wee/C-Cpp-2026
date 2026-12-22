#pragma once

#include "../common/type.hpp"
#include "ui/push_boxes_ui.hpp"
#include "ui/ui_screen.hpp"
#include "ui/ui_play.hpp"
#include "data/load.hpp"
#include "data/save.hpp"

#include <map>
#include <string>
#include <vector>


namespace _push_boxes_
{

// 修改地图
inline void map_change(i32 x, i32 y, i32 nx, i32 ny)
{
	switch (MAP[y][x])
	{
	case 36: // '$'
		MAP[y][x] = 32; // ' '
		switch (MAP[ny][nx])
		{
		case 46: MAP[ny][nx] = 42; ON++; break; // '.' '*'
		case 32: MAP[ny][nx] = 36; break; // ' ' '$'
		} break;

	case 64: // '@'
		MAP[y][x] = 32; // ' '
		switch (MAP[ny][nx])
		{
		case 46: MAP[ny][nx] = 43; break; // '.' '+'
		case 32: MAP[ny][nx] = 64; break; // ' ' '@'
		} break;

	case 42: // '*'
		MAP[y][x] = 46; ON--; // '.'
		switch (MAP[ny][nx])
		{
		case 46: MAP[ny][nx] = 42; ON++; break; // '.' '*'
		case 32: MAP[ny][nx] = 36; break; // ' ' '$'
		} break;

	case 43: // '+'
		MAP[y][x] = 46; // '.'
		switch (MAP[ny][nx])
		{
		case 46: MAP[ny][nx] = 43; break; // '.' '+'
		case 32: MAP[ny][nx] = 64; break; // ' ' '@'
		} break;
	}
}


// 设置皮肤
inline void set_skins()
{
	for (ui64 i = 0; i < SKINS.size(); ++i)
	{
		DISP[cast_<ui8>(SKINS[i][0][0])] = SKINS[i][skin[i]]; // 非 ASCLL 首位大于 127
	}
}

// 推箱子
inline i32 run()
{
	_ui_::init();
	for (i32 i = 0; i < 256; ++i) { DISP[i] = i; }

	load_scores();
	load_skins();
	find_levels();

	_ui_::main_screen();

	_ui_::end();
	return 0;
}

}	// namespace _push_boxes_
