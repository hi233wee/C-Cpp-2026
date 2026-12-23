#pragma once

#include "../../common/console.hpp"
#include "ui.hpp"

#include <cstdio>
#include <string>


namespace _safe_array_
{

namespace _show_
{

inline void begin()
{
    _con_::hide_cursor();
    _con_::clear_screen();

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

    _con_::then();
    _con_::show_cursor();
}

}   // namespace _show_

}   // namespace _safe_array_
