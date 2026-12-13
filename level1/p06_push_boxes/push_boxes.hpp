#pragma once

#include "../common/type.hpp"

#include <fstream>
#include <map>
#include <random>
#include <string>
#include <vector>

#include <filesystem>


namespace push_boxes
{

// 窗口大小
ci32 min_W = 54;	// 最小宽度 (选关 50 + 左右各留 2)
ci32 min_H = 17;	// 最小高度 (选关 15 + 上下各留 1)

std::random_device RD;
std::mt19937 RNG(RD());
std::uniform_int_distribution<i32> RAND_COLOR(1, 15); // 1-15 随机颜色, 避开黑色
inline i32 Rand_color();


// 关卡 //

const std::string DIR = R"(levels\)";				// 关卡文件夹
const std::string NAME = R"(level_*)"; 				// 关卡命名方式
const std::string EXTENTION = R"(.push_boxes)"; 	// 关卡后缀
std::vector<std::string> LEVELS; 					// 关卡目录 (名字)


const std::string SCORE = R"(score.push_boxes)"; 	// 成绩文件夹
const std::string SKIN = R"(skins.push_boxes)"; 	// 皮肤文件
std::map<std::string, std::pair<i32, i32>> BESTS; 	// 每关历史最佳步数和时间(名字)
std::vector<std::vector<std::string>> SKINS; 		// 皮肤表
std::string DISP[256]; 								// 字符映射


std::vector<ui64> skin; 		// 当前选的皮肤
std::string CHOSEN; 			// 选的关卡(名字)
std::vector<std::string> MAP; 	// 地图
i32 TARGET, ON; 				// 目标 / 被填满的目标
i32 px, py; 					// 玩家初始位置
ui64 map_W; 					// 地图宽
i32 OX, OY; 					// 偏移量
i32 STEP, MS; 					// 步数 / 秒数


// 随机函数 //

inline i32 Rand_color()	// 随机颜色
{
	return RAND_COLOR(RNG);
}


std::string base_name(std::string s)	// 去掉路径,只留文件名
{
	ui64 p = s.find_last_of("\\/");
	s = p == std::string::npos ? s : s.substr(p + 1);
	p = s.find_last_of(".");

	return p == std::string::npos ? s : s.substr(0, p);
}


i32 level_num(const std::string& s)	// 从文件名里抠出关卡号
{
	i32 n = 0;

	for (ui64 i = 0; i < s.size(); i++)
		if (s[i] >= 48 && s[i] <= 57) { n = n * 10 + s[i] - 48; } // '0' '9'
	return n;
}


// 修改地图
void map_change(i32 x, i32 y, i32 nx, i32 ny)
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
void set_skins()
{
	for (ui64 i = 0; i < SKINS.size(); ++i)
	{
		DISP[cast_<ui8>(SKINS[i][0][0])] = SKINS[i][skin[i]]; // 非 ASCLL 首位大于 127
	}
}

}	// namespace push_boxes
