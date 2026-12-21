#pragma once

#include "type.hpp"

#include <string>
#include <cctype>

#include <windows.h>


inline std::wstring to_wide(const std::string& u)
{
	std::wstring s;	// 宽字符串, 支持中文
	i32 n = MultiByteToWideChar(CP_UTF8, 0, u.c_str(), u.size(), NULL, 0);
	s.resize(n);	// 先看长度, 防止下标越界
	if (n > 0) { MultiByteToWideChar(CP_UTF8, 0, u.c_str(), u.size(), &s[0], n); }

	return s;
}


// 读数字
inline i64 rd()
{
	constexpr i64 MAX = 9223372036854775807LL;
	i32 c = std::getchar();
	i64 x = 0;
	bool f = false;

	while (c != EOF && c != '\n' && !std::isdigit(c))
	{
		if (c == '-') { f = true; }
		c = std::getchar();
	}

	if (c == EOF) { return 0; }	// ai 说有神秘原因会输入这个
	while (std::isdigit(c))
	{
		const i64 digit = c - 48;
		if (x > (MAX - digit) / 10)	// 手写溢出检测, i64 边界
		{
			while (std::isdigit(c)) { c = std::getchar(); }	// 吃掉剩余数字
			return f ? -MAX - 1 : MAX;
		}
		x = x * 10 + digit;
		c = std::getchar();
	}

	while (c != EOF && c != '\n') { c = std::getchar(); }	// 清本行剩余
	return f ? -x : x;
}
