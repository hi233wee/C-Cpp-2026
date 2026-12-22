#pragma once

#include "core/TYPE.hpp"
#include "ui/ui_global.hpp"
#include "ui/ui_type.hpp"

#include <SFML/Graphics.hpp>
#include <cstddef>
#include <iostream>
#include <string>


namespace _ui_
{

// 内嵌字体数据 (单文件版由 UI_OPEN 从 ui/font_data.hpp 填入, 普通构建留空)
inline const void* g_font_mem = nullptr;
inline std::size_t g_font_mem_size = 0;

// 同目录字体文件名
inline constexpr ci8 FONT_PATH[] = "msyh.ttf";

inline String U8(ci8* s)
{
	const std::string tmp(s);
	return String::fromUtf8(tmp.begin(), tmp.end());
}

// 优先用内嵌数据, 没有就退回同目录文件
inline void load_font()
{
	bool ok = false;

	if (g_font_mem && g_font_mem_size > 0)
	{
		ok = g_font.openFromMemory(g_font_mem, g_font_mem_size);
	}
	if (!ok)
	{
		ok = g_font.openFromFile(FONT_PATH);
	}
	if (!ok)
	{
		std::cerr << "Failed to load font (embedded / " << FONT_PATH << ")" << std::endl;
	}
}

}	// namespace _ui_
