#pragma once

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"

#include <random>


namespace _ai_
{

    struct Zobrist
    {
        ui64 v[2][SIZE * SIZE];

        Zobrist()
        {
            std::mt19937_64 rng(7777777); // 没有问题, 放心使用

            for (i16 y = 0; y < SIZE; ++y)
                for (i16 x = 0; x < SIZE; ++x)
                    for (ui8 c = 0; c < 2; ++c)
                        v[c][y * SIZE + x] = rng();
        }
    };
    inline const Zobrist g_z;   // 哈希表
    inline ui64 g_key = 0;      // 局面哈希值


    // 局面哈希 (初始化用)
    inline void hash_board()
    {
        g_key = 0;
        for (i16 y = 0; y < SIZE; ++y)
            for (i16 x = 0; x < SIZE; ++x)
            {
                ui8 c = bit_at(x, y);
                if (c != 2) { g_key ^= g_z.v[c][y * SIZE + x]; }
            }
    }
}