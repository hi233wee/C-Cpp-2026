#pragma once

#include "core/TYPE.hpp"

#include <cstring>


namespace _ai_
{

constexpr ui64 TTE_SIZE = 1 << 21;              // 表大小
constexpr ui8  TTB_WAYS = 1 << 2;               // 单 bucket 含表个数 (必须 2^k)
constexpr ui64 TTB_SIZE = TTE_SIZE / TTB_WAYS;  // bucket 大小

enum TTFlag : ui8 { TT_NONE = 0, TT_EXACT, TT_LOWER, TT_UPPER };

struct TTEntry                                  // 置换表点
{
    ui64 key  = 0;
    i64 score = 0;
    i16 mx    = 0;
    i16 my    = 0;
    ui8 depth = 0;
    ui8 flag  = TT_NONE;
};

struct TTBucket { TTEntry e[TTB_WAYS]; };       // bucket

inline TTBucket g_tt[TTB_SIZE];                 // 置换表 bucket

inline void tt_clear() { std::memset(g_tt, 0, sizeof(g_tt)); }

inline TTBucket* tt_bucket(ui64 key) { return &g_tt[(key >> 1) & (TTB_SIZE - 1)]; }

inline TTEntry* tt_probe(ui64 key)
{
    TTBucket* b = tt_bucket(key);
    for (i16 i = 0; i < TTB_WAYS; ++i)
    {
        TTEntry* e = &b->e[i];
        if (e->flag && e->key == key) { return e; }
    }
    return nullptr;
}

inline void tt_store(const TTEntry& in)
{
    TTBucket* b = tt_bucket(in.key);
    TTEntry* m = b->e;

    for (i16 i = 0; i < TTB_WAYS; ++i)
    {
        TTEntry* e = b->e + i;
        if (!e->flag) { *e = in; return; }          // 空
        if (e->key == in.key)
        {
            if (e->depth > in.depth) { return; }    // 不覆盖更深的
            *e = in;
            return;
        }

        if (m->depth > e->depth) { m = e; }         // 如果都占用, 替换最浅的那个
    }
    *m = in;
}

}
