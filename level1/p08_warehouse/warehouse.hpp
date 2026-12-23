#pragma once

#include "../common/type.hpp"
#include "../common/console.hpp"
#include "warehouse_common.hpp"
#include "ui/ui_data.hpp"
#include "data/load.hpp"
#include "data/save.hpp"
#include "ui/ui_screen.hpp"
#include "ui/ui_in_out.hpp"
#include "ui/warehouse_ui.hpp"

#include <algorithm>
#include <iostream>
#include <string>
#include <vector>


namespace _warehouse_
{

inline std::string tolower(std::string s)	// 转小写
{
	for (ui64 i = s.size(); i--;)
		if (65 <= s[i] && s[i] <= 90) { s[i] += 32; } // 用 ASCLL 算
	return s;
}


// 数据 //

// 检查库存
inline void check_stock()
{
	for (auto i = stock.begin(); i != stock.end();)
	{
		if (i->n <= 0)       { i = stock.erase(i); continue; }
		if (i->name.empty()) { i = stock.erase(i); continue; }

		while (i + 1 != stock.end() && i->name == (i + 1)->name)
		{
			if (i->n > MAX_NUM - (i + 1)->n)
			{
				_con_::put_line(2, 2, 15, L"? 哪来这么多库存?");
				_con_::put_line(2, 3, 15, L"是叫 ");
				_con_::gotoxy(7, 3); _con_::set_color( 0,14);
				std::cout << i->name;
				_con_::put_line(2, 4, 15, L"我直接删掉!");
				_con_::then();
			}
			else { i->n += (i + 1)->n; }
			i = stock.erase(i + 1) - 1;
		}

		++i;
	}
}


// 将搜索到的放入tmp
inline void search(const std::string& name)
{
	tmp.clear(); // 不清等死
	const std::string low = tolower(name);

	for (ui64 i = 0; i < stock.size(); ++i)
		if (stock[i].lower.find(low) != std::string::npos)
		{
			tmp.push_back(stock[i]);
		}
}


inline bool cmp(const things& a, const things& b); // lower_bound 要比较函数


// 更新库存数据 (区分大小写)	// 需要外面保证没有溢出
inline void update(const std::string& name, i64 n)
{
	things newone = {name, tolower(name), n};
	std::vector<things>::iterator it = lower_bound(stock.begin(), stock.end(), newone, cmp);
	// [&] 所有外部引用捕获, [=] 值捕获, [&x] [=x] 只捕获 x, [=,&x] 默认 值捕获, x引用 // 本身固定传入 const &
	if (it == stock.end() || it->name != name)
	{
		if (n < 0) { return; }
		things a;
		a.name  = name;
		a.n     = n;
		a.lower = tolower(name);
		stock.insert(it, a);
	}
	else
	{
		it->n += n;
		if (it->n <= 0) { stock.erase(it); }
	}
}


inline bool cmp(const things& a, const things& b)	// 比较名字
{
	return a.lower != b.lower ? a.lower < b.lower : a.name < b.name;
}


// 仓库进销存
inline i32 run()
{
	_ui_::init();

	// 读仓库 //
	if (!load()) { _ui_::bad_load(); _ui_::end(); return 0; }
	check_stock();
	
	i32 k = 0;
	for (;;)
	{
		tmp = stock; // 为 check 准备
		_ui_::main_screen(k);
		if (k == 0) { break; }
		switch (k)
		{
		case 1:
			for (std::string name = "";;)
			{
				if (!_ui_::check_screen(name)) { break; }
				_ui_::search_screen(name);
				search(name);
			}
			break;
		case 2:
			_ui_::in_screen();
			break;
		case 3:
			_ui_::out_screen();
			break;
		case 4:
			_ui_::reset_screen();
			if (!load()) { _ui_::bad_load(); _ui_::end(); return 0; }
			check_stock();
			break;
		}
	}

	// 写仓库 //
	if (!save()) { _ui_::bad_save(); }

	_ui_::end();
	return 0;
}

}	// namespace _warehouse_
