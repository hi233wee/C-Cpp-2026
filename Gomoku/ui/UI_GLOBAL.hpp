#pragma once

#include "ui/UI_TYPE.hpp"

#include <SFML/Graphics.hpp>


// UI 运行期状态：窗口 / 字体 / 交互
namespace ui
{
	inline Window g_window;		// 唯一的窗口
	inline Font   g_font;		// 唯一的字体
	inline bool   g_drag = false;	// 滑条是否正在拖
}
