#pragma once

#include "core/GLOBAL.hpp"
#include "ui/WINDOW.hpp"
#include "ui/TEXT.hpp"

#include <SFML/Graphics.hpp>
#include <iostream>
#include <cmath>


inline constexpr sf::Color board_color = sf::Color(220, 180, 120);
inline constexpr sf::Color bar_color   = sf::Color(198, 160, 104);
inline constexpr sf::Color ink         = sf::Color( 60,  40,  20);

inline constexpr cui16 BAR_W  = 77;                              // 右侧功能键栏宽度
inline constexpr cui16 CELL   = 77 >> 1;                         // 一个格子的像素
inline constexpr cui16 OFFSET = (77 - 7) >> 1;                   // 棋盘边上空的像素
inline constexpr cui16 SIDE   = OFFSET * 2 + CELL * (SIZE - 1);  // 棋盘像素宽


// 获取窗口
inline sf::RenderWindow get_window()
{
    return sf::RenderWindow(sf::VideoMode(sf::Vector2u(SIDE + BAR_W, SIDE)), "Gomoku");
}


// 画棋盘线
inline void draw_line()
{
    for (ui16 i = 0; i < SIZE; i++)
    {
        sf::Vertex hline[] = {
            sf::Vertex(sf::Vector2f(float(OFFSET)                    , float(OFFSET + i * CELL)), sf::Color::Black),
            sf::Vertex(sf::Vector2f(float(OFFSET + (SIZE - 1) * CELL), float(OFFSET + i * CELL)), sf::Color::Black)
        };
        g_window.draw(hline, 2, sf::PrimitiveType::Lines);

        sf::Vertex vline[] = {
            sf::Vertex(sf::Vector2f(float(OFFSET + i * CELL), float(OFFSET)                    ), sf::Color::Black),
            sf::Vertex(sf::Vector2f(float(OFFSET + i * CELL), float(OFFSET + (SIZE - 1) * CELL)), sf::Color::Black)
        };
        g_window.draw(vline, 2, sf::PrimitiveType::Lines);
    }   // 两点确定一条直线
}


// 画棋子
inline void draw_stone(i16 x, i16 y, ui8 color)
{
    static sf::CircleShape piece(CELL / 2 - 2); // 半径

    piece.setPosition(sf::Vector2f(
        OFFSET + x * CELL - piece.getRadius(),
        OFFSET + y * CELL - piece.getRadius()
    ));
    piece.setFillColor(color == 0 ? sf::Color::Black : sf::Color::White);
    g_window.draw(piece);
}


// 画功能区
inline void draw_bar()
{
    static sf::RectangleShape bar(sf::Vector2f(BAR_W, SIDE));
    bar.setPosition(sf::Vector2f(SIDE, 0));
    bar.setFillColor(bar_color);    // 功能键栏底色
    g_window.draw(bar);
}


// 画按钮背景  对齐网格  返回中心
inline sf::Vector2f draw_button(ui8 idx)
{
    constexpr float W = (BAR_W / CELL - 1) * CELL - 7;
    constexpr float H = CELL - 7;
    constexpr float X = SIDE + (BAR_W - W) / 2;

    float Y = static_cast<float>(OFFSET + (idx << 1) * CELL) - H / 2;

    static sf::RectangleShape button(sf::Vector2f(W, H));
    button.setPosition(sf::Vector2f(X, Y));
    button.setFillColor(sf::Color(236, 210, 166));
    button.setOutlineColor(sf::Color(120, 88, 48));
    button.setOutlineThickness(1);
    g_window.draw(button);

    return sf::Vector2f(X + W / 2, Y + H / 2);
}


// 画重置按钮
inline void reset_button()
{
    sf::Vector2f c = draw_button(1);

    constexpr float PI    = 3.14159265f;
    constexpr float R_OUT = 8.f;    // 外半径
    constexpr float R_IN  = 5.f;    // 内半径
    constexpr float A0    = 300.f;
    constexpr float A1    = 600.f;

    sf::VertexArray arc(sf::PrimitiveType::TriangleStrip);  // 多个矩形模拟扇形
    for (float a = A0; a <= A1; a += 6.f)
    {
        float rad = a * PI / 180.f;
        float cs = std::cos(rad), sn = std::sin(rad);
        arc.append(sf::Vertex(sf::Vector2f(c.x + R_OUT * cs, c.y + R_OUT * sn), ink));
        arc.append(sf::Vertex(sf::Vector2f(c.x + R_IN  * cs, c.y + R_IN  * sn), ink));
    }
    g_window.draw(arc);

    float rad = A1 * PI / 180.f;
    sf::Vector2f out( std::cos(rad), std::sin(rad));    // 径向
    sf::Vector2f tan(-std::sin(rad), std::cos(rad));    // 顺时针切线
    sf::Vector2f mid = c + out * ((R_OUT + R_IN) / 2.f);

    sf::ConvexShape head(3);
    head.setPoint(0, mid + out * 3.f);
    head.setPoint(1, mid - out * 3.f);
    head.setPoint(2, mid + tan * 6.f);
    head.setFillColor(ink);
    g_window.draw(head);
}


// 画撤销按钮
inline void undo_button()
{
    sf::Vector2f c = draw_button(2);

    sf::ConvexShape tri(3);
    tri.setPoint(0, sf::Vector2f(0.f, 0.f));
    tri.setPoint(1, sf::Vector2f(0.f, 12.f));
    tri.setPoint(2, sf::Vector2f(-9.f, 6.f));
    tri.setPosition(sf::Vector2f(c.x + 4.f, c.y - 6.f));
    tri.setFillColor(ink);
    g_window.draw(tri);
}


// 画 AI 按钮
inline void AI_button()
{
    sf::Vector2f c = draw_button(3);

    sf::Text text(FONT, "AI", 14);
    text.setFillColor(ink);
    sf::FloatRect box = text.getLocalBounds();
    text.setPosition(sf::Vector2f(
        c.x - box.size.x / 2 - box.position.x,
        c.y - box.size.y / 2 - box.position.y));
    g_window.draw(text);
}


// 画整个屏幕
inline void draw_screen()
{
    g_window.clear(board_color);

    draw_line();

    draw_bar();

    reset_button();

    undo_button();

    AI_button();

    for (ui16 i = 0; i < SIZE; ++i)
    {
        for (ui16 j = 0; j < SIZE; ++j)
        {
            ui8 c = bit_at(i, j);
            if (c != 2) { draw_stone(i, j, c); }
        }
    }
}
