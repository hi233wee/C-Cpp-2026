#pragma once

#include "ui/UI_GLOBAL.hpp"
#include "ui/UI_TYPE.hpp"

#include "ui/icon_data.hpp"

#include <SFML/Graphics.hpp>


// 窗口图标（标题栏 / 任务栏 / Alt-Tab）
namespace ui
{
	// 内嵌 PNG 一次性读进 Image, 失败就不设图标, 窗口照开
	inline void apply_icon()
	{
		static Image img;
		static bool ok = img.loadFromMemory(ICON_PNG, ICON_PNG_SIZE);

		if (ok) { g_window.setIcon(img); }
	}
}
