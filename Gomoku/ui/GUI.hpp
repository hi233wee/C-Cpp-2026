#pragma once

#include "core/GLOBAL.hpp"
#include "ui/LAYOUT.hpp"
#include "ui/WINDOW.hpp"
#include "ui/TEXT.hpp"

#include <SFML/Graphics.hpp>
#include <cstdio>
#include <iostream>
#include <cmath>


// ---------------- 配色：与网页 / APK 同一套深绿主题 ----------------
inline constexpr sf::Color board_color = sf::Color(30, 61, 42);    // #1e3d2a
inline constexpr sf::Color line_color  = sf::Color(85, 148, 107);  // #55946b
inline constexpr sf::Color bar_color   = sf::Color(16, 29, 22);    // 右侧面板
inline constexpr sf::Color card_color  = sf::Color(24, 42, 32);
inline constexpr sf::Color ink         = sf::Color(214, 234, 217);
inline constexpr sf::Color dim         = sf::Color(123, 154, 133);
inline constexpr sf::Color accent      = sf::Color(79, 208, 138);  // #4fd08a
inline constexpr sf::Color btn_bg      = sf::Color(27, 44, 35);
inline constexpr sf::Color btn_edge    = sf::Color(44, 68, 54);


// ---------------- 版面：左边棋盘 + 右边面板（和网页一致） ----------------
inline constexpr float WINDOW_W = float(SIDE + PANEL_W);
inline constexpr float WINDOW_H = float(SIDE);

// 面板内边距与行位置
inline constexpr float PX = float(SIDE) + 16.f;                   // 面板文字左边界
inline constexpr float PR = float(SIDE + PANEL_W) - 16.f;         // 面板文字右边界

inline constexpr float TITLE_Y  = 16.f;
inline constexpr float TURN_Y   = 58.f;
inline constexpr float SLIDER_LABEL_Y = 122.f;
inline constexpr float SLIDER_Y = 156.f;
inline constexpr float STATS_Y  = 196.f;
inline constexpr float STATS_ROW = 34.f;

// 底部两个按钮：撤销 / 重开 一行，让 AI 走 独占一行
inline constexpr float BTN_H  = 44.f;
inline constexpr float BTN_GAP = 10.f;
inline constexpr float BTN_ROW2_Y = WINDOW_H - 58.f;
inline constexpr float BTN_ROW1_Y = BTN_ROW2_Y - BTN_H - BTN_GAP;
inline constexpr float BTN_W  = (PR - PX - BTN_GAP) / 2.f;

// 时间范围与步长
inline constexpr ui16 THINK_MIN  = 100;
inline constexpr ui16 THINK_MAX  = 7000;
inline constexpr ui16 THINK_STEP = 100;

inline constexpr float SLIDER_X0 = PX;
inline constexpr float SLIDER_X1 = PR;
inline constexpr float KNOB_R    = 8.f;


// 获取窗口
inline sf::RenderWindow get_window(float scale = 1.f)
{
    const auto w = static_cast<unsigned int>(WINDOW_W * scale);
    const auto h = static_cast<unsigned int>(WINDOW_H * scale);

    sf::RenderWindow window(sf::VideoMode(sf::Vector2u(w, h)), "Gomoku");
    window.setView(sf::View(sf::FloatRect({ 0.f, 0.f }, { WINDOW_W, WINDOW_H })));
    return window;
}


// 画棋盘线
inline void draw_line()
{
    for (ui16 i = 0; i < SIZE; i++)
    {
        sf::Vertex hline[] = {
            sf::Vertex(sf::Vector2f(float(OFFSET)                    , float(OFFSET + i * CELL)), line_color),
            sf::Vertex(sf::Vector2f(float(OFFSET + (SIZE - 1) * CELL), float(OFFSET + i * CELL)), line_color)
        };
        g_window.draw(hline, 2, sf::PrimitiveType::Lines);

        sf::Vertex vline[] = {
            sf::Vertex(sf::Vector2f(float(OFFSET + i * CELL), float(OFFSET)                    ), line_color),
            sf::Vertex(sf::Vector2f(float(OFFSET + i * CELL), float(OFFSET + (SIZE - 1) * CELL)), line_color)
        };
        g_window.draw(vline, 2, sf::PrimitiveType::Lines);
    }

    static sf::CircleShape star(2.2f);
    star.setFillColor(line_color);
    for (i16 x : { 3, 7, 11 })
        for (i16 y : { 3, 7, 11 })
        {
            if (x != 7 && y != 7) { continue; }
            star.setPosition(sf::Vector2f(OFFSET + x * CELL - 2.2f, OFFSET + y * CELL - 2.2f));
            g_window.draw(star);
        }
}


