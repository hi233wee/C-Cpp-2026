#pragma once

#include "../../common/type.hpp"

#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <vector>


namespace _warehouse_
{

// 保存
inline bool save()
{
	std::ofstream S(STOCK + ".tmp");
	if (!S.is_open()) { return false; }
	for (const things& i : stock)
		S << i.name << ' ' << i.n << '\n';

	S.close(); // 防止阻碍合并

	if (!S.good()) { return false; }
	
	std::error_code ec;
	std::filesystem::rename(STOCK + ".tmp", STOCK, ec); // 合并
	if (ec) { return false; } // 有错误信息

	return true;
}

}	// namespace _warehouse_
