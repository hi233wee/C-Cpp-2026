#pragma once

#include "../common/type.hpp"

#include <map>
#include <string>
#include <utility>
#include <vector>


// 关卡 //
inline const std::string DIR = R"(levels\)";                // 关卡文件夹
inline const std::string NAME = R"(level_*)";               // 关卡命名方式
inline const std::string EXTENSION = R"(.push_boxes)";      // 关卡后缀
inline std::vector<std::string> LEVELS;                     // 关卡目录 (名字)


inline const std::string SCORE = R"(score.push_boxes)";     // 成绩文件夹
inline const std::string SKIN = R"(skins.push_boxes)";      // 皮肤文件
inline std::map<std::string, std::pair<i32, i32>> BESTS;    // 每关历史最佳步数和时间 (名字)
inline std::vector<std::vector<std::string>> SKINS;         // 皮肤表
inline std::string DISP[256];                               // 字符映射


inline std::vector<ui64> skin;          // 当前选的皮肤
inline std::string CHOSEN;              // 选的关卡 (名字)
inline std::vector<std::string> MAP;    // 地图
inline i32 TARGET, ON;                  // 目标 / 被填满的目标
inline i32 px, py;                      // 玩家初始位置
inline ui64 map_W;                      // 地图宽
inline i32 OX, OY;                      // 偏移量
inline i32 STEP, MS;                    // 步数 / 秒数
