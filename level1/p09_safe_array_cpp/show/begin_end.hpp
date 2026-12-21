#pragma once

#include "../../common/console.hpp"
#include "ui.hpp"

#include <cstdio>
#include <iostream>
#include <sstream>


namespace safe_array
{

namespace show
{

inline void begin()
{
	con::hide_cursor();
	con::clear_screen();

	setvbuf(stdout, nullptr, _IONBF, 0);   // 关缓冲: 实时输出, 崩了也能看到位置
	out(0, C_TITLE, L"╔" + std::wstring(58, L'═') + L"╗");
	out(0, C_TITLE, frame(L"自实现容器  my_vector<T>  /  my_any"));
	out(0, C_TITLE, frame(L"全 功 能 演 示  (正常 / 非正常 / 冷门)"));
	out(0, C_TITLE, L"╚" + std::wstring(58, L'═') + L"╝");
}


inline void end()
{
	out(L"");
	out(0, C_TITLE, L"╔" + std::wstring(58, L'═') + L"╗");
	out(0, C_TITLE, frame(L"演 示 结 束"));
	out(0, C_TITLE, L"╚" + std::wstring(58, L'═') + L"╝");

	con::then();
	con::show_cursor();
}

}	// namespace show

}	// namespace safe_array
