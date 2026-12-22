#pragma once

#include "../common/type.hpp"

#include <algorithm>
#include <iostream>
#include <random>
#include <string>
#include <vector>


namespace _warehouse_
{

inline constexpr i32 min_W = 49;	// 最小宽度 (给人留点发挥空间)
inline constexpr i32 min_H = 25;	// 最小高度 (check 界面 23)


inline std::random_device RD;
inline std::mt19937 RNG(RD());


struct things
{
	std::string name;
	std::string lower; // 小写
	i64 n;
}; // 物品
inline std::vector<things> stock, tmp; // 库存, 临时
constexpr i64 MAX_NUM = 7777777777777777777LL;

inline const std::string STOCK = R"(stock.warehouse)"; // 仓库文件


// 随机函数 //

inline i64 Rand(i64 l, i64 r)	// 随机数
{
	std::uniform_int_distribution<i64> RAND(l, r);

	return RAND(RNG);
}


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

}	// namespace _warehouse_
