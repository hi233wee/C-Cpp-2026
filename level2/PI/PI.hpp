#pragma once // 头文件包含保护

#include "../common/type.hpp"

// 让头文件知道BASES //
#include "BigNum.hpp" // 里面啥都有

#include "NTT.hpp"
#include "isqrt.hpp"
#include "Newton.hpp"

#include <iostream>
#include <algorithm>
#include <cstdio>
#include <cstdlib>


template<ui64 Precision> BigNum<Precision> Chudnovsky() {
    static BigNum<Precision> sqrt_10005 = 10005;
    sqrt_10005 = isqrt<Precision>(sqrt_10005);
    static ui16 TERMS = Precision / 14.0L;    // Chudnovsky 项数

    static BigNum<Precision> pi = sqrt_10005 * 426880LL / binary_splitting<Precision>(1, TERMS);

    return pi;
}

template<ui64 Precision> BigNum<Precision> get_PI() {
    init_pick<Precision>(); // 必须先用一次

    return Chudnovsky<Precision>();
}
