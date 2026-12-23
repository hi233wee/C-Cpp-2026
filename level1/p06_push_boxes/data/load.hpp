#pragma once

#include "../../common/type.hpp"
#include "../push_boxes_common.hpp"
#include "../ui/ui_data.hpp"

#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include <windows.h>


namespace _push_boxes_
{

// 去掉路径, 只留文件名
inline std::string base_name(const std::string &s)
{
    ui64 p = s.find_last_of("\\/");
    std::string t = p == std::string::npos ? s : s.substr(p + 1);
    p = t.find_last_of(".");

    return p == std::string::npos ? t : t.substr(0, p);
}


// 从文件名里抠出关卡号
inline i32 level_num(const std::string &s)
{
    i32 n = 0;

    for (ui64 i = 0; i < s.size(); i++)
        if (s[i] >= 48 && s[i] <= 57) { n = n * 10 + s[i] - 48; } // '0' '9'
    return n;
}


// 读历史最佳
inline void load_scores()
{
    BESTS.clear();

    std::ifstream in(SCORE);

    if (!in.is_open())
    {
        _ui_::bad_load_s(false);
        return;
    }

    std::string line;
    bool bad = false;
    while (std::getline(in, line))
    {
        if (!line.empty() && line[line.size()-1] == 13) { line.erase(line.size()-1); }  // 去\r
        if (line.find_first_not_of(" \t") == std::string::npos) { continue; }           // 空行

        std::istringstream iss(line);
        std::string name;
        i32 step, ms;
        if (!(iss >> name >> step >> ms) || step < 0 || ms < 0) { bad = true; continue; }   // 跳过坏行

        std::string extra;
        if (iss >> extra) { bad = true; continue; } // 多一列

        BESTS[name].first  = step;
        BESTS[name].second = ms;
    }
    if (bad) { _ui_::bad_load_s(true); }
}


// 读皮肤
inline void load_skins()
{
    SKINS.clear();
    skin.clear();

    std::ifstream in(SKIN);

    if (!in.is_open())
    {
        _ui_::bad_skin(false);
        return;
    }

    std::vector<std::string> tmp;
    std::string tmps;
    i32 c = in.get(); // 一个合法的多字节 UTF-8, 中间没有 ASCII

    while (c != ';' && c != EOF)
    {
        tmp.clear();

        while (c != '\n' && c != EOF)
        {
            tmps.clear();

            do  // 完整读多字节, 同时防止跳过第一个 ' '
            {
                tmps += c;
                c = in.get();
            } while (c != ' ' && c != '\n' && c != EOF);
            tmp.push_back(tmps);

            while (c == ' ') { c = in.get(); } // 去中间空
        }

        if (!tmp.empty())
        {
            SKINS.push_back(tmp);
            skin.push_back(tmp.size() >= 2 ? 1 : 0); // 默认第二个
        }

        // 先去空格后去换行, 防止第一个空格被去
        while (c == ' ' ) { c = in.get(); }  // 去末尾空格
        while (c == '\n') { c = in.get(); }  // 去末尾换行
    }

    // 检查格式 // 空格默认第一个
    for (ui64 i = 0; i < SKINS.size(); ++i)
    {
        if (SKINS[i][0].size() != 1)    // 先判大小再取 [0], 防止越界
        {
            _ui_::bad_skin(true);
            skin.erase(skin.begin() + i);
            SKINS.erase(SKINS.begin() + i);
            --i;
            continue;
        }
        if (SKINS[i][0][0] == ' ') { skin[i] = 0; }
    }
}


// 读关卡文件
inline void find_levels()
{
    LEVELS.clear();

    WIN32_FIND_DATAA data;
    HANDLE HFFF = FindFirstFileA((DIR + NAME + EXTENSION).c_str(), &data); // 超级拼装


    if (HFFF != INVALID_HANDLE_VALUE)
    {
        do { LEVELS.push_back(base_name(data.cFileName)); } // 存
        while (FindNextFileA(HFFF, &data));

        // 搜完了 //
        FindClose(HFFF);
    }
    else if (GetLastError() != ERROR_FILE_NOT_FOUND) // 目录打不开
    {
        _ui_::bad_level(false);
    }

    for (ui64 i = 0; i < LEVELS.size(); i++)
        for (ui64 j = i + 1; j < LEVELS.size(); j++)
        {
            if (level_num(LEVELS[i]) > level_num(LEVELS[j])) { std::swap(LEVELS[i], LEVELS[j]); } // 排序
        }
}


// 读一个关卡数据 // 返回是否正常
inline bool load_level()
{
    MAP.clear();
    map_W = 0;

    std::ifstream in(DIR + CHOSEN + EXTENSION); // 选的关卡路径
    if (!in.is_open())
    {
        _ui_::bad_level(false);
        return false;
    }

    // 读地图 //
    std::string line;

    while (std::getline(in, line))
    {
        if (!line.empty() && line[line.size() - 1] == 13) { line.erase(line.size() - 1); } // 去\r
        if (line.find_first_not_of(" \t") == std::string::npos) { break; }  // 空行
        MAP.push_back(line);
        map_W = map_W < line.size() ? line.size() : map_W;
    }

    // 找箱子 / 玩家 / 目标 //
    px = py = -1;
    ON = TARGET = 0;
    i32 BOX = 0, PLAYER = 0;

    for (ui64 y = 0; y < MAP.size(); y++) for (ui64 x = 0; x < MAP[y].size(); x++)
    {
        switch (MAP[y][x])
        {
            case 36: BOX++;                              break; // '$'
            case 64: px = x; py = y; PLAYER++;           break; // '@'
            case 46:                           TARGET++; break; // '.'
            case 42: BOX++; ON++;              TARGET++; break; // '*' // 箱子在目标点上
            case 43: px = x; py = y; PLAYER++; TARGET++; break; // '+' // 玩家在目标点上
            case 35: case 55: case 32: break; // '#' '7' ' '
            default: _ui_::bad_level(true); return false; // 非法字符
        }
    }
    if (MAP.empty() || px < 0 || TARGET > BOX || !TARGET || ON == TARGET || PLAYER != 1)
    {
        _ui_::bad_level(true);
        return false;
    }

    return true;
}

}   // namespace _push_boxes_
