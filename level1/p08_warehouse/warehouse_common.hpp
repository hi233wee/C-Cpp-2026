#pragma once

#include "../common/type.hpp"

#include <string>
#include <vector>


namespace _warehouse_
{

struct things
{
	std::string name;
	std::string lower; // 小写
	i64 n;
}; // 物品
inline std::vector<things> stock, tmp; // 库存, 临时
constexpr i64 MAX_NUM = 7777777777777777777LL;

inline const std::string STOCK = R"(stock.warehouse)"; // 仓库文件


inline std::string tolower(std::string s);
inline bool cmp(const things& a, const things& b);
inline void check_stock();
inline void search(const std::string& name);
inline void update(const std::string& name, i64 n);
inline bool load();
inline bool save();

}	// namespace _warehouse_
