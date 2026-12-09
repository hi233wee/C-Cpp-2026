#pragma once

#include "core/DEF.hpp"

#include <climits>

#include <array>


// AI 调参：只放参数, 不放状态
// 这些是搜索内部的东西, 界面/主程序一律不该碰, 所以沉两层。
namespace ai
{
	inline constexpr ui8  MAX_DEPTH   = 77;		// 迭代加深上限
	inline constexpr i16  ROOT_LIMIT  = 17;		// 根节点保留候选数
	inline constexpr ui16 TIME_CHECK  = 1023;	// 每 1024 个节点查一次时钟

	// 候选限制模式：1=根17/子depth+2，2=根d*2/子depth+2，3=当前 d+log2(d)
	enum LimitMode : ui8
	{
		LIM_17_D2 = 1,
		LIM_2D_D2 = 2,
		LIM_LOG2  = 3,
	};

	// log2 查表：搜索深度是 0..MAX_DEPTH 的小整数, std::log2 走浮点不划算。
	// 返回 floor(log2(n)), n==0 返回 0。编译期建表, 运行期一次数组取值。
	inline constexpr std::array<i8, MAX_DEPTH + 1> LOG2_TAB = []
	{
		std::array<i8, MAX_DEPTH + 1> t{};
		for (ui8 i = 2; i <= MAX_DEPTH; ++i)
		{
			i8 v = t[i >> 1];
			++v;
			t[i] = v;
		}
		return t;
	}();

	inline constexpr i8 i8log2(ui8 n)
	{
		return n <= MAX_DEPTH ? LOG2_TAB[n] : 0;
	}

	inline constexpr f64 MINE_W = 1.0;			// 候选打分权重
	inline constexpr f64 OPP_W  = 0.9;			// 暂时先这样


	// ---------------------------------------------------------------- 分值 / 棋型
	constexpr i64 INF = LLONG_MAX >> 2;

	enum Level : ui8  // 棋型等级
	{
		LV_NONE = 0,
		LV_JJO2, LV_JO2, LV_CO2,		// 跳两格 / 跳一格 / 连
		LV_S3,							// 眠三 (不分跳连)
		LV_JO3, LV_CO3,					// 跳活三 / 连活三
		LV_S4,  LV_O4,  LV_5
	};

	// 组合分
	constexpr i64 S_5    = 77'777'777'777;   // 五连
	constexpr i64 S_O4   =  7'777'777'777;   // 活四
	constexpr i64 S_S4S4 =  7'777'777'777;   // 双眠四
	constexpr i64 S_S4O3 =     77'777'777;   // 眠四活三
	constexpr i64 S_O3O3 =      7'777'777;   // 双活三
	constexpr i64 S_S4S3 =      1'777'777;   // 眠四眠三
	constexpr i64 S_S4O2 =        777'777;   // 眠四活二
	constexpr i64 S_S4   =        177'777;   // 冲(眠)四
	constexpr i64 S_O3S3 =         37'777;   // 活三眠三
	constexpr i64 S_O3O2 =         17'777;   // 活三活二
	constexpr i64 S_CO3  =         17'777;   // 连活三
	constexpr i64 S_JO3  =         12'777;   // 跳活三
	constexpr i64 S_S3S3 =          1'777;   // 双眠三
	constexpr i64 S_S3O2 =          1'277;   // 眠三活二
	constexpr i64 S_S3   =            777;   // 眠三
	constexpr i64 S_O2O2 =            177;   // 双活二
	constexpr i64 S_CO2  =             37;   // 连活二
	constexpr i64 S_JO2  =             17;   // 跳一格的活二
	constexpr i64 S_JJO2 =              7;   // 跳两格的活二
	// 强不可打断, 先中可被 中+堵 打断, 弱可被中打断
	// 我在想: 有些组合好像没什么用, 还不如直接加
}
