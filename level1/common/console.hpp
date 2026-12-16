#pragma once

#include "type.hpp"

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include <conio.h>
#include <windows.h>


namespace con
{

inline HANDLE H_out = GetStdHandle(STD_OUTPUT_HANDLE);	// 控制台输出句柄
inline CONSOLE_SCREEN_BUFFER_INFO Buf_info;				// 缓冲区信息
inline CONSOLE_CURSOR_INFO Cur_save;					// 隐藏前的光标
inline i32 C_row, C_col;	// 控制台大小

inline void init_cp()
{
	SetConsoleOutputCP(65001);	// UTF-8, 保证中文不乱码
	SetConsoleCP(65001);
}


inline void clear_screen()
{
	GetConsoleScreenBufferInfo(H_out, &Buf_info);
	SHORT y = Buf_info.dwSize.Y;
	for (SHORT i = 0; i < y; ++i) { erase_line(i); }
}


// 控制台 //

// 获取控制台宽高
inline void get_size(i32& col, i32& row)
{
	GetConsoleScreenBufferInfo(H_out, &Buf_info);
	col = Buf_info.srWindow.Right  - Buf_info.srWindow.Left + 1;
	row = Buf_info.srWindow.Bottom - Buf_info.srWindow.Top  + 1;
}


// 设窗口和缓冲区大小
inline void set_size(i32 W, i32 H, i32 minW = 1, i32 minH = 1)
{
	// 规范W,H //
	if (W < minW) { W = minW; }
	if (H < minH) { H = minH; }
	COORD C_W_max = GetLargestConsoleWindowSize(H_out);
	if (W > C_W_max.X) { W = C_W_max.X; }
	if (H > C_W_max.Y) { H = C_W_max.Y; }

	// 设窗口大小 //
	SMALL_RECT W_size = { 0, 0, SHORT(W - 1), SHORT(H - 1) };
	SetConsoleWindowInfo(H_out, true, &W_size);

	// 设缓冲区大小 //
	GetConsoleScreenBufferInfo(H_out, &Buf_info);
	COORD Buf_size = { SHORT(Buf_info.dwSize.X < W ? W : Buf_info.dwSize.X),
					   SHORT(Buf_info.dwSize.Y < H ? H : Buf_info.dwSize.Y) };
	SetConsoleScreenBufferSize(H_out, Buf_size);	// 放大缓冲区
	SetConsoleScreenBufferSize(H_out, { SHORT(W), SHORT(H) });	// 缩缓冲区到没有滚动条
}


// 不让动窗口大小
inline void lock_window()
{
	HWND     C_W  = GetConsoleWindow();
	LONG_PTR W_LP = GetWindowLongPtrA(C_W, GWL_STYLE);
	SetWindowLongPtrA(C_W, GWL_STYLE, W_LP & ~WS_THICKFRAME);
}


// 移动光标
inline void gotoxy(i32 x, i32 y)
{
	COORD Cur_pos = { (SHORT)x, (SHORT)y };
	SetConsoleCursorPosition(H_out, Cur_pos);
}


// 获取控制台宽度
inline i32 console_width()
{
	CONSOLE_SCREEN_BUFFER_INFO a;
	GetConsoleScreenBufferInfo(H_out, &a);

	return a.srWindow.Right - a.srWindow.Left + 1;
}


// 擦除指定行
inline void erase_line(i32 y)
{
	COORD pos = { 0, (SHORT)y };
	DWORD x;
	FillConsoleOutputCharacter(H_out, ' ', console_width(), pos, &x);	// ' '
}


// 隐藏光标
inline void hide_cursor()
{
	GetConsoleCursorInfo(H_out, &Cur_save);	// 记录
	CONSOLE_CURSOR_INFO Cur_info = Cur_save;
	Cur_info.bVisible = false;
	Cur_info.dwSize   = 1;
	SetConsoleCursorInfo(H_out, &Cur_info);
}


// 解除窗口锁定
inline void unlock_window()
{
	// 放大缓冲区 //
	SetConsoleScreenBufferSize(H_out, GetLargestConsoleWindowSize(H_out));

	HWND     C_W  = GetConsoleWindow();
	LONG_PTR W_LP = GetWindowLongPtrA(C_W, GWL_STYLE);
	SetWindowLongPtrA(C_W, GWL_STYLE, W_LP | WS_THICKFRAME);
}


// 显示光标
inline void show_cursor()
{
	SetConsoleCursorInfo(H_out, &Cur_save);	// 恢复
}


// 获取光标行
inline i32 cursor_row()
{
	GetConsoleScreenBufferInfo(H_out, &Buf_info);

	return Buf_info.dwCursorPosition.Y;
}


// 小插件 //

// 按任意键继续
inline void then()
{
	std::printf("按任意键继续...");
	_getch();
	erase_line(cursor_row());
	gotoxy(0, cursor_row());
}


// 判断字符是否占两格
inline bool is_wide(wchar_t c)
{
	WORD t = 0;
	GetStringTypeW(CT_CTYPE3, &c, 1, &t);

	return (t & (C3_FULLWIDTH | C3_IDEOGRAPH)) != 0;
}


// 测宽字符串长度
inline i32 disp_width(const std::wstring& s)
{
	i32 w = 0;

	for (wchar_t c : s)
	{
		// 通过获取字符属性累计 //
		WORD t = 0;
		GetStringTypeW(CT_CTYPE3, &c, 1, &t);
		w += (t & (C3_FULLWIDTH | C3_IDEOGRAPH)) ? 2 : 1;
	}

	return w;
}


// 按位置输出一行带颜色字符串
inline void put_line(i32 x, i32 y, ui16 attr, const std::wstring& s)
{
	i32 w = disp_width(s);
	if (w <= 0) { return; }
	std::vector<CHAR_INFO> Buf(w);
	i32 cx = 0;	// 屏幕列位置

	for (size_t i = 0; i < s.size(); i++)
	{
		// 宽字符占两格, 两格都要标 LVB
		if (is_wide(s[i]) && cx + 1 < w)
		{
			Buf[cx].Char.UnicodeChar = s[i];
			Buf[cx].Attributes = attr | COMMON_LVB_LEADING_BYTE;
			Buf[cx + 1].Char.UnicodeChar = L' ';
			Buf[cx + 1].Attributes = attr | COMMON_LVB_TRAILING_BYTE;
			cx += 2;
		}
		else
		{
			Buf[cx].Char.UnicodeChar = s[i];
			Buf[cx].Attributes = attr;
			cx += 1;
		}
	}

	COORD      size    = { (SHORT)w, 1 };
	COORD      Buf_Org = { 0, 0 };
	SMALL_RECT region  = { (SHORT)x, (SHORT)y, (SHORT)(x + w - 1), (SHORT)y };
	WriteConsoleOutputW(H_out, Buf.data(), size, Buf_Org, &region);
}

// 改字体
inline void set_console_font()
{
	CONSOLE_FONT_INFOEX C_font = {};
	C_font.cbSize       = sizeof(C_font);
	C_font.dwFontSize.Y = 16;
	wcscpy_s(C_font.FaceName, L"Lucida Console");
	SetCurrentConsoleFontEx(H_out, false, &C_font);
}


// 设置颜色, BG背景, FG前景
inline void set_color(i32 BG, i32 FG)
{
	BG &= (1 << 4) - 1;
	FG &= (1 << 4) - 1;
	SetConsoleTextAttribute(H_out, (BG << 4) | FG);
}

}	// namespace con
