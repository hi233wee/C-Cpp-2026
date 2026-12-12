#pragma once // 头文件包含保护

#include "../common/type.hpp"

#include <iostream>


ui16 log2(ui64 n) {
    ui16 res = 0;
    while (n >>= 1) { ++res; }
    return res;
}