// 悬停预览：半透明，和网页 0.34 alpha 的效果一致
inline void draw_hover_stone(i16 x, i16 y, ui8 color)
{
    static sf::CircleShape ghost(CELL / 2 - 2);
    ghost.setPosition(sf::Vector2f(
        OFFSET + x * CELL - ghost.getRadius(),
        OFFSET + y * CELL - ghost.getRadius()));
    ghost.setFillColor(color == 0 ? sf::Color(0, 0, 0, 90) : sf::Color(255, 255, 255, 90));
    ghost.setOutlineThickness(1.f);
    ghost.setOutlineColor(sf::Color(79, 208, 138, 140));
    g_window.draw(ghost);
}

// 画棋子
inline void draw_stone(i16 x, i16 y, ui8 color)
{
    static sf::CircleShape piece(CELL / 2 - 2);

    piece.setPosition(sf::Vector2f(
        OFFSET + x * CELL - piece.getRadius(),
        OFFSET + y * CELL - piece.getRadius()
    ));
    piece.setFillColor(color == 0 ? sf::Color(12, 14, 12) : sf::Color(238, 244, 238));
    piece.setOutlineThickness(1.f);
    piece.setOutlineColor(color == 0 ? sf::Color(90, 120, 100) : sf::Color(150, 190, 165));
    g_window.draw(piece);
}


// 面板底板
inline void draw_panel()
{
    static sf::RectangleShape panel{ sf::Vector2f(float(PANEL_W), float(SIDE)) };
    panel.setPosition(sf::Vector2f(float(SIDE), 0.f));
    panel.setFillColor(bar_color);
    g_window.draw(panel);

    static sf::RectangleShape edge{ sf::Vector2f(1.f, float(SIDE)) };
    edge.setPosition(sf::Vector2f(float(SIDE), 0.f));
    edge.setFillColor(sf::Color(44, 68, 54));
    g_window.draw(edge);
}


// 一个按钮的矩形
inline sf::FloatRect button_rect(int idx)   // 0 = 撤销, 1 = 重开, 2 = AI
{
    if (idx == 2)
    {
        return sf::FloatRect(sf::Vector2f(PX, BTN_ROW2_Y), sf::Vector2f(PR - PX, BTN_H));
    }
    const float x = (idx == 0) ? PX : (PX + BTN_W + BTN_GAP);
    return sf::FloatRect(sf::Vector2f(x, BTN_ROW1_Y), sf::Vector2f(BTN_W, BTN_H));
}


inline void draw_button_box(int idx, bool primary)
{
    sf::FloatRect r = button_rect(idx);

    static sf::RectangleShape box{ sf::Vector2f(1.f, 1.f) };
    box.setSize(r.size);
    box.setPosition(r.position);
    box.setFillColor(primary ? accent : btn_bg);
    box.setOutlineColor(primary ? sf::Color(55, 168, 108) : btn_edge);
    box.setOutlineThickness(1.f);
    g_window.draw(box);
}


inline void draw_center_text(sf::FloatRect r, const sf::String& text, unsigned size, sf::Color color)
{
    sf::Text t(FONT, text, size);
    t.setFillColor(color);
    sf::FloatRect b = t.getLocalBounds();
    t.setPosition(sf::Vector2f(
        r.position.x + (r.size.x - b.size.x) / 2.f - b.position.x,
        r.position.y + (r.size.y - b.size.y) / 2.f - b.position.y));
    g_window.draw(t);
}


// 面板顶部：轮到谁
inline void draw_turn()
{
    sf::Text label(FONT, U8("轮到"), 18);
    label.setFillColor(dim);
    label.setPosition(sf::Vector2f(PX, TURN_Y));
    g_window.draw(label);

    const ui8 side = g_turn_side;

    // 和网页一致：标签下一行，左边一个棋子 + 棋色文字，垂直居中对齐
    sf::Text who(FONT, U8(side == 0 ? "黑棋" : "白棋"), 20);
    who.setFillColor(ink);

    sf::FloatRect b = who.getLocalBounds();
    const float ty = TURN_Y + 22.f;
    who.setPosition(sf::Vector2f(PX + 30.f, ty));
    g_window.draw(who);

    const float cy = ty + b.position.y + b.size.y / 2.f;

    static sf::CircleShape dot(9.f);
    dot.setOrigin(sf::Vector2f(9.f, 9.f));
    dot.setPosition(sf::Vector2f(PX + 10.f, cy));
    dot.setFillColor(side == 0 ? sf::Color(16, 18, 16) : sf::Color(238, 244, 238));
    dot.setOutlineColor(side == 0 ? sf::Color(120, 160, 132) : sf::Color(150, 190, 165));
    dot.setOutlineThickness(1.f);
    g_window.draw(dot);
}


