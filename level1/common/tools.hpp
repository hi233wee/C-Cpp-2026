#pragma once

#include "type.hpp"

#include <cctype>
#include <cstdio>
#include <random>
#include <stdexcept>
#include <string>
#include <type_traits>

#include <windows.h>


inline std::wstring to_wide(const std::string &u)
{
    std::wstring s; // 宽字符串, 支持中文
    i32 n = MultiByteToWideChar(CP_UTF8, 0, u.c_str(), u.size(), NULL, 0);
    s.resize(n);    // 先看长度, 防止下标越界
    if (n > 0) { MultiByteToWideChar(CP_UTF8, 0, u.c_str(), u.size(), &s[0], n); }

    return s;
}


template<class T>   // l-r 随机数 (含端点)
inline T Rand(T l, T r)
{
    static_assert(std::is_integral_v<T>, "Rand<T>: T must be an integral type");
    if (l > r) { throw std::out_of_range("Rand<T>(l, r): l > r"); }
    thread_local static std::random_device rd;
    thread_local static std::mt19937 rng(rd());
    std::uniform_int_distribution<T> dist(l, r);

    return dist(rng);
}

// 读数字
inline i64 readi64()
{
    constexpr i64 MAX = 9223372036854775807LL;
    i32 c = std::getchar();
    i64 x = 0;
    bool f = false;

    while (c != EOF &&c != '\n' && !std::isdigit(c))
    {
        if (c == '-') { f = true; }
        c = std::getchar();
    }

    if (c == EOF) { return 0; } // ai 说有神秘原因会输入这个
    while (std::isdigit(c))
    {
        const i64 digit = c - 48;
        if (x > (MAX - digit) / 10) // 手写溢出检测, i64 边界
        {
            while (std::isdigit(c)) { c = std::getchar(); } // 吃掉剩余数字
            return f ? -MAX - 1 : MAX;
        }
        x = x * 10 + digit;
        c = std::getchar();
    }

    while (c != EOF &&c != '\n') { c = std::getchar(); }   // 清本行剩余
    return f ? -x : x;
}
