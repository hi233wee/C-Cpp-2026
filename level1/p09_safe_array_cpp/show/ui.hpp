#pragma once

#include "../../common/console.hpp"
#include "../../common/type.hpp"
#include "../my/my_error.hpp"
#include "../my/my_vector.hpp"
#include "../my/my_any.hpp"
#include "common.hpp"

#include <cstdio>
#include <iostream>
#include <sstream>
#include <string>

#include <windows.h>


// 这里展示使用

namespace safe_array
{

namespace show
{

// 颜色规范: 标题 / 小节 / 代码 / 结果 / 异常 / 注释
inline constexpr ui16 C_TITLE = 14;
inline constexpr ui16 C_SUB   = 11;
inline constexpr ui16 C_CODE  = 7;
inline constexpr ui16 C_VAL   = 10;
inline constexpr ui16 C_ERR   = 12;
inline constexpr ui16 C_NOTE  = 9;


// 右侧填充空格
inline std::wstring pad(std::wstring s, i32 w)
{
	const i32 d = w - con::disp_width(s);
	if (d > 0) { s.append(static_cast<size_t>(d), L' '); }
	return s;
}


// 左右填充空格, 字符串居中
inline std::wstring center(const std::wstring& s, i32 w)
{
	const i32 d = w - con::disp_width(s);
	if (d <= 0) { return s; }
	return std::wstring(static_cast<size_t>(d / 2), L' ') + s
		+ std::wstring(static_cast<size_t>(d - d / 2), L' ');
}


// 转宽字符串
inline std::wstring to_wide(const std::string& u)
{
	if (u.empty()) { return {}; }

	const int n = MultiByteToWideChar(CP_UTF8, 0, u.c_str(), static_cast<int>(u.size()), nullptr, 0);
	std::wstring s(static_cast<size_t>(n), L'\0');
	MultiByteToWideChar(CP_UTF8, 0, u.c_str(), static_cast<int>(u.size()), s.data(), n);

	return s;
}


// 设置字色
inline void put_attr(ui16 attr) { SetConsoleTextAttribute(con::H_out, attr); }


// 在当前光标写一段文字, 不换行
inline void write(const std::wstring& s)
{
	if (s.empty()) { return; }

	DWORD n = 0;
	if (WriteConsoleW(con::H_out, s.data(), static_cast<DWORD>(s.size()), &n, nullptr)) { return; }
	// 非控制台 (重定向到文件/管道) 时退化为 UTF-8 输出

	const int len = WideCharToMultiByte(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0, nullptr, nullptr);
	if (len <= 0) { return; }

	std::string u(static_cast<size_t>(len), '\0');
	WideCharToMultiByte(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), u.data(), len, nullptr, nullptr);

	std::fwrite(u.data(), 1, u.size(), stdout);
}


// 换行 + 默认字色
inline void endl()
{
	write(L"\r\n");
	put_attr(C_CODE);
}


// 宽字符输出
inline void out(i32 x, ui16 attr, const std::wstring& s)
{
	if (x > 0) { put_attr(C_CODE); write(std::wstring(static_cast<size_t>(x), L' ')); }
	put_attr(attr); write(s);
	endl();
}
inline void out(const std::wstring& s) { out(0, C_CODE, s); }


// 左列代码 (白) + 右列结果 (绿), 统一 34 列
inline void out_pair(const std::wstring& code, const std::wstring& val, i32 w = 34)
{
	put_attr(C_CODE); write(L"  " + pad(code, w) + L"  ");
	put_attr(C_VAL);  write(val);
	endl();
}


// 两列并排, 每列表达式 18 列
inline void out_cols(const std::wstring& l1, const std::wstring& v1,
	const std::wstring& l2, const std::wstring& v2)
{
	out(2, C_CODE, pad(l1, 18) + pad(v1, 18) + pad(l2, 18) + v2);
}


// 标题框字符行
inline std::wstring frame(const std::wstring& s)
{
	return L"║" + center(s, 58) + L"║";
}


// 框宽 60 列, 标题居中 (C_TITLE)
inline void title(const char* s)
{
	out(L"");
	out(0, C_TITLE, L"╔" + std::wstring(58, L'═') + L"╗");
	out(0, C_TITLE, frame(to_wide(s)));
	out(0, C_TITLE, L"╚" + std::wstring(58, L'═') + L"╝");
}


// 小节
inline void sub(const char* s)
{
	out(L"");
	const std::wstring head = L"  ── " + to_wide(s) + L" ";
	const i32 rest = 58 - con::disp_width(head);
	const std::wstring tail = rest > 2 ? std::wstring(static_cast<size_t>(rest), L'─') : L"";
	out(2, C_SUB, head + tail);
}


// 注释
inline void note(const char* s) { out(2, C_NOTE, L"  " + to_wide(s)); }


// 打印 my_vector ( 要求 T 能 << 输出 )
template<class T>
inline void show(const char* sig, const my_vector<T>& v, const char* note_s = "")
{
	std::ostringstream o;
	o << v;
	std::wstring s = L"  " + pad(to_wide(sig), 34) + L"  " + to_wide(o.str())
		+ L";   n = " + std::to_wstring(v.size()) + L"; cap = " + std::to_wstring(v.capacity());
	if (note_s && *note_s) { s += L"   " + to_wide(note_s); }
	out(0, C_VAL, s);
}


// 捕获异常, 打印一行 (演示"非正常使用")
template<class F>
inline void err_case(const std::wstring& code, F f, i32 w = 34)
{
	put_attr(C_CODE); write(L"  " + pad(code, w) + L"  ");
	put_attr(C_ERR);
	try { f(); write(L"(居然没抛异常!)"); }
	catch (const my_error& e) { write(L"异常: " + err_text(e)); }
	endl();
}



// 只计次数 (非插入操作)
template<class F>
inline void count_case(const std::wstring& code, F f, i32 w = 34)
{
	Tracer::reset();
	f();
	out_pair(code, count_text(), w);
}


// 插入演示: 结果 + 本次次数
template<class F>
inline void in_show(const char* sig, my_vector<Tracer>& v, F f, const char* note_s = "")
{
	Tracer::reset();
	f();
	show(sig, v, note_s);
	out_pair(L"  └ 次数", count_text());
}


// 输出 my_any, 返回文本
inline std::wstring any_text(const my_any& a)
{
	if (!a.has_value()) { return L"(空)"; }
	std::ostringstream o;
	o << a;
	return to_wide(o.str());
}


// 初始化
inline void init()
{
	con::init_cp(); // UTF-8, 保证中文不乱码
	con::set_console_font();
	con::clear_screen();
}

}	// namespace show

}	// namespace safe_array
