#pragma once

#include "../common/type.hpp"
#include "warehouse_common.hpp"
#include "ui/ui_data.hpp"
#include "data/load.hpp"
#include "data/save.hpp"
#include "ui/ui_screen.hpp"
#include "ui/ui_in_out.hpp"
#include "ui/warehouse_ui.hpp"

#include <algorithm>
#include <string>
#include <vector>


namespace _warehouse_
{

// 检查库存
inline void check_stock()
{
    bool bad = false;
    for (auto i = stock.begin(); i != stock.end();)
    {
        if (i->n <= 0)       { i = stock.erase(i); bad = true; continue; }
        if (i->n > MAX_NUM)  { i = stock.erase(i); bad = true; continue; }
        if (i->name.empty()) { i = stock.erase(i); bad = true; continue; }

        while (i + 1 != stock.end() && i->name == (i + 1)->name)
        {
            if (i->n > MAX_NUM - (i + 1)->n)
            {
                _ui_::bad_check(i->name);
            }
            else { i->n += (i + 1)->n; }
            i = stock.erase(i + 1) - 1;
        }

        ++i;
    }
    if (bad) { _ui_::bad_data(); }
}


// 搜索并放入 tmp
inline void search(const std::string &name)
{
    tmp.clear(); // 不清等死
    const std::string low = tolower(name);

    for (const things &t : stock)
        if (t.lower.find(low) != std::string::npos)
        {
            tmp.push_back(t);
        }
}


// 更新库存数据 (区分大小写) // 需要外面保证没有溢出
inline void update(const std::string &name, i64 n)
{
    things newone = {name, tolower(name), n};
    std::vector<things>::iterator it = lower_bound(stock.begin(), stock.end(), newone, cmp);

    if (it == stock.end() || it->name != name)
    {
        if (n < 0) { return; }
        stock.insert(it, newone);
    }
    else
    {
        it->n += n;
        if (it->n <= 0) { stock.erase(it); }
    }
}


// 仓库进销存
inline i32 run()
{
    _ui_::init();

    // 读仓库 //
    if (!load())
    {
        _ui_::bad_load();
        _ui_::end();
        return 0;
    }
    check_stock();

    for (i32 k = 0;;)
    {
        tmp = stock; // 为 check 准备
        _ui_::main_screen(k);
        if (k == 0) { break; }
        switch (k)
        {
        case 1:
        {
            for (std::string name = "";;)
            {
                if (!_ui_::check_screen(name)) { break; }
                _ui_::search_screen(name);
                search(name);
            }
            break;
        }
        case 2:
        {
            _ui_::in_screen(true);

            for (;;)
            {
                std::string name;
                i64 n = 0, had = 0;

                _ui_::input_screen(name, n);
                if (name.empty()) { break; }    // 空输入退出

                std::vector<things>::iterator it = find_if(stock.begin(), stock.end(),
                    [&name](const things &a) { return a.name == name; });
                had = it == stock.end() ? 0 : it->n;

                if (!_ui_::confirm_screen(name, n, had)) { continue; }  // esc 返回

                if (n > MAX_NUM) { _ui_::in_too_much(0); continue; }
                if (had > MAX_NUM - n) { _ui_::in_too_much(1); continue; }

                update(name, n);
                _ui_::in_screen(false);
            }

            break;
        }
        case 3:
        {
            _ui_::out_screen(true);

            for (;;)
            {
                std::string name;
                i64 n = 0, had = 0;

                _ui_::input_screen(name, n);
                if (name.empty()) { break; }    // 空输入退出

                std::vector<things>::iterator it = find_if(stock.begin(), stock.end(),
                    [&name](const things &a) { return a.name == name; });
                had = it == stock.end() ? 0 : it->n;

                if (!_ui_::confirm_screen(name, n, had)) { continue; }  // esc 返回

                if (had <= 0) { _ui_::out_empty(); continue; }

                update(name, -n);
                _ui_::out_screen(false);
            }

            break;
        }
        case 4:
        {
            _ui_::reset_screen();
            if (!load())
            {
                _ui_::bad_load();
                _ui_::end();
                return 0;
            }
            check_stock();
            break;
        }
        }
    }

    // 写仓库 //
    if (!save()) { _ui_::bad_save(); }

    _ui_::end();
    return 0;
}

}   // namespace _warehouse_
