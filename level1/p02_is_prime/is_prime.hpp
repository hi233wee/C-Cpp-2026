#pragma once

#include "../common/type.hpp"
#include "../common/console.hpp"
#include "../common/tools.hpp"
#include "is_prime_ui.hpp"

#include <cstdio>


// 米勒拉宾素性测试 (n < 2^64)
namespace _is_prime_
{

inline constexpr ui64 base[] = { 2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37 };


// a * b % mod
inline ui64 multiply_mod(ui64 a, ui64 b, ui64 mod)
{
    return (ui128)a * b % mod;
}


// a^b % mod (快速幂)
inline ui64 power_mod(ui64 a, ui64 b, ui64 mod)
{
    ui64 x = 1;
    // 类似二进制
    while (b)
    {
        if (b & 1) { x = multiply_mod(x, a, mod); }
        a = multiply_mod(a, a, mod);
        b >>= 1;
    }

    return x;
}


// 判断素数
inline bool is_prime(ui64 n)
{
    // 费马小定理:
    // 若 p 为素数, a 与 p 互质, 则 a ^ (p - 1) % p ≡ 1.
    // 米勒-拉宾在它基础上加了二次探方: 若 x² ≡ 1 (mod p), 则 x ≡ ±1 (mod p)
    // 当底数合适时, 可逆用判断一定范围内的素数
    if (n < 2) { return false; }
    if (n == 2) { return true; }
    if (n % 2 == 0) { return false; }

    // 先把 n - 1 分离成 d * 2^s //
    ui64 d = n - 1;
    i32 s = 0;

    while (d % 2 == 0)
    {
        d >>= 1;
        s++;
    }

    // 判断 //
    for (i32 i = 0; i < 12; i++)
    {
        if (base[i] >= n) { break; }    // 底数大

        // a^d //
        ui64 x = power_mod(base[i], d, n);
        if (x == 1 || x == n - 1) { continue; }

        // a ^ (d * 2^k) //
        bool o = false;

        for (i32 j = 1; j < s; j++)
        {
            x = multiply_mod(x, x, n);
            if (x == n - 1) { o = true; break; }
        }

        if (!o) { return false; }
    }

    return true;
}


inline i32 run()
{
    _ui_::init();

    do
    {
        i64 n;
        _ui_::input(n);

        // 判断 //
        const i32 y = _con_::cursor_row();
        char buf[64];
        if (n < 2) { std::snprintf(buf, sizeof(buf), "  %lld 不是质数", n); }
        else if (is_prime(cast_<ui64>(n))) { std::snprintf(buf, sizeof(buf), "  %lld 是质数  ", n); }
        else { std::snprintf(buf, sizeof(buf), "  %lld 不是质数", n); }
        _con_::put_line(0, y, 7, to_wide(buf));
        _con_::gotoxy(0, y + 1);
    }
    while (!_ui_::is_esc());

    return 0;
}

}   // namespace _is_prime_
