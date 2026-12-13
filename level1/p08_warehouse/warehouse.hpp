#pragma once

#include "../common/type.hpp"

#include <algorithm>
#include <fstream>
#include <random>
#include <string>
#include <vector>


namespace warehouse
{

ci32 min_W = 49;	// 最小宽度 (给人留点发挥空间)
ci32 min_H = 25;	// 最小高度 (check 界面 23)


std::random_device RD;
std::mt19937 RNG(RD());


struct things
{
	std::string name;
	std::string lower; // 小写
	i64 n;
}; // 物品
std::vector<things> stock, tmp; // 库存, 临时
void check_stock();
void search(std::string name);
void update(std::string name, i64 n);
static bool cmp(const things& a, const things& b);

const std::string STOCK = R"(stock.warehouse)"; // 仓库文件


// 随机函数 //

inline i64 Rand(i64 l, i64 r)	// 随机数
{
	std::uniform_int_distribution<i64> RAND(l, r);

	return RAND(RNG);
}


std::string tolower(std::string s)	// 转小写
{
	for (ui64 i = s.size(); i--;)
		if (65 <= s[i] && s[i] <= 90) { s[i] += 32; } // 用 ASCLL 算
	return s;
}


// 数据 //

// 检查库存
void check_stock()
{
	for (auto i = stock.begin(); i != stock.end();)
	{
		if (i->n <= 0)       { i = stock.erase(i); continue; }
		if (i->name.empty()) { i = stock.erase(i); continue; }

		while (i + 1 != stock.end() && i->name == (i + 1)->name)
		{
			i = stock.erase(i + 1);
		}

		++i;
	}
}


// 将搜索到的放入tmp
void search(std::string name)
{
	tmp.clear(); // 不清等死
	name = tolower(name);

	for (ui64 i = 0; i < stock.size(); ++i)
		if (stock[i].lower.find(name) != std::string::npos)
		{
			tmp.push_back(stock[i]);
		}
}


// 更新库存数据 (区分大小写)
void update(std::string name, i64 n)
{
	things tmp = {name, tolower(name), n};
	std::vector<things>::iterator it = lower_bound(stock.begin(), stock.end(), tmp, cmp);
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


static bool cmp(const things& a, const things& b)	// 比较名字
{
	return a.lower != b.lower ? a.lower < b.lower : a.name < b.name;
}

}	// namespace warehouse
