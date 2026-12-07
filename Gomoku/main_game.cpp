#ifdef _WIN32
extern "C" void  gomoku_make_dpi_aware();
extern "C" float gomoku_dpi_scale();
#endif

#include <iostream>
#include <cstring>

#include "core/DEF.hpp"
#include "core/TYPE.hpp"
#include "ui/GUI.hpp"
#include "ui/TEXT.hpp"
#include "ui/EVENT.hpp"
#include "engine/AI.hpp"
// 参数在 DEF.hpp 里

#ifdef GOMOKU_SINGLE_FILE
extern "C" void gomoku_load_embedded_font();   // 单文件版：从 exe 资源取字体
#endif

static ui16 step_x[SIZE * SIZE] = { 0 };
static ui16 step_y[SIZE * SIZE] = { 0 };
static ui16 step_count = 0;
static ui8 me = 0;              // 0 黑 , 1 白 , 2 空
static ui8 winner = 0;          // 0 没结束, 1 黑, 2 白, 3 平


// 落一手
static void play(i16 x, i16 y)
{
    bit_put(x, y, me);
    step_x[step_count] = x;
    step_y[step_count] = y;
    ++step_count;
    g_step_count = step_count;

    if (check_win(x, y, me)) { winner = me + 1; }
    if (step_count >= SIZE * SIZE) { winner = 3; }
    me ^= 1;
    g_turn_side = me;
}


int main()
{
#ifdef _WIN32
    gomoku_make_dpi_aware();
    const float dpi_scale = 1.0f;   // 先只做 DPI 感知, 不缩放
#else
    const float dpi_scale = 1.f;
#endif

    g_window = get_window(dpi_scale);

    g_window.setView(sf::View(sf::FloatRect({ 0.f, 0.f }, { WINDOW_W, WINDOW_H })));

    // 居中，避免被系统丢到屏幕外
    {
        const sf::Vector2u screen = sf::VideoMode::getDesktopMode().size;
        const sf::Vector2u size = g_window.getSize();
        const int x = (int(screen.x) - int(size.x)) / 2;
        const int y = (int(screen.y) - int(size.y)) / 2;
        g_window.setPosition(sf::Vector2i(x < 0 ? 0 : x, y < 0 ? 0 : y));
    }

#ifdef GOMOKU_SINGLE_FILE
    gomoku_load_embedded_font();
#endif
	load_font();

    while (g_window.isOpen())
    {
        for (;;)
        {
            UIEvent ev = poll_ui();

            if (ev.type == UIEventType::None) { break; }
            if (ev.type == UIEventType::Close) { g_window.close(); break; }

            if (ev.type == UIEventType::Place && !winner)
            {
                if (ev.x >= 0 && ev.x < SIZE && ev.y >= 0 && ev.y < SIZE && bit_at(ev.x, ev.y) == 2)
                {
                    play(ev.x, ev.y);
                }
            }

            if (ev.type == UIEventType::Reset)
            {
                memset(board, 0, sizeof(board));
                memset(step_x, 0, sizeof(step_x));
                memset(step_y, 0, sizeof(step_y));
                step_count = me = winner = 0;
                g_turn_side = 0;
                g_step_count = 0;
                g_total_ms = 0;
                g_last_depth = 0;
                g_last_score = 0;
            }

            if (ev.type == UIEventType::Undo && step_count > 0)
            {
                --step_count;
                bit_del(step_x[step_count], step_y[step_count]);
                me ^= 1;
                winner = 0;
                g_step_count = step_count;
                g_turn_side = me;
            }

            if (ev.type == UIEventType::AI && !winner)
            {
                sf::Vector2u ai_move = AI(me);
                play(static_cast<i16>(ai_move.x), static_cast<i16>(ai_move.y));
            }
        }

        draw_screen();

        UIEvent hover = poll_hover();
        if (!winner && hover.type == UIEventType::Hover && bit_at(hover.x, hover.y) == 2)
        {
            draw_hover_stone(hover.x, hover.y, me);
        }

        if (winner)
        {
            draw_text(winner == 3 ? "平局" : (winner == 1 ? "黑棋胜" : "白棋胜"));
        }

        g_window.display();
    }

    return 0;
}
