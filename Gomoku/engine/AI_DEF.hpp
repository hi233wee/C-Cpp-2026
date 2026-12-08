#pragma once

#include "core/DEF.hpp"


// AI 调参：只放参数, 不放状态
// 这些是搜索内部的东西, 界面/主程序一律不该碰, 所以沉两层。
namespace ai::def
{
	inline constexpr ui8  MAX_DEPTH   = 77;		// 迭代加深上限
	inline constexpr ui16 ROOT_LIMIT  = 17;		// 根节点保留候选数
	inline constexpr ui16 THINK_DEFAULT = 700;	// 默认思考预算 (ms)
	inline constexpr ui16 TIME_CHECK  = 1023;	// 每 1024 个节点查一次时钟

	inline constexpr f64 MINE_W = 1.0;			// 候选打分权重
	inline constexpr f64 OPP_W  = 0.9;			// 暂时先这样
}
