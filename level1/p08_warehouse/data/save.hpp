#pragma once

#include "../warehouse_common.hpp"

#include <filesystem>
#include <fstream>
#include <system_error>

#include <windows.h>


namespace _warehouse_
{

// 保存
inline bool save()
{
    std::ofstream S(STOCK + ".tmp");
    if (!S.is_open()) { return false; }
    for (const things &i : stock)
        S << i.name << ' ' << i.n << '\n';

    S.close(); // 防止阻碍合并

    if (!S.good()) { return false; }

    std::error_code ec;
    std::filesystem::rename(STOCK + ".tmp", STOCK, ec); // 合并
    if (ec) { return false; } // 有错误信息

    return true;
}


// 重置
inline bool reset()
{
    return CopyFileA((STOCK + ".copy").c_str(), STOCK.c_str(), false) != 0;
}

}   // namespace _warehouse_
