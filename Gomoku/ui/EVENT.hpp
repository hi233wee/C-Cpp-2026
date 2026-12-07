#pragma once

#include "core/DEF.hpp"
#include "ui/GUI.hpp"
#include "ui/WINDOW.hpp"

#include <SFML/Graphics.hpp>
#include <cmath>


// 用户交互事件
enum class UIEventType : ui8
{
    None,       // 没有事件
    Close,      // 关窗
    Place,      // 落子
    Reset,      // 重置
    Undo,       // 撤销
    AI,         // 让 AI 走
    Hover       // 鼠标悬停
};

struct UIEvent
{
    UIEventType type = UIEventType::None;
    i16 x = 0;
    i16 y = 0;  // 棋盘格坐标
};


// 访问交互事件
inline UIEvent poll_ui()
{
    while (auto event = g_window.pollEvent())
    {
        if (event->is<sf::Event::Closed>())
        {
            return { UIEventType::Close };
        }

        auto* mouse = event->getIf<sf::Event::MouseButtonPressed>();
        if (!mouse || mouse->button != sf::Mouse::Button::Left) { continue; }

        i16 gx = static_cast<i16>(std::round((mouse->position.x - OFFSET) / static_cast<double>(CELL)));
        i16 gy = static_cast<i16>(std::round((mouse->position.y - OFFSET) / static_cast<double>(CELL)));

        if (gx == SIZE + 1)     // 右侧功能栏
        {
            if (gy == 2) { return { UIEventType::Reset }; }
            if (gy == 4) { return { UIEventType::Undo }; }
            if (gy == 6) { return { UIEventType::AI }; }
            continue;
        }

        return { UIEventType::Place, gx, gy };
    }

    return {};
}


// 访问悬停位置
inline UIEvent poll_hover()
{
    auto pos = sf::Mouse::getPosition(g_window);
    i16 gx = static_cast<i16>(std::round((pos.x - OFFSET) / static_cast<double>(CELL)));
    i16 gy = static_cast<i16>(std::round((pos.y - OFFSET) / static_cast<double>(CELL)));

    if (gx < 0 || gx >= SIZE || gy < 0 || gy >= SIZE) { return {}; }
    return { UIEventType::Hover, gx, gy };
}
