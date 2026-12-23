#pragma once

#include "../common/type.hpp"

#include <string>
#include <vector>


namespace _warehouse_
{

struct things
{
    std::string name;
    std::string lower; // 小写
    i64 n;
}; // 物品
inline std::vector<things> stock, tmp; // 库存, 临时
constexpr i64 MAX_NUM = 7777777777777777777LL;

inline const std::string STOCK = R"(stock.warehouse)"; // 仓库文件


// 转小写
inline std::string tolower(std::string s)
{
    for (ui64 i = s.size(); i--;)
        if (65 <= s[i] && s[i] <= 90) { s[i] += 32; } // 用 ASCII 算
    return s;
}


// 比较名字
inline bool cmp(const things &a, const things &b)
{
    return a.lower != b.lower ? a.lower < b.lower : a.name < b.name;
}

}   // namespace _warehouse_
