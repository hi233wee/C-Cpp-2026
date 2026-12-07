#pragma once

#include "core/DEF.hpp"
#include "ui/GUI.hpp"
#include "ui/WINDOW.hpp"

#include <SFML/Graphics.hpp>
#include <algorithm>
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


// 滑条拖动状态
inline bool g_drag_slider = false;

// 由横坐标反算思考时间
inline void set_think_from_x(float x)
{
    float t = (x - SLIDER_X0) / (SLIDER_X1 - SLIDER_X0);
    t = std::clamp(t, 0.f, 1.f);

    ui16 v = ui16(THINK_MIN + t * (THINK_MAX - THINK_MIN));
    v = ui16(((v + THINK_STEP / 2) / THINK_STEP) * THINK_STEP);

    if (v < THINK_MIN) { v = THINK_MIN; }
    if (v > THINK_MAX) { v = THINK_MAX; }
    g_think_ms = v;
}


inline bool in_rect(sf::FloatRect r, sf::Vector2f p)
{
    return r.contains(p);
}


// 访问交互事件
inline UIEvent poll_ui()
{
    while (auto event = g_window.pollEvent())
    {
        if (event->is<sf::Event::Closed>())
        {
            return { UIEventType::Close };
        }

        if (auto* moved = event->getIf<sf::Event::MouseMoved>())
        {
            if (g_drag_slider) { set_think_from_x(g_window.mapPixelToCoords(moved->position).x); }
            continue;
        }

        if (auto* released = event->getIf<sf::Event::MouseButtonReleased>())
        {
            if (released->button == sf::Mouse::Button::Left) { g_drag_slider = false; }
            continue;
        }

        auto* mouse = event->getIf<sf::Event::MouseButtonPressed>();
        if (!mouse || mouse->button != sf::Mouse::Button::Left) { continue; }

        const sf::Vector2f p = g_window.mapPixelToCoords(mouse->position);

        // 右侧面板
        if (p.x >= float(SIDE))
        {
            // 滑条：上下 14 px 都算命中，方便点
            if (std::abs(p.y - SLIDER_Y) <= 14.f && p.x >= SLIDER_X0 - 6.f && p.x <= SLIDER_X1 + 6.f)
            {
                g_drag_slider = true;
                set_think_from_x(p.x);
                continue;
            }

            if (in_rect(button_rect(2), p)) { return { UIEventType::AI }; }
            if (in_rect(button_rect(0), p)) { return { UIEventType::Undo }; }
            if (in_rect(button_rect(1), p)) { return { UIEventType::Reset }; }
            continue;
        }

        // 棋盘
        i16 gx = static_cast<i16>(std::round((p.x - OFFSET) / static_cast<double>(CELL)));
        i16 gy = static_cast<i16>(std::round((p.y - OFFSET) / static_cast<double>(CELL)));
        return { UIEventType::Place, gx, gy };
    }

    return {};
}


// 访问悬停位置
inline UIEvent poll_hover()
{
    const sf::Vector2f world = g_window.mapPixelToCoords(sf::Mouse::getPosition(g_window));
    i16 gx = static_cast<i16>(std::round((world.x - OFFSET) / static_cast<double>(CELL)));
    i16 gy = static_cast<i16>(std::round((world.y - OFFSET) / static_cast<double>(CELL)));

    if (gx < 0 || gx >= SIZE || gy < 0 || gy >= SIZE) { return {}; }
    return { UIEventType::Hover, gx, gy };
}
