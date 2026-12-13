#pragma once // 头文件包含保护

#include "../common/type.hpp"

#include "BigNum.hpp"

#include "log2.hpp"

#include <iostream>
#include <algorithm>
#include <cstdio>
#include <cstdlib>


template<ui64 Precision> BigNum<Precision> Newton(BigNum<Precision>& b)	// 计算 1/x
{
    static BigNum<Precision> x0 = b.approx_recip(); // 初值
    x0.replace(1); // 初值的位数
    static BigNum<Precision> x1 = x0 * ( 2 - b * x0 );
    x1.replace(2);
    ui16 TERMS = log2(Precision) + 7;

    // x_(n+1) = x_n * (2 - b*x_n)
    for (ui16 i=2; i <= TERMS; ++i)
    {
        x0 = x1;
        x1 = x0 * ( 2 - b * x0 );
        x1.replace(1LL << i);
    }
    return x1;
}
