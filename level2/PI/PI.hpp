#pragma once // 头文件包含保护

#include "../common/type.hpp"

// 放大精度查 BASES //
#include "BigNum.hpp" // 里面啥都有

#include "isqrt.hpp"
#include "log2.hpp"
#include "Newton.hpp"
#include "NTT.hpp"


template<ui64 Precision> BigNum<Precision> Chudnovsky()
{
    static BigNum<Precision> sqrt_10005 = 10005;
    sqrt_10005 = isqrt<Precision>(sqrt_10005);
    static ui16 TERMS = Precision / 14.0L;    // Chudnovsky 项数

    static BigNum<Precision> pi = sqrt_10005 * 426880LL / binary_splitting<Precision>(1, TERMS);

    return pi;
}

template<ui64 Precision> BigNum<Precision> get_PI()
{
    init_pick<Precision>(); // 必须先用一次

    return Chudnovsky<Precision>();
}
