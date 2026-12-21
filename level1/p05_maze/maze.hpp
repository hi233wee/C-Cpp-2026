#pragma once

#include "../common/type.hpp"

#include <random>
#include <stack>
#include <string>
#include <utility>
#include <vector>


namespace maze
{

inline constexpr i32 min_W = 52;	// 最小宽度 (选色 52 列)
inline constexpr i32 min_H = 14;	// 最小高度 (设置 12 行 + 上下空)

inline std::random_device RD;
inline std::mt19937 RNG(RD());
inline std::uniform_int_distribution<i32> RAND(0, 11);         // 2, 3, 4 的公倍数 12
inline std::uniform_int_distribution<i32> RAND_COLOR(1, 15);   // 1-15 随机颜色, 避开黑色


// 随机函数 //

inline i32 Rand()	// 0-11 随机数
{
	return RAND(RNG);
}

inline i32 Rand_color()	// 0-15 随机颜色
{
	return RAND_COLOR(RNG);
}

inline i32 Rand(i32 l, i32 r)	// l-r 随机数
{
	std::uniform_int_distribution<i32> dist(l, r);

	return dist(RNG);
}

inline i32 maze_W = 27, maze_H = 27; // 地图宽高
inline std::vector<std::string> maze;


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

			if (NR >= 0 && NR < room_row && NC >= 0 && NC < room_col && !vis[NR][NC])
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

	/*  Wilson 均匀随机 生成树
	先确定树根 (起点或终点)
	随机选树外起点
	随机游走
	路径成环直接去环 (多走的路去掉)
	走到树就加入
	重复, 直到全在树上

	std::vector<std::vector<bool>> T_vis(room_row, std::vector<bool>(room_col, 0));	// 在树上
	std::vector<std::pair<i32, i32>> room;	// 树外房间

	T_vis[0][0] = true;

	for (i32 i = 0; i < room_row; ++i) for (i32 j = 0; j < room_col; ++j)
	{
		room.push_back(std::make_pair(i, j));	// 后面判断在不在树上
	}

	std::vector<std::vector<ui64>> P_vis(room_row, std::vector<ui64>(room_col, 0));	// 在路上, 数字为第几位
	std::vector<std::pair<i32, i32>> path;	// 路径队列
	i32 PR, PC, NR, NC, n, D_[4], D;	// 坐标, 下一个, 方向
	constexpr i32 DR[4] = {-1, 1, 0, 0};
	constexpr i32 DC[4] = { 0, 0,-1, 1};	// 方向

	while (!room.empty())
	{
		D = Rand(0, room.size() - 1);	// 选用一个 D
		PR = room[D].first;
		PC = room[D].second;
		if (T_vis[PR][PC]) { room.erase(room.begin() + D); continue; }	// 删掉树上的
		P_vis[PR][PC] = 1;
		path.push_back(std::make_pair(PR, PC));

		for (;;)
		{
			n = 0;

			for (ui64 i = 0; i < 4; i++)
			{
				NR = PR + DR[i];
				NC = PC + DC[i];
				if (NR < 0 || NC < 0 || NR >= room_row || NC >= room_col) { continue; }
				D_[n++] = i;
			}	// 绝对有方向, n != 0

			D = D_[Rand() % n];
			NR = PR + DR[D];
			NC = PC + DC[D];

			if (P_vis[NR][NC])
			{
				for (ui64 i = P_vis[PR][PC] - 1; i >= P_vis[NR][NC]; --i)	// 往回删
				{
					PR = path[i].first;
					PC = path[i].second;
					P_vis[PR][PC] = 0;
					path.pop_back();
				}	// 去环

				path.pop_back();	// 后面会加, 以免重复加

				if (path.empty())
				{
					PR = PC = 0;
				}
				else
				{
					PR = path.back().first;
					PC = path.back().second;
				}
			}

			if (T_vis[NR][NC])
			{
				while (!path.empty())	// 往回加到树上
				{
					maze[(((PR << 1) + (NR << 1)) >> 1) + 2][(((PC << 1) + (NC << 1)) >> 1) + 2] = ' ';
					T_vis[PR][PC] = true;
					P_vis[PR][PC] = 0;
					NR = PR;
					NC = PC;
					PR = path.back().first;
					PC = path.back().second;
					path.pop_back();
				}

				break;	// 走到树上了
			}

			P_vis[NR][NC] = P_vis[PR][PC] + 1;
			PR = NR;
			PC = NC;
			path.push_back(std::make_pair(PR, PC));
		}
	}

	for (i32 y = 1; y <= room_row; y++) for (i32 x = 1; x <= room_col; x++)
	{
		maze[y << 1][x << 1] = ' ';	// 把房间挖开了
	}

	*/

	// 神秘捷径 //
	for (i32 x = 0; x < maze_W; x++) { maze[0][x] = '7'; maze[maze_H - 1][x] = '7'; }
	for (i32 y = 0; y < maze_H; y++) { maze[y][0] = '7'; maze[y][maze_W - 1] = '7'; }

	maze[         1][         2] = 'S'; // 入口
	maze[maze_H - 2][maze_W - 3] = 'E'; // 出口
}


// 随机迷宫 + 一堆功能
inline i32 run()
{
	// 初始化 //
	con::init_cp();
	con::set_console_font();
	con::set_size(0, 0, min_W, min_H);
	con::get_size(con::C_col, con::C_row);
	con::lock_window();
	con::hide_cursor();

	main_screen();

	con::show_cursor();
	con::unlock_window();
	con::set_color(0, 7);

	return 0;
}

}	// namespace maze