// 思考时间滑条（面板内）
inline void draw_slider()
{
    sf::Text label(FONT, U8("AI 思考预算"), 18);
    label.setFillColor(dim);
    label.setPosition(sf::Vector2f(PX, SLIDER_LABEL_Y));
    g_window.draw(label);

    char buf[24];
    std::snprintf(buf, sizeof buf, "%u ms", unsigned(g_think_ms));
    sf::Text value(FONT, buf, 18);
    value.setFillColor(ink);
    sf::FloatRect vb = value.getLocalBounds();
    value.setPosition(sf::Vector2f(PR - vb.size.x - vb.position.x, SLIDER_LABEL_Y));
    g_window.draw(value);

    static sf::RectangleShape track{ sf::Vector2f(SLIDER_X1 - SLIDER_X0, 4.f) };
    track.setSize(sf::Vector2f(SLIDER_X1 - SLIDER_X0, 4.f));
    track.setPosition(sf::Vector2f(SLIDER_X0, SLIDER_Y - 2.f));
    track.setFillColor(sf::Color(34, 58, 44));
    g_window.draw(track);

    const float t = float(g_think_ms - THINK_MIN) / float(THINK_MAX - THINK_MIN);
    const float kx = SLIDER_X0 + (SLIDER_X1 - SLIDER_X0) * t;

    static sf::RectangleShape fill{ sf::Vector2f(1.f, 4.f) };
    fill.setSize(sf::Vector2f(kx - SLIDER_X0, 4.f));
    fill.setPosition(sf::Vector2f(SLIDER_X0, SLIDER_Y - 2.f));
    fill.setFillColor(accent);
    g_window.draw(fill);

    static sf::CircleShape knob(KNOB_R);
    knob.setOrigin(sf::Vector2f(KNOB_R, KNOB_R));
    knob.setPosition(sf::Vector2f(kx, SLIDER_Y));
    knob.setFillColor(accent);
    g_window.draw(knob);
}


// 状态四项：深度 / 局面分 / 用时 / 手数（和网页一样：标签 + 数值同行，左对齐）
inline void draw_stats()
{
    const char* keys[4] = { "深度", "局面分", "用时", "手数" };

    char vals[4][24];
    std::snprintf(vals[0], sizeof vals[0], "%d", int(g_last_depth));
    std::snprintf(vals[1], sizeof vals[1], "%lld", static_cast<long long>(g_last_score));
    std::snprintf(vals[2], sizeof vals[2], "%u ms", unsigned(g_last_ms));
    std::snprintf(vals[3], sizeof vals[3], "%d", int(g_step_count));

    for (int i = 0; i < 4; ++i)
    {
        const float y = STATS_Y + i * STATS_ROW;

        sf::Text key(FONT, U8(keys[i]), 16);
        key.setFillColor(dim);
        key.setPosition(sf::Vector2f(PX, y));
        g_window.draw(key);

        sf::Text value(FONT, vals[i], 16);
        value.setFillColor(i == 1 ? accent : ink);
        value.setPosition(sf::Vector2f(PX + key.getLocalBounds().size.x + 10.f, y));
        g_window.draw(value);
    }
}

// 按钮
inline void draw_buttons()
{
    draw_button_box(0, false);
    draw_center_text(button_rect(0), U8("撤销"), 20, ink);

    draw_button_box(1, false);
    draw_center_text(button_rect(1), U8("重开"), 20, ink);

    draw_button_box(2, true);
    draw_center_text(button_rect(2), U8("让 AI 走"), 20, sf::Color(6, 33, 15));
}


// 画整个屏幕
inline void draw_screen()
{
    g_window.clear(bar_color);

    static sf::RectangleShape board_rect{ sf::Vector2f(float(SIDE), float(SIDE)) };
    board_rect.setPosition(sf::Vector2f(0.f, 0.f));
    board_rect.setFillColor(board_color);
    g_window.draw(board_rect);

    draw_line();

    for (ui16 i = 0; i < SIZE; ++i)
        for (ui16 j = 0; j < SIZE; ++j)
        {
            ui8 c = bit_at(i, j);
            if (c != 2) { draw_stone(i, j, c); }
        }

    draw_panel();
    draw_turn();
    draw_slider();
    draw_stats();
    draw_buttons();
}
