#pragma once

#include <cstddef>


// 内嵌字体数据（单文件版由 win/font_resource.cpp 填，普通构建留空）
namespace ui
{
	inline const void* g_font_mem = nullptr;
	inline std::size_t g_font_mem_size = 0;
}
