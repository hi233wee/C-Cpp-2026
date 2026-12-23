#pragma once

#include "../common/type.hpp"
#include "maze_common.hpp"
#include "ui/maze_ui.hpp"
#include "ui/ui_screen.hpp"
#include "ui/ui_play.hpp"
#include "ui/ui_set.hpp"

#include <random>
#include <stack>
#include <string>
#include <utility>
#include <vector>

#include <windows.h>


namespace _maze_
{

// 0-11 随机数 // 2, 3, 4 的公倍数 12
inline i32 Rand()
{
    static std::uniform_int_distribution<i32> RAND(0, 11);
    return RAND(RNG);
}


// 生成迷宫
inline void generate_maze()
{
    // 算大小 //
    i32 room_col = (maze_W - 3) / 2;
    i32 room_row = (maze_H - 3) / 2; // 房间行列数
    maze_W = 2 * room_col + 3;
    maze_H = 2 * room_row + 3; // 网格比 (2n + 1) 再多一圈

    maze.clear();
    maze.assign(maze_H, std::string(maze_W, '#'));

    // 搜索状态 //
    std::vector<std::vector<bool>> vis(room_row, std::vector<bool>(room_col, 0));
    vis[0][0] = 1; // vis == 1: 房间在队列
    std::stack<std::pair<i32, i32>> st; // 记录房间坐标
    st.push(std::make_pair(0, 0));

    // 辅助 //
    i32 R, C, NR, NC, n, cand[4], d;
    constexpr i32 DR[4] = {-1, 1, 0, 0};
    constexpr i32 DC[4] = { 0, 0,-1, 1}; // 偏移

    maze[2][2] = ' ';
    // DFS 回溯法, 保证全联通 (还是这个好看)
    while (!st.empty())
    {
        R = st.top().first;
        C = st.top().second;
        n = 0;

        for (ui64 i = 0; i < 4; i++)
        {
            // 四个方向搜 //
            NR = R + DR[i];
            NC = C + DC[i];

            if (NR >= 0 && NR < room_row &&NC >= 0 && NC < room_col && !vis[NR][NC])
            {
                cand[n++] = i; // 存候选挖墙方向
            }
        }

        if (n == 0) { st.pop(); continue; }

        d  = cand[Rand() % n]; // 随机选一个方向
        NR = R + DR[d];
        NC = C + DC[d];
        maze[2 * R + 2 + DR[d]][2 * C + 2 + DC[d]] = ' ';
        maze[2 * NR + 2][2 * NC + 2] = ' '; // 挖墙 (注意坐标换算)
        vis[NR][NC] = 1;
        st.push(std::make_pair(NR, NC)); // 新房间
    }

    // 神秘捷径 //
    for (i32 x = 0; x < maze_W; x++) { maze[0][x] = '7'; maze[maze_H - 1][x] = '7'; }
    for (i32 y = 0; y < maze_H; y++) { maze[y][0] = '7'; maze[y][maze_W - 1] = '7'; }

    maze[         1][         2] = 'S'; // 入口
    maze[maze_H - 2][maze_W - 3] = 'E'; // 出口
}


// 运行游戏 // 返回是否胜利
inline bool run_game()
{
    // 玩家放到入口 //
    i32 px = 2, py = 1;
    _ui_::put_player(px, py);

    // 开始计时 //
    LARGE_INTEGER frequency, start, end;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&start);

    // 运动和打印 //
    for (;;)
    {
        // 辅助 //
        static i32 dx, dy, nx, ny;

        if (!_ui_::get_dir(dx, dy)) { return false; }
        if (dx == 0 && dy == 0) { continue; }

        // 前方 //
        nx = px + dx;
        ny = py + dy;
        if (nx < 0 || ny < 0 || nx >= maze_W || ny >= maze_H) { continue; } // 出界
        if (maze[ny][nx] == 35) { continue; } // 撞墙 //'#'

        // 打印原处 //
        _ui_::put_cell(px, py);

        // 打印玩家 //
        px = nx;
        py = ny;
        _ui_::put_player(px, py);

        // 到终点 //
        if (maze[py][px] == 69) // 'E'
        {
            QueryPerformanceCounter(&end); // 结束计时
            const f64 dt = end.QuadPart - start.QuadPart;
            MS = dt / frequency.QuadPart * 1000;

            return true;
        }
    }
}


// 随机迷宫 + 一堆功能
inline i32 run()
{
    _ui_::init();

    for (i32 k = 0;;)
    {
        _ui_::main_screen(k);
        if (k == 0) { break; }
        if (k == 2)
        {
            for (;;)
            {
                _ui_::set_screen(k);
                if (k == 0) { break; }
                switch (k)
                {
                case 1: _ui_::pick_symbol();     break; // '1'
                case 2: _ui_::pick_color(1);     break; // '2'
                case 3: _ui_::pick_color(2);     break; // '3'
                case 4: _ui_::pick_color(3);     break; // '4'
                case 5: _ui_::set_maze_size();   break; // '5'
                }
            }
            continue;
        }

        generate_maze();

        _ui_::start_play();
        if (!run_game()) { continue; }

        _ui_::end_screen();
    }

    _ui_::end();
    return 0;
}

}   // namespace _maze_
