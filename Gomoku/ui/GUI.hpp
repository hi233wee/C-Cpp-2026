#pragma once

#include "core/GLOBAL.hpp"
#include "ui/WINDOW.hpp"
#include "ui/TEXT.hpp"

#include <SFML/Graphics.hpp>
#include <iostream>
#include <cstdio>
#include <cmath>


// ---------------- 配色：与网页 / APK 同一套深绿主题 ----------------
inline constexpr sf::Color board_color = sf::Color(30, 61, 42);    // #1e3d2a
inline constexpr sf::Color line_color  = sf::Color(85, 148, 107);  // #55946b
inline constexpr sf::Color bar_color   = sf::Color(16, 29, 22);    // 侧栏 / 底栏
inline constexpr sf::Color panel_color = sf::Color(24, 42, 32);
inline constexpr sf::Color ink         = sf::Color(214, 234, 217); // 文字 / 图标
inline constexpr sf::Color dim         = sf::Color(123, 154, 133);
inline constexpr sf::Color accent      = sf::Color(79, 208, 138);  // #4fd08a
inline constexpr sf::Color btn_bg      = sf::Color(27, 44, 35);
inline constexpr sf::Color btn_hover   = sf::Color(36, 57, 45);
inline constexpr sf::Color btn_edge    = sf::Color(44, 68, 54);


// ---------------- 版面 ----------------
inline constexpr cui16 CELL   = 38;                              // 一个格子的像素
inline constexpr cui16 OFFSET = 35;                              // 棋盘边上空的像素
inline constexpr cui16 SIDE   = OFFSET * 2 + CELL * (SIZE - 1);  // 棋盘像素宽
inline constexpr cui16 BAR_W  = 77;                              // 右侧功能键栏宽度
inline constexpr cui16 BOTTOM_H = 58;                            // 底部思考时间栏

inline constexpr float WINDOW_W = float(SIDE + BAR_W);
inline constexpr float WINDOW_H = float(SIDE + BOTTOM_H);

// 底栏滑条
inline constexpr float SLIDER_X0 = 128.f;
inline constexpr float SLIDER_X1 = WINDOW_W - 22.f;
inline constexpr float SLIDER_Y  = float(SIDE) + BOTTOM_H / 2.f;
inline constexpr float KNOB_R    = 9.f;

// 时间范围与步长
inline constexpr ui16 THINK_MIN  = 100;
inline constexpr ui16 THINK_MAX  = 7000;
inline constexpr ui16 THINK_STEP = 100;


