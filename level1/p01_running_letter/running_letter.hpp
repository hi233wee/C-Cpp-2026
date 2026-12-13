#pragma once

#include "../common/type.hpp"

#include <string>

#include <windows.h>


namespace running_letter
{

inline std::wstring to_wide(const std::string& u)
{
	std::wstring s;	// 宽字符串, 支持中文
	i32 n = MultiByteToWideChar(CP_UTF8, 0, u.c_str(), u.size(), NULL, 0);
	s.resize(n);	// 先看长度, 防止下标越界
	if (n > 0) { MultiByteToWideChar(CP_UTF8, 0, u.c_str(), u.size(), &s[0], n); }

	return s;
}


inline void step(i32& x, i32& y, i32& o, i32 w, i32 W, i32 H)
{
	// 右 //
	  if (x + w > W && o == 0) { o = 1; }
	else if (o == 0) { ++x; }

	// 下 //
	else if (y >= H && o == 1) { o = 2; }
	else if (o == 1) { ++y; }

	// 左 //
	else if (x <= 0 && o == 2) { o = 3; }
	else if (o == 2) { --x; }

	// 上 //
	else if (y <= 0 && o == 3) { o = 0; }
	else if (o == 3) { --y; }
}

}	// namespace running_letter
