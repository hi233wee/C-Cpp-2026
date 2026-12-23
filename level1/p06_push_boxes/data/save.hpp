#pragma once

#include "../../common/type.hpp"
#include "../push_boxes_common.hpp"
#include "../ui/ui_data.hpp"

#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <system_error>
#include <utility>


namespace _push_boxes_
{

// 保存 // 返回是否新纪录
inline bool save_score()
{
    std::map<std::string, std::pair<i32, i32>>::iterator it = BESTS.find(CHOSEN);

    if (it != BESTS.end())
    {
        if (it->second.first < STEP) { return false; } // 步数更差
        if (it->second.first == STEP &&it->second.second <= MS) { return false; } // 秒数不小
    }

    BESTS[CHOSEN].first  = STEP;
    BESTS[CHOSEN].second = MS  ;
    std::ofstream out(SCORE + ".tmp"); // 临时文件, 防止写到一半停了

    for (it = BESTS.begin(); it != BESTS.end(); ++it)
    {
        out << it->first         << " "
            << it->second.first  << " "
            << it->second.second << "\n";
    }

    out.close(); // 防止阻碍合并

    if (!out.good())    // 写到一半出错 (磁盘满 / 无权限)
    {
        out.close();
        _ui_::bad_save_s();
        return true;
    }

    std::error_code ec;
    std::filesystem::rename(SCORE + ".tmp", SCORE, ec); // 合并

    if (ec) { _ui_::bad_save_s(); } // 有错误信息
    // 不删 tmp , 你还能看到一部分成绩

    return true;
}

}   // namespace _push_boxes_
