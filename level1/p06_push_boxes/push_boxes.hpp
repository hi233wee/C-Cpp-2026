#pragma once

#include "../common/type.hpp"

#include <map>
#include <random>
#include <string>
#include <utility>
#include <vector>


namespace _push_boxes_
{

// 窗口大小
inline constexpr i32 min_W = 54;	// 最小宽度 (选关 50 + 左右各留 2)
inline constexpr i32 min_H = 17;	// 最小高度 (选关 15 + 上下各留 1)

inline std::random_device RD;
inline std::mt19937 RNG(RD());
inline std::uniform_int_distribution<i32> RAND_COLOR(1, 15); // 1-15 随机颜色, 避开黑色
inline i32 Rand_color();


// 关卡 //

inline const std::string DIR = R"(levels\)";				// 关卡文件夹
inline const std::string NAME = R"(level_*)"; 				// 关卡命名方式
inline const std::string EXTENSION = R"(.push_boxes)"; 	// 关卡后缀
inline std::vector<std::string> LEVELS; 					// 关卡目录 (名字)


inline const std::string SCORE = R"(score.push_boxes)"; 	// 成绩文件夹
inline const std::string SKIN = R"(skins.push_boxes)"; 	// 皮肤文件
inline std::map<std::string, std::pair<i32, i32>> BESTS; 	// 每关历史最佳步数和时间 (名字)
inline std::vector<std::vector<std::string>> SKINS; 		// 皮肤表
inline std::string DISP[256]; 								// 字符映射


inline std::vector<ui64> skin; 		// 当前选的皮肤
inline std::string CHOSEN; 			// 选的关卡 (名字)
inline std::vector<std::string> MAP; 	// 地图
inline i32 TARGET, ON; 				// 目标 / 被填满的目标
inline i32 px, py; 					// 玩家初始位置
inline ui64 map_W; 					// 地图宽
inline i32 OX, OY; 					// 偏移量
inline i32 STEP, MS; 					// 步数 / 秒数


// 随机函数 //

inline i32 Rand_color()	// 随机颜色
{
	return RAND_COLOR(RNG);
}


inline std::string base_name(const std::string& s)	// 去掉路径, 只留文件名
{
	ui64 p = s.find_last_of("\\/");
	std::string t = p == std::string::npos ? s : s.substr(p + 1);
	p = t.find_last_of(".");

	return p == std::string::npos ? t : t.substr(0, p);
}


inline i32 level_num(const std::string& s)	// 从文件名里抠出关卡号
{
	i32 n = 0;

	for (ui64 i = 0; i < s.size(); i++)
		if (s[i] >= 48 && s[i] <= 57) { n = n * 10 + s[i] - 48; } // '0' '9'
	return n;
}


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

}	// namespace _push_boxes_
