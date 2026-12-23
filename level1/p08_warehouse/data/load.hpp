#pragma once

#include "../warehouse_common.hpp"
#include "../ui/ui_data.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>


namespace _warehouse_
{

// 读取库存
inline bool load()
{
    std::ifstream S(STOCK);
    if (!S.is_open()) { return false; }
    stock.clear(); // 不清等死

    std::string line;
    bool bad = false;

    while (std::getline(S, line))   // 逐行解析, 坏行跳过继续
    {
        std::istringstream L(line);
        things A;

        if (!(L >> A.name >> A.n) || (L >> std::ws).peek() != std::char_traits<char>::eof())
        {
            bad = true;
            continue;
        }
        A.lower = tolower(A.name);
        stock.push_back(A);
    }

    if (bad) { _ui_::bad_data(); }
    std::sort(stock.begin(), stock.end(), cmp);

    return true;
}


}   // namespace _warehouse_
