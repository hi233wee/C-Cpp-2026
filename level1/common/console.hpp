#pragma once

#include "type.hpp"

#include <cstddef>
#include <cstdio>
#include <cwchar>
#include <string>
#include <vector>

#include <conio.h>
#include <windows.h>


namespace _con_
{

inline HANDLE H_out = GetStdHandle(STD_OUTPUT_HANDLE);  // 控制台输出句柄
inline CONSOLE_SCREEN_BUFFER_INFO Buf_info;             // 缓冲区信息
inline CONSOLE_CURSOR_INFO Cur_save = { 25, true };     // 隐藏前的光标
inline bool Cur_hidden = false;                         // 光标是否已隐藏
inline i32 C_row, C_col;    // 控制台大小

inline constexpr i32 DEFAULT_BG = 0;    // 默认背景色
inline constexpr i32 DEFAULT_FG = 7;    // 默认前景色
inline constexpr ui16 DEFAULT_ATTR = cast_<ui16>((DEFAULT_BG << 4) | DEFAULT_FG);


// 设置中文 UTF-8
inline void init_cp()
{
    SetConsoleOutputCP(65001);  // UTF-8, 保证中文不乱码
    SetConsoleCP(65001);
}

// 控制台 //

// 改字体
inline void set_console_font()
{
    CONSOLE_FONT_INFOEX C_font = {};
    C_font.cbSize       = sizeof(C_font);
    C_font.dwFontSize.Y = 16;
    wcscpy_s(C_font.FaceName, L"Lucida Console");
    SetCurrentConsoleFontEx(H_out, false, &C_font);
}


// 设置颜色, BG 背景, FG 前景
inline void set_color(i32 BG, i32 FG)
{
    BG &= (1 << 4) - 1;
    FG &= (1 << 4) - 1;
    SetConsoleTextAttribute(H_out, (BG << 4) | FG);
}


// 移动光标
inline void gotoxy(i32 x, i32 y)
{
    COORD Cur_pos = { cast_<SHORT>(x), cast_<SHORT>(y) };
    SetConsoleCursorPosition(H_out, Cur_pos);
}



// 隐藏光标
inline void hide_cursor()
{
    if (!Cur_hidden)
    {
        GetConsoleCursorInfo(H_out, &Cur_save); // 记录
        Cur_hidden = true;
    }
    CONSOLE_CURSOR_INFO Cur_info = Cur_save;
    Cur_info.bVisible = false;
    Cur_info.dwSize   = 1;
    SetConsoleCursorInfo(H_out, &Cur_info);
}


// 显示光标
inline void show_cursor()
{
    SetConsoleCursorInfo(H_out, &Cur_save); // 恢复
    Cur_hidden = false;
}


// 获取光标行
inline i32 cursor_row()
{
    GetConsoleScreenBufferInfo(H_out, &Buf_info);

    return Buf_info.dwCursorPosition.Y;
}


// 获取控制台宽高
inline void get_size(i32 &col, i32 &row)
{
    GetConsoleScreenBufferInfo(H_out, &Buf_info);
    col = Buf_info.srWindow.Right  - Buf_info.srWindow.Left + 1;
    row = Buf_info.srWindow.Bottom - Buf_info.srWindow.Top  + 1;
}


// 设窗口和缓冲区大小 // 返回是否截断
inline bool set_size(i32 W, i32 H, i32 minW = 1, i32 minH = 1)
{
    bool bad = false;
    // 规范W,H //
    if (W < minW) { W = minW; }
    if (H < minH) { H = minH; }
    COORD C_W_max = GetLargestConsoleWindowSize(H_out);
    if (W > C_W_max.X) { W = C_W_max.X; bad = true; }
    if (H > C_W_max.Y) { H = C_W_max.Y; bad = true; }

    // 设缓冲区大小 //
    GetConsoleScreenBufferInfo(H_out, &Buf_info);
    COORD Buf_size = {
        cast_<SHORT>(Buf_info.dwSize.X < W ? W : Buf_info.dwSize.X),
        cast_<SHORT>(Buf_info.dwSize.Y < H ? H : Buf_info.dwSize.Y)
    };
    SetConsoleScreenBufferSize(H_out, Buf_size);                // 放大缓冲区

    // 设窗口大小 //
    SMALL_RECT W_size = { 0, 0, SHORT(W - 1), SHORT(H - 1) };
    SetConsoleWindowInfo(H_out, true, &W_size);

    SetConsoleScreenBufferSize(H_out, { SHORT(W), SHORT(H) });  // 缩缓冲区到没有滚动条

    return bad;
}


// 不让动窗口大小
inline void lock_window()
{
    HWND     C_W  = GetConsoleWindow();
    LONG_PTR W_LP = GetWindowLongPtrA(C_W, GWL_STYLE);
    SetWindowLongPtrA(C_W, GWL_STYLE, W_LP & ~WS_THICKFRAME);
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
    FillConsoleOutputCharacter(H_out, ' ', console_width(), pos, &x);   // ' '
}


// 清整个缓冲 // BG 背景色
inline void clear_screen(i32 BG)
{
    GetConsoleScreenBufferInfo(H_out, &Buf_info);
    const DWORD cells = cast_<DWORD>(Buf_info.dwSize.X) * Buf_info.dwSize.Y;
    const COORD org = { 0, 0 };
    DWORD n;
    FillConsoleOutputCharacterW(H_out, L' ', cells, org, &n);
    FillConsoleOutputAttribute(H_out, cast_<ui16>((BG << 4) | DEFAULT_FG), cells, org, &n);
    gotoxy(0, 0);
}
inline void clear_screen() { clear_screen(DEFAULT_BG); }

// 小插件 //

// 按 Unicode 码点遍历 UTF-16 (处理代理对)
inline size_t next_cp(const std::wstring &s, size_t i, char32_t &cp)
{
    if (i >= s.size()) { cp = 0; return s.size(); }

    const char32_t a = cast_<char32_t>(s[i]);
    if (a >= 0xD800 &&a <= 0xDBFF &&i + 1 < s.size())
    {
        const char32_t b = cast_<char32_t>(s[i + 1]);
        if (b >= 0xDC00 &&b <= 0xDFFF)
        {
            cp = 0x10000 + ((a - 0xD800) << 10) + (b - 0xDC00);
            return i + 2;
        }
    }
    cp = a;
    return i + 1;
}


// 取一个码点的 Windows CT_CTYPE3 属性 (代理对按两个 wchar_t 传)
inline WORD cp_type(char32_t cp)
{
    wchar_t w[2] = { 0, 0 };
    if (cp <= 0xFFFF) { w[0] = cast_<wchar_t>(cp); }
    else
    {
        const char32_t v = cp - 0x10000;
        w[0] = cast_<wchar_t>(0xD800 + (v >> 10));
        w[1] = cast_<wchar_t>(0xDC00 + (v & 0x3FF));
    }

    WORD t = 0;
    GetStringTypeW(CT_CTYPE3, w, cp <= 0xFFFF ? 1 : 2, &t);
    return t;
}


// 组合标记算 0 宽
inline bool is_nonspacing(char32_t cp)
{
    return (cp_type(cp) & C3_NONSPACING) != 0;
}


// 全角 / 表意文字算 2 格, 其余 1 格
inline bool is_wide(char32_t cp)
{
    return cp >= 0x10000 || (cp_type(cp) & (C3_FULLWIDTH | C3_IDEOGRAPH)) != 0; // 辅助平面 (emoji/CJK) 算 2
}
inline bool is_wide(wchar_t c) { return is_wide(cast_<char32_t>(c)); }

inline i32 cp_width(char32_t cp)
{
    if (is_nonspacing(cp)) { return 0; }
    return is_wide(cp) ? 2 : 1;
}


// 测宽字符串长度 (码点计宽)
inline i32 disp_width(const std::wstring &s)
{
    i32 w = 0;
    char32_t cp = 0;
    size_t i = 0;

    while (i < s.size())    // 先取码点再计宽
    {
        i = next_cp(s, i, cp);
        w += cp_width(cp);
    }
    return w;
}


// 宽字符串 -> UTF-8 写到 stdout (非控制台退化)
inline void write_utf8(const std::wstring &s)
{
    if (s.empty()) { return; }
    ci32 len = WideCharToMultiByte(CP_UTF8, 0, s.data(), cast_<int>(s.size()), nullptr, 0, nullptr, nullptr);
    if (len <= 0) { return; }
    std::string u(cast_<size_t>(len), '\0');
    WideCharToMultiByte(CP_UTF8, 0, s.data(), cast_<int>(s.size()), u.data(), len, nullptr, nullptr);
    std::fwrite(u.data(), 1, u.size(), stdout);
}


// 按显示宽度把宽字符串填进 CHAR_INFO (组合标记不额外占格)
inline void fill_line(std::vector<CHAR_INFO> &Buf, ui16 attr, const std::wstring &s)
{
    const i32 w = cast_<i32>(Buf.size());
    i32 cx = 0; // 屏幕列位置
    char32_t cp = 0;

    size_t i = 0;

    while (i < s.size())
    {
        i = next_cp(s, i, cp);  // 先取码点再写
        if (cp_width(cp) == 0) { continue; }
        if (cp > 0xFFFF &&cx + 1 < w)  // 辅助平面: 两个 UTF-16 单元写两格
        {
            const char32_t v = cp - 0x10000;
            Buf[cx].Char.UnicodeChar = cast_<wchar_t>(0xD800 + (v >> 10));
            Buf[cx].Attributes = attr | COMMON_LVB_LEADING_BYTE;
            Buf[cx + 1].Char.UnicodeChar = cast_<wchar_t>(0xDC00 + (v & 0x3FF));
            Buf[cx + 1].Attributes = attr | COMMON_LVB_TRAILING_BYTE;
            cx += 2;
        }
        else if (cp_width(cp) == 2 && cx + 1 < w)   // BMP 全角: 字 + 空格
        {
            Buf[cx].Char.UnicodeChar = cast_<wchar_t>(cp);
            Buf[cx].Attributes = attr | COMMON_LVB_LEADING_BYTE;
            Buf[cx + 1].Char.UnicodeChar = L' ';
            Buf[cx + 1].Attributes = attr | COMMON_LVB_TRAILING_BYTE;
            cx += 2;
        }
        else if (cx < w)    // BMP 普通字符: 一格
        {
            Buf[cx].Char.UnicodeChar = cast_<wchar_t>(cp);
            Buf[cx].Attributes = attr;
            cx += 1;
        }
    }
}


// 按位置输出一行带颜色字符串 (组合标记不额外占格)
inline void put_line(i32 x, i32 y, ui16 attr, const std::wstring &s)
{
    const i32 w = disp_width(s);
    if (w <= 0) { return; }
    std::vector<CHAR_INFO> Buf(cast_<size_t>(w));
    fill_line(Buf, attr, s);

    COORD      size    = { (SHORT)w, 1 };
    COORD      Buf_Org = { 0, 0 };
    SMALL_RECT region  = { (SHORT)x, (SHORT)y, (SHORT)(x + w - 1), (SHORT)y };
    if (!WriteConsoleOutputW(H_out, Buf.data(), size, Buf_Org, &region))
    {
        write_utf8(s);  // 非控制台 (重定向) 时退化为 UTF-8 输出
    }
}


// 在当前光标位置输出一行 (默认色)
inline void put_line(const std::wstring &s)
{
    const i32 row = cursor_row();   // 顺便刷新 Buf_info
    put_line(Buf_info.dwCursorPosition.X, row, DEFAULT_ATTR, s);
}


// 按任意键继续
inline void then(i32 x, i32 y, ui16 attr)
{
    put_line(x, y, attr, L"按任意键继续...");
    _getch();
    erase_line(y);
    gotoxy(0, y);
}
inline void then()
{
    const i32 row = cursor_row();   // 顺便刷新 Buf_info
    then(Buf_info.dwCursorPosition.X, row, DEFAULT_ATTR);
}

}   // namespace _con_
