#pragma once
#include "core/DEF.hpp"

#include <cstring>


namespace ai
{

constexpr ui64 TT_SIZE = 1 << 18;       // 表大小

enum TTFlag : ui8 { TT_NONE = 0, TT_EXACT, TT_LOWER, TT_UPPER };

struct TTEntry                          // 置换表点
{
    ui64 key  = 0;
    i64 score = 0;
    i16 depth = 0;
    i16 mx    = 0;
    i16 my    = 0;
    ui8 flag  = TT_NONE;
};

inline TTEntry g_tt[TT_SIZE];           // 置换表

inline void tt_clear() { std::memset(g_tt, 0, sizeof(g_tt)); }

inline TTEntry* tt_slot(ui64 key) { return &g_tt[key & (TT_SIZE - 1)]; }

inline TTEntry* tt_probe(ui64 key)
{
    TTEntry* e = tt_slot(key);
    return (e->flag && e->key == key) ? e : nullptr;
}

inline void tt_store(const TTEntry& in)
{
    TTEntry* e = tt_slot(in.key);
    if (e->key == in.key && e->depth > in.depth) { return; }   // 不覆盖更深的
    *e = in;
}

}
