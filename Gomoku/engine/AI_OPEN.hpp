#pragma once

#include "core/DEF.hpp"
#include "engine/ai.hpp"


namespace app
{

inline Move ai_think(ui8 side)
{
	return ai::AI(side);
}

inline void ai_reset_stats()
{
	g_last_depth = 0;
	g_last_score = 0;
	g_last_ms = 0;
}

}	// namespace app
