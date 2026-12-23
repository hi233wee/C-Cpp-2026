#pragma once

#include "../common/type.hpp"
#include "all_primes_ui.hpp"

#include <cstdio>
#include <cstring>

#include <windows.h>


namespace _all_primes_
{

constexpr ui32 N = 1000;    // 要计算的上界 (目前只兼容到十进制 7 位) (可以覆盖 ui64)
constexpr ui32 M = N >> 1;

using TYPE = ui32;                  // 筛的类型
#define BITS 32                     // 筛的类型的占用 bit(位)
constexpr ui32 NW = M / BITS + 2;   // 筛数组大小
inline TYPE o[NW];                  // 位图筛子
// 每一位对应一个数
// 因为只筛奇数所以再除 2

inline ui8  T1[10];     //   0-9   //复制表
inline ui16 T2[100];    //  00-99  //复制表
inline ui32 T3[1000];   // 000-999 //复制表
// T4 有 40KB 内存到cpu远

inline i8 s[N * 7];             // 输出缓冲 (反正*7能装)
inline ui32 I, J, W, K, X, t;   // I,K 循环变量, X 当前数, t 缓冲长度

#define W1(x) { std::memcpy(s + t, &T1[x], 1); t += 1; }
#define W2(x) { std::memcpy(s + t, &T2[x], 2); t += 2; }
#define W3(x) { std::memcpy(s + t, &T3[x], 3); t += 3; }


inline void init_T()
{
    i8 tmp[10]; // 临时字符 (存一个数)
    for (i32 i = 0; i <   10; i++) { std::sprintf(tmp, "%01d", i); std::memcpy(T1 + i, tmp, 1); }
    for (i32 i = 0; i <  100; i++) { std::sprintf(tmp, "%02d", i); std::memcpy(T2 + i, tmp, 2); }
    for (i32 i = 0; i < 1000; i++) { std::sprintf(tmp, "%03d", i); std::memcpy(T3 + i, tmp, 3); }
    // sprintf 把""打印到 tmp (类似 printf) // %0nd: n 位, 不足左补 0
    // 为什么补0: 固定位数 (会用到 007)
    // memcpy 就是复制 最后那个是个数
}


inline void put(ui32 x)
{
         if (x > 999999)    // 7
    {
        W3(x / 10000);
        W3(x / 10 % 1000);
        W1(x % 10);
    }
    else if (x > 99999) // 6
    {
        W3(x / 1000);
        W3(x % 1000);
    }
    else if (x > 9999)  // 5
    {
        W3(x / 100);
        W2(x % 100);
    }
    else if (x > 999)   // 4
    {
        W3(x / 10);
        W1(x % 10);
    }
    else if (x > 99)    // 3
    {
        W3(x);
    }
    else if (x > 9) // 2
    {
        W2(x);
    }
    else    // 1
    {
        W1(x);
    }
}


// 埃氏筛 // 只筛奇数 x = I * 2 +1
inline void sieve()
{
    s[0] = '2';
    s[1] = '\n';
    t = 2;

    for (K = 0; K < NW; ++K)
    {
        // 位运算更快 ( >> << | & ^ ! ~ ) // 但是优先级低
        W = ~o[K];  // 取反为了方便后面

        while (W)
        {
            // __builtin_ctz(W) 返回低位连续 0 的个数
            I = (K << 5) + __builtin_ctz(W);    // 全局下标
            if (I >= M) { W = 0; break; }   // 后面全越界

            W &= ~(1u << __builtin_ctz(W)); // 标记刚处理完的这一个
            X = (I << 1) | 1;

            put(X);
            s[t++] = '\n';

            for (J = I + X; J < M; J += X) { o[J >> 5] |= 1u << (J & 31); }
            W &= ~o[K]; // 丢掉本组刚被划掉的位
        }
    }
}


// O(n log log n)
inline i32 run()
{
    _ui_::init_cp();
    _con_::hide_cursor();

    init_T();   // 打表总不能算我时间吧
    std::memset(o, 0, sizeof(o));   // 每一位填 0, 0 表示是质数
    o[0] |= 1u; // 去掉第一位

    _ui_::warmer();

    // 开始计时
    LARGE_INTEGER frequency, start, end;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&start);

    sieve();

    // 一次输出, 其实能省很多时间
    std::fwrite(s, 1, t, stdout);

    // 停止计时
    QueryPerformanceCounter(&end);

    const f64 dt = end.QuadPart - start.QuadPart;
    _ui_::report(dt / frequency.QuadPart * 1000);
    _con_::show_cursor();

    return 0;
}

#undef BITS
#undef W1
#undef W2
#undef W3

}   // namespace _all_primes_
