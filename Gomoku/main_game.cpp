#include <iostream>
#include <cstring>

#include "core/DEF.hpp"
#include "core/TYPE.hpp"
#include "ui/GUI.hpp"
#include "ui/TEXT.hpp"
#include "ui/EVENT.hpp"
#include "engine/AI.hpp"
// 参数在 DEF.hpp 里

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

    if (check_win(x, y, me)) { winner = me + 1; }
    if (step_count >= SIZE * SIZE) { winner = 3; }
    me ^= 1;
}


int main()
{
    g_window = get_window();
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
            }

            if (ev.type == UIEventType::Undo && step_count > 0)
            {
                --step_count;
                bit_del(step_x[step_count], step_y[step_count]);
                me ^= 1;
                winner = 0;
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
            draw_stone(hover.x, hover.y, me);
        }

        if (winner)
        {
            draw_text(winner == 3 ? "Draw!" : winner == 1 ? "Black wins!" : "White wins!");
        }

        g_window.display();
    }

    return 0;
}