// 获取窗口
inline sf::RenderWindow get_window(float scale = 1.f)
{
    const auto w = static_cast<unsigned int>(WINDOW_W * scale);
    const auto h = static_cast<unsigned int>(WINDOW_H * scale);

    sf::RenderWindow window(sf::VideoMode(sf::Vector2u(w, h)), "Gomoku");
    // 逻辑尺寸的视图：高 DPI 下窗口被放大, 内容按比例铺满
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

    // 星位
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


// 画棋子
inline void draw_stone(i16 x, i16 y, ui8 color)
{
    static sf::CircleShape piece(CELL / 2 - 2); // 半径

    piece.setPosition(sf::Vector2f(
        OFFSET + x * CELL - piece.getRadius(),
        OFFSET + y * CELL - piece.getRadius()
    ));
    piece.setFillColor(color == 0 ? sf::Color(12, 14, 12) : sf::Color(238, 244, 238));
    piece.setOutlineThickness(1.f);
    piece.setOutlineColor(color == 0 ? sf::Color(90, 120, 100) : sf::Color(150, 190, 165));
    g_window.draw(piece);
}


// 画侧栏与底栏
inline void draw_bar()
{
    static sf::RectangleShape bar{ sf::Vector2f(float(BAR_W), float(SIDE)) };
    bar.setPosition(sf::Vector2f(float(SIDE), 0.f));
    bar.setFillColor(bar_color);
    g_window.draw(bar);

    static sf::RectangleShape bottom{ sf::Vector2f(WINDOW_W, float(BOTTOM_H)) };
    bottom.setPosition(sf::Vector2f(0.f, float(SIDE)));
    bottom.setFillColor(bar_color);
    g_window.draw(bottom);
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
    button.setFillColor(btn_bg);
    button.setOutlineColor(btn_edge);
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


// 侧栏状态卡：深度 / 局面分 / 总时间 / 手数，竖排
inline void stats_card()
{
    constexpr float PAD = 7.f;
    constexpr float CW  = float(BAR_W) - PAD * 2.f;
    constexpr float ROW = 43.f;
    constexpr float CH  = ROW * 4.f + 10.f;
    constexpr float CX  = float(SIDE) + PAD;
    constexpr float CY  = float(SIDE) - CH - PAD;

    static sf::RectangleShape card{ sf::Vector2f(CW, CH) };
    card.setSize(sf::Vector2f(CW, CH));
    card.setPosition(sf::Vector2f(CX, CY));
    card.setFillColor(sf::Color(24, 42, 32));
    card.setOutlineColor(sf::Color(44, 68, 54));
    card.setOutlineThickness(1.f);
    g_window.draw(card);

    const char* keys[4] = { "深度", "局面分", "用时", "手数" };

    char vals[4][24];
    std::snprintf(vals[0], sizeof vals[0], "%d", int(g_last_depth));
    std::snprintf(vals[1], sizeof vals[1], "%lld", static_cast<long long>(g_last_score));
    std::snprintf(vals[2], sizeof vals[2], "%u ms", unsigned(g_last_ms));
    std::snprintf(vals[3], sizeof vals[3], "%d", int(g_step_count));

    for (int i = 0; i < 4; ++i)
    {
        const float top = CY + 6.f + i * ROW;

        sf::Text key(FONT, keys[i], 11);
        key.setFillColor(dim);
        key.setPosition(sf::Vector2f(CX + 6.f, top));
        g_window.draw(key);

        sf::Text value(FONT, vals[i], 15);
        value.setFillColor(i == 1 ? accent : ink);
        value.setPosition(sf::Vector2f(CX + 6.f, top + 15.f));
        g_window.draw(value);

        if (i < 3)
        {
            static sf::RectangleShape line{ sf::Vector2f(1.f, 1.f) };
            line.setSize(sf::Vector2f(CW - 12.f, 1.f));
            line.setPosition(sf::Vector2f(CX + 6.f, top + ROW - 4.f));
            line.setFillColor(sf::Color(38, 60, 47));
            g_window.draw(line);
        }
    }
}


// 思考时间滑条（底栏）
inline void time_slider()
{
    // 标题
    sf::Text label(FONT, "思考", 14);
    label.setFillColor(dim);
    label.setPosition(sf::Vector2f(14.f, SLIDER_Y - 9.f));
    g_window.draw(label);

    // 轨道
    sf::RectangleShape track(sf::Vector2f(SLIDER_X1 - SLIDER_X0, 4.f));
    track.setPosition(sf::Vector2f(SLIDER_X0, SLIDER_Y - 2.f));
    track.setFillColor(sf::Color(34, 58, 44));
    g_window.draw(track);

    // 已选进度
    const float t = float(g_think_ms - THINK_MIN) / float(THINK_MAX - THINK_MIN);
    const float kx = SLIDER_X0 + (SLIDER_X1 - SLIDER_X0) * t;

    sf::RectangleShape fill(sf::Vector2f(kx - SLIDER_X0, 4.f));
    fill.setPosition(sf::Vector2f(SLIDER_X0, SLIDER_Y - 2.f));
    fill.setFillColor(accent);
    g_window.draw(fill);

    // 滑块
    static sf::CircleShape knob(KNOB_R);
    knob.setOrigin(sf::Vector2f(KNOB_R, KNOB_R));
    knob.setPosition(sf::Vector2f(kx, SLIDER_Y));
    knob.setFillColor(accent);
    g_window.draw(knob);

    // 数值
    sf::Text value(FONT, std::to_string(g_think_ms) + " ms", 14);
    value.setFillColor(ink);
    sf::FloatRect box = value.getLocalBounds();
    value.setPosition(sf::Vector2f(
        WINDOW_W - box.size.x - 14.f - box.position.x,
        SLIDER_Y - 9.f - box.position.y));
    g_window.draw(value);
}


// 画整个屏幕
inline void draw_screen()
{
    g_window.clear(bar_color);

    // 棋盘底色
    static sf::RectangleShape board_rect{ sf::Vector2f(float(SIDE), float(SIDE)) };
    board_rect.setPosition(sf::Vector2f(0.f, 0.f));
    board_rect.setFillColor(board_color);
    g_window.draw(board_rect);

    draw_line();

    draw_bar();

    reset_button();

    undo_button();

    AI_button();

    time_slider();

    for (ui16 i = 0; i < SIZE; ++i)
    {
        for (ui16 j = 0; j < SIZE; ++j)
        {
            ui8 c = bit_at(i, j);
            if (c != 2) { draw_stone(i, j, c); }
        }
    }

    stats_card();   // 右下角状态卡，压在最上层
}
