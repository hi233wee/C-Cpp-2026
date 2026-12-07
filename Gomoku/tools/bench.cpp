// 固定深度压测：6 个局面（22～42 子）各搜一次，统计耗时与 gen_moves 调用次数。
// 编译（与发布同档优化）：
//   cl /nologo /utf-8 /EHsc /O2 /Oi /GL /std:c++20 /MD /DNDEBUG /I.. tools\bench.cpp
#include <chrono>
#include <cstdio>
#include <cstdlib>

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "engine/board_score.hpp"
#include "engine/gen_moves.hpp"
#include "engine/hash.hpp"
#include "engine/time.hpp"
#include "engine/tt.hpp"
#include "engine/try_move.hpp"
#include "engine/search.hpp"

namespace
{

// 复刻 api.cpp 的定深搜索
int search_depth(int me, int depth_limit, i16& bx, i16& by)
{
    eval_board();
    hash_board();

    Node& nd = node[0];
    i16 n = gen_moves(static_cast<ui8>(me), AI_LIMIT, nd.list);
    if (n <= 0) { return 0; }

    timer_start(60000);       // 只要不超时即可

    int done = 0;

    for (ui8 d = 2; d <= depth_limit; d += 2)
    {
        i16 tmpi = 0;
        i64 tmpv = -INF - d;

        for (i16 i = 0; i < n && intime(); ++i)
        {
            if (AI_check_win(nd.list[i].x, nd.list[i].y, static_cast<ui8>(me)))
            {
                bx = nd.list[i].x;
                by = nd.list[i].y;
                return d;
            }

            Node& ch = node[1];
            ch.me = static_cast<ui8>(me) ^ 1;
            ch.depth = d - 1;
            ch.ply = 1;
            ch.alpha = -INF;
            ch.beta = -tmpv;

            do_move(nd.list[i].x, nd.list[i].y, static_cast<ui8>(me));
            i64 v = -negamax(ch);
            if (v > tmpv) { tmpv = v; tmpi = i; }
            undo_move(nd.list[i].x, nd.list[i].y, static_cast<ui8>(me));
        }

        if (!intime()) { break; }

        std::swap(nd.list[0], nd.list[tmpi]);
        tt_store(TTEntry{ g_key, tmpv, d, nd.list[0].x, nd.list[0].y, TT_EXACT });
        done = d;
    }

    bx = nd.list[0].x;
    by = nd.list[0].y;
    return done;
}


void clear_board()
{
    for (i16 y = 0; y < SIZE; ++y) { board[0][y] = board[1][y] = 0; }
    undo_top = 0;
    undo_depth = 0;
}

// 用固定种子铺石头，不判重（只用于造局面）
void make_position(unsigned seed, int stones)
{
    clear_board();
    std::srand(seed);

    int placed = 0;
    while (placed < stones)
    {
        int x = std::rand() % SIZE;
        int y = std::rand() % SIZE;
        if (bit_at(static_cast<i16>(x), static_cast<i16>(y)) != 2) { continue; }
        bit_put(static_cast<i16>(x), static_cast<i16>(y), static_cast<ui8>(placed & 1));
        ++placed;
    }
}

}   // namespace


int main()
{
    const unsigned seeds[6] = { 11, 22, 33, 55, 66, 77 };
    const int stone_counts[6] = { 22, 26, 30, 34, 38, 42 };
    const int depths[2] = { 12, 14 };

    for (int d = 0; d < 2; ++d)
    {
        long long total_ms = 0;
        unsigned long long total_gen = 0;

        for (int i = 0; i < 6; ++i)
        {
            make_position(seeds[i], stone_counts[i]);
            tt_clear();

            g_gen_calls = 0;

            i16 bx = 0, by = 0;
            const auto t0 = std::chrono::steady_clock::now();
            const int got = search_depth(0, depths[d], bx, by);
            const auto t1 = std::chrono::steady_clock::now();

            const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
            total_ms += static_cast<long long>(ms);
            total_gen += g_gen_calls;

            std::printf("seed %2u stones %2d depth %2d -> (%2d,%2d) %8.2f ms  gen %llu\n",
                seeds[i], stone_counts[i], got, bx, by, ms, g_gen_calls);
        }

        std::printf("== depth %d : %.1f ms total, %llu gen_moves, %.2f us/call\n\n",
            depths[d], double(total_ms), total_gen,
            total_gen ? 1000.0 * double(total_ms) / double(total_gen) : 0.0);
    }

    return 0;
}
