#pragma once

#include "engine/AI_DEF.hpp"


// AI 状态：跨步统计 + 实时预算
namespace ai
{
	inline ui16 g_think_ms   = def::THINK_DEFAULT;	// 由界面滑条实时改
	inline ui8  g_last_depth = 0;					// 上一步完成深度
	inline i64  g_last_score = 0;					// 上一步根分值
	inline ui32 g_last_ms    = 0;					// 上一步实际用时
}
