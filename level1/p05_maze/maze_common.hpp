#pragma once

#include "../common/type.hpp"

#include <random>
#include <string>
#include <vector>


inline std::random_device RD;
inline std::mt19937 RNG(RD());

inline i32 maze_W = 27, maze_H = 27;    // 地图宽高

inline std::vector<std::string> maze;   // 地图


inline f64 MS; // 计时
